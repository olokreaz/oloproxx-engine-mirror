//    Copyright 2025 olokreZ ( Долгополов Василий Васильевич | Dolgopolov Vasily Vasilievich )
//
//    Licensed under the Apache License, Version 2.0 (the "License");
//    you may not use this file except in compliance with the License.
//    You may obtain a copy of the License at
//
//        http://www.apache.org/licenses/LICENSE-2.0
//
//    Unless required by applicable law or agreed to in writing, software
//    distributed under the License is distributed on an "AS IS" BASIS,
//    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
//    See the License for the specific language governing permissions and
//    limitations under the License.

//
// Created by olokr on 23.02.2025.
//

#include "IRenderBackend.h"

// engine
#include "engine_launcher_api.h"

#include "KeyValues.h"
#include "filesystem.h"
#include "iconfig.h"
#include "tier2/tier2.h"
#include "icommandline.h"

// std
#include <set>

// vulkan
#include <vulkan/vulkan.h>
#include <vulkan/vulkan.hpp>

// memdbgon must be the last include file in a .cpp file!!!
#include "memdbgon.h"


constexpr char* VULKAN_INSTANCE_EXTENTIONS[] = {
	VK_KHR_SURFACE_EXTENSION_NAME,
	VK_KHR_WIN32_SURFACE_EXTENSION_NAME,
	// VK_KHR_DISPLAY_EXTENSION_NAME,
	// VK_KHR_GET_DISPLAY_PROPERTIES_2_EXTENSION_NAME,
	// VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME,
	// VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME,
	// VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME
};

constexpr char* VULKAN_INSTANCE_LAYERS[] = {
	 "VK_LAYER_KHRONOS_validation"
};

constexpr char* VULKAN_DEVICE_EXTENTIONS[] = {
	VK_KHR_SWAPCHAIN_EXTENSION_NAME,
};

struct QueueFamilyIndices_t
{
	std::optional< uint32 > graphicsFamily;
	std::optional< uint32 > presentFamily;

	bool isComplete( ) const { return graphicsFamily.has_value( ) && presentFamily.has_value( ); }
};

// Структура для описания поддержки swap‑chain
struct SwapChainSupportDetails_t
{
	vk::SurfaceCapabilitiesKHR	    capabilities;
	std::vector< vk::SurfaceFormatKHR > formats;
	std::vector< vk::PresentModeKHR >   presentModes;
};

class CVulkan : public CTier2AppSystem< IRenderBackend >
{
	typedef CTier2AppSystem< IRenderBackend > BaseClass;

public:
	CVulkan( )  = default;
	~CVulkan( ) = default;
	InitReturnVal_t Init( );
	void		Shutdown( );
	bool		Connect( CreateInterfaceFn factory );
	void		Disconnect( );
	void*		QueryInterface( const char* pInterfaceName );

	LRESULT WindowProc( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );

public:

	virtual int GetCurrentAdapter( );
	virtual int GetModeCount( int adapter );
	virtual int GetAdapterCount( );

	virtual void AttachToWindow( void* hwnd );
	virtual void DetachFromWindow( );

private:
	bool InitVulkan( KeyValues* pGameConfig );
	bool PreInitDevice( );	  // for first initalaize engine, before create windnow
	bool InitDeivec( KeyValues* pConfig );

	// PumpWindowsMessage
	LRESULT ChainWindowMessage( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam );

	void OnWindowResize( );

private:
	// engine
	IEngineAPI* m_pEngineAPI;

	// vulkan
	vk::Instance	   m_vkInstance;
	vk::PhysicalDevice m_vkPhysicDevice;
	vk::Device	   m_vkDevice;
	vk::SurfaceKHR	   m_vkSurface;
	vk::SwapchainKHR   m_vkSwapChain;

	int32 m_nSelectedPhysicDevice;
	int32 m_nSelectedDisplay;

	// windows
	WNDPROC m_pfnChainedWndProc;
	HWND	m_hAttachedHWnd;

private:
	CUtlVector<const char*> m_InstanceExtention;
	CUtlVector<const char*> m_InstanceLayer;
	CUtlVector<const char*> m_DeivceExtention;
	CUtlVector<const char*> m_DeivceLayer;

};

static CVulkan g_VulkanBackend;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CVulkan, IRenderBackend, VULKAN_SYSTEM_INTERFACE_VERSION, g_VulkanBackend );

void* CVulkan::QueryInterface( const char* pInterfaceName )
{
	switch ( Q_hash( pInterfaceName ) )
	{
		case Q_hash( VULKAN_SYSTEM_INTERFACE_VERSION ): return this;
		default:					return nullptr;
	}
	return nullptr;
}

bool CVulkan::Connect( CreateInterfaceFn factory )
{

	auto retVal = BaseClass::Connect( factory );
	if ( !retVal ) return retVal;

	m_pEngineAPI = ( IEngineAPI* )factory( VENGINE_LAUNCHER_API_VERSION, nullptr );
	if ( !m_pEngineAPI ) return false;

	return retVal;
}

InitReturnVal_t CVulkan::Init( )
{
	auto retVal = BaseClass::Init( );
	if ( retVal != INIT_OK )
		return retVal;

	// __init_vulkan_dynamic_dispatcher(  );

	KeyValuesAD kvEngine("RanderBackend");
	KeyValuesAD kvGameInfo("GameInfo");

	ErrorIfNot( kvGameInfo->LoadFromFile( g_pFullFileSystem, "gameinfo.txt", "GAME" ), ("Can't load gameinfo.txt."))

	InitVulkan( kvGameInfo );
	PreInitDevice(   );

	return INIT_OK;
}

#include <vulkan/vulkan_beta.h>

void CVulkan::Shutdown( )
{
	m_vkInstance.destroy( );
	m_vkInstance = nullptr;

	BaseClass::Shutdown( );
}

void CVulkan::Disconnect( ) {}

int CVulkan::GetCurrentAdapter( ) { return m_nSelectedDisplay; }
int CVulkan::GetAdapterCount( ) { return m_vkInstance.enumeratePhysicalDevices( ).value.size( ); }

int CVulkan::GetModeCount( int adapter )
{
	vk::ResultValue< std::vector< vk::DisplayProperties2KHR > > result = m_vkPhysicDevice.getDisplayProperties2KHR( );


	auto displays = result.value;
	Assert( !displays.empty( ) );
	Assert( adapter > displays.size( ) );


	auto modes = m_vkPhysicDevice.getDisplayModePropertiesKHR( displays[ adapter ].displayProperties.display ).value;
	Assert( !modes.empty( ) );

	return modes.size( );
}

bool CVulkan::InitVulkan( KeyValues* pGameConfig )
{

	vk::ApplicationInfo info{ };

	info.pApplicationName	= pGameConfig->GetString( "System/AppName", nullptr );
	info.applicationVersion = pGameConfig->GetInt( "System/AppVersion", -1 );

	ErrorIfNot( info.pApplicationName && !info.pApplicationName[ 0 ] && info.applicationVersion != -1, ("[ShaderBackend] : Can't get configs game") );

	info.pEngineName   = "oloporxx Engine";
	info.engineVersion = m_pEngineAPI->GetEngineVersion( );

	info.apiVersion = VK_API_VERSION_1_4;

	vk::InstanceCreateInfo createInfo{ };

	createInfo.pApplicationInfo = &info;

	createInfo.enabledExtensionCount = m_InstanceExtention.Size(  );
	createInfo.ppEnabledExtensionNames = m_InstanceExtention.Base(  );

	if ( IsDebug(  ) || Plat_IsInDebugSession( ) || CommandLine( )->CheckParm( "-vk_debug") ) {
		createInfo.enabledLayerCount  =  m_InstanceLayer.Size(  );
		createInfo.ppEnabledLayerNames  =  m_InstanceLayer.Base(  );
	}

	auto result  = vk::createInstance( createInfo );
	ErrorIfNot( result.result == vk::Result::eSuccess, ("Can't create vulkan instance: %s", vk::to_string( result.result ).c_str( )));

	m_vkInstance = result.value;
	vk::detail::defaultDispatchLoaderDynamic.init( m_vkInstance );

	return true;
}

static QueueFamilyIndices_t findQueueFamilies( const vk::PhysicalDevice& device, const vk::SurfaceKHR& surface )
{
	QueueFamilyIndices_t indices;
	auto queueFamilies = device.getQueueFamilyProperties( );

	int i = 0;
	for ( const auto& queueFamily : queueFamilies ) {
		if ( queueFamily.queueFlags & vk::QueueFlagBits::eGraphics ) indices.presentFamily = i;
		if ( device.getSurfaceSupportKHR( i, surface ).value ) indices.presentFamily = i;
		if ( indices.isComplete( ) ) break;
		i++;
	}

	return indices;
}

static bool checkDeviceExtensionSupport( const vk::PhysicalDevice& deviceCandidate, CUtlVector<const char*>& allowed )
{
	uint32 availableExtensionsSize = 0;
	CUtlVector<vk::ExtensionProperties> ext;

	vk::Result retVal = deviceCandidate.enumerateDeviceExtensionProperties( NULL, &availableExtensionsSize, NULL );
	ErrorIfNot( retVal  == vk::Result::eSuccess, ( "enumerateDeviceExtensionProperties() : %s", vk::to_string( retVal ).c_str(  ) ) );

	ext.SetSize( availableExtensionsSize );

	retVal = deviceCandidate.enumerateDeviceExtensionProperties( NULL, &availableExtensionsSize, ext.Base(  ) );
	ErrorIfNot( retVal == vk::Result::eSuccess, ( "enumerateDeviceExtensionProperties() : %s", vk::to_string( retVal ).c_str(  ) ) );

	auto availableExtensions = deviceCandidate.enumerateDeviceExtensionProperties( );

	for ( const auto& extension : availableExtensions.value )
	{
		for ( const auto& required_ext : VULKAN_DEVICE_EXTENTIONS )
		{
			if ( !Q_stricmp( extension.extensionName, required_ext ) )
			{
				allowed.AddToTail( required_ext );
			}
			else
			{
				const auto prop = deviceCandidate.getProperties(  );
				Warning("device %s extention %s not supported", prop.deviceName.data(  ), required_ext);
				return false;
			}
		}
	}

	return true;
}

SwapChainSupportDetails_t querySwapChainSupport( const vk::PhysicalDevice& device, const vk::SurfaceKHR& surface )
{
	SwapChainSupportDetails_t details;
	details.capabilities = device.getSurfaceCapabilitiesKHR( surface ).value;
	details.formats	     = device.getSurfaceFormatsKHR( surface ).value;
	details.presentModes = device.getSurfacePresentModesKHR( surface ).value;
	return details;
}

static bool isDeviceSuitable( const vk::PhysicalDevice& deviceCandidate, const vk::SurfaceKHR& surface )
{
	QueueFamilyIndices_t indices = findQueueFamilies( deviceCandidate, surface );

	bool extensionsSupported = 0;//checkDeviceExtensionSupport( deviceCandidate );

	bool swapChainAdequate = false;
	if ( extensionsSupported ) {
		SwapChainSupportDetails_t swapChainSupport = querySwapChainSupport( deviceCandidate, surface );
		swapChainAdequate			   = !swapChainSupport.formats.empty( ) && !swapChainSupport.presentModes.empty( );
	}
	return indices.isComplete( ) && extensionsSupported && swapChainAdequate;
}

bool CVulkan::PreInitDevice( )
{
	const auto devices = m_vkInstance.enumeratePhysicalDevices( ).value;
	if ( devices.empty( ) )
		Error( "No Graphics device" );
	m_nSelectedPhysicDevice = 0;
	m_vkPhysicDevice	= devices[ m_nSelectedPhysicDevice ];

	return false;
}

bool CVulkan::InitDeivec( KeyValues* pConfig )
{
	const auto devices = m_vkInstance.enumeratePhysicalDevices( );



	return false;
}

LRESULT CVulkan::ChainWindowMessage( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam )
{
	if ( m_pfnChainedWndProc ) return CallWindowProc( m_pfnChainedWndProc, hwnd, uMsg, wParam, lParam );
	return 0;
}

LRESULT CVulkan::WindowProc( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam )
{
	if ( !m_hAttachedHWnd ) return ChainWindowMessage( hWnd, message, wParam, lParam );

	switch ( message ) {
		case WM_SIZE: {
			int width  = LOWORD( lParam );
			int height = HIWORD( lParam );
			this->OnWindowResize( );
			break;
		}
	}

	return ChainWindowMessage( hWnd, message, wParam, lParam );
}

static LRESULT CALLBACK VulkanWindowProc( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam ) { return g_VulkanBackend.WindowProc( hwnd, uMsg, wParam, lParam ); }

void CVulkan::AttachToWindow( void* hwnd )
{
	Assert( m_hAttachedHWnd == 0 );

	if ( m_hAttachedHWnd ) {
		Warning( "CInputSystem::AttachToWindow: Cannot attach to two windows at once!\n" );
		return;
	}

	m_pfnChainedWndProc = ( WNDPROC )GetWindowLongPtrW( ( HWND )hwnd, GWLP_WNDPROC );
	SetWindowLongPtrW( ( HWND )hwnd, GWLP_WNDPROC, ( LONG_PTR )VulkanWindowProc );
	m_hAttachedHWnd = ( HWND )hwnd;

	vk::Win32SurfaceCreateInfoKHR createInfo{ };
	createInfo.hinstance = GetModuleHandle( nullptr );
	createInfo.hwnd	     = ( HWND )hwnd;

	try {
		m_vkSurface = m_vkInstance.createWin32SurfaceKHR( createInfo ).value;
	} catch ( const std::exception& e ) {
		Error( "Can't create vulkan surface: %s", e.what( ) );
	}
}

void CVulkan::DetachFromWindow( )
{
	if ( !m_hAttachedHWnd ) return;

	SetWindowLongPtrW( m_hAttachedHWnd, GWLP_WNDPROC, ( LONG_PTR )m_pfnChainedWndProc );
	m_pfnChainedWndProc = nullptr;
	m_hAttachedHWnd	    = nullptr;

	m_vkInstance.destroySurfaceKHR( m_vkSurface );
	m_vkSurface = nullptr;
}

void CVulkan::OnWindowResize( )
{
	m_vkDevice.waitIdle( );

	//
}
