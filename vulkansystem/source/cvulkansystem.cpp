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

#include "ivulkansystem.h"

// engine
#include "engine_launcher_api.h"

#include "KeyValues.h"
#include "filesystem.h"
#include "iconfig.h"
#include "tier2/tier2.h"

#include <tracy/Tracy.hpp>

// std
#include <set>

// vulkan
#include <vulkan/vulkan.hpp>

// memdbgon must be the last include file in a .cpp file!!!
#include "../../engine/source/igame.h"
#include "memdbgon.h"

const char* VULKAN_INSTANCE_EXTENTIONS[] = {
	// VK_KHR_DISPLAY_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME,
	// VK_KHR_GET_DISPLAY_PROPERTIES_2_EXTENSION_NAME,
	// VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME,
	// VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME,
	// VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME
	VK_KHR_SURFACE_EXTENSION_NAME,		//
	VK_KHR_WIN32_SURFACE_EXTENSION_NAME,	//
};

const char* VULKAN_INSTANCE_LAYERS[] = { "VK_LAYER_KHRONOS_validation" };

const char* VULKAN_DEVICE_EXTENTIONS[] = {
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

class CVulkanSystem : public CTier2AppSystem< IVulkanSystem >
{
	typedef CTier2AppSystem< IVulkanSystem > BaseClass;

public:
	CVulkanSystem( )  = default;
	~CVulkanSystem( ) = default;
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
	void InitVulkan( );
	void PreInitDevice( );	  // for first initalaize engine, before create windnow
	void InitDeivec( );

	// PumpWindowsMessage
	LRESULT ChainWindowMessage( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam );

	void OnWindowResize( );

private:
	// engine
	IEngineAPI* m_pEngineAPI;
	IConfig*    m_pClinetConfig;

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
};

static CVulkanSystem g_VulkanSystem;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CVulkanSystem, IVulkanSystem, VULKAN_SYSTEM_INTERFACE_VERSION, g_VulkanSystem );

void* CVulkanSystem::QueryInterface( const char* pInterfaceName )
{
	if ( Q_strcmp( pInterfaceName, VULKAN_SYSTEM_INTERFACE_VERSION ) == 0 ) return this;
	return nullptr;
}

bool CVulkanSystem::Connect( CreateInterfaceFn factory )
{

	auto retVal = BaseClass::Connect( factory );
	if ( !retVal ) return retVal;

	m_pEngineAPI = ( IEngineAPI* )factory( VENGINE_LAUNCHER_API_VERSION, nullptr );
	if ( !m_pEngineAPI ) return false;

	m_pClinetConfig = ( IConfig* )factory( CLIENTCONFIG_INTERFACE_VERSION, nullptr );
	if ( !m_pClinetConfig ) return false;

	return retVal;
}

InitReturnVal_t CVulkanSystem::Init( )
{
	auto retVal = BaseClass::Init( );
	if ( retVal != INIT_OK ) return retVal;

	InitVulkan( );
	PreInitDevice( );

	return INIT_OK;
}

void CVulkanSystem::Shutdown( )
{
	m_vkInstance.destroy( );
	m_vkInstance = nullptr;

	BaseClass::Shutdown( );
}

void CVulkanSystem::Disconnect( ) {}

int CVulkanSystem::GetCurrentAdapter( ) { return m_nSelectedDisplay; }
int CVulkanSystem::GetAdapterCount( ) { return m_vkInstance.enumeratePhysicalDevices( ).size( ); }

int CVulkanSystem::GetModeCount( int adapter )
{
	auto displays = m_vkPhysicDevice.getDisplayProperties2KHR( );
	Assert( !displays.empty( ) );
	Assert( adapter > displays.size( ) );

	auto modes = m_vkPhysicDevice.getDisplayModePropertiesKHR( displays[ adapter ].displayProperties.display );
	Assert( !modes.empty( ) );

	return modes.size( );
}

void CVulkanSystem::InitVulkan( )
{
	ZoneScoped;
	vk::ApplicationInfo info{ };

	info.pApplicationName	= m_pClinetConfig->GetString( "appname", "oloproxx" );
	info.applicationVersion = m_pClinetConfig->GetInt( "version", 1 );

	info.pEngineName   = "oloporxx engine";
	info.engineVersion = m_pEngineAPI->GetEngineVersion( );

	info.apiVersion = VK_API_VERSION_1_4;

	vk::InstanceCreateInfo createInfo{ };

	createInfo.setPApplicationInfo( &info );
	createInfo.setEnabledExtensionCount( ARRAYSIZE( VULKAN_INSTANCE_EXTENTIONS ) );
	createInfo.setPEnabledExtensionNames( VULKAN_INSTANCE_EXTENTIONS );

	if ( Plat_IsInDebugSession( ) ) {
		createInfo.setEnabledLayerCount( ARRAYSIZE( VULKAN_INSTANCE_LAYERS ) );
		createInfo.setPpEnabledLayerNames( VULKAN_INSTANCE_LAYERS );
	} else {
		createInfo.setEnabledLayerCount( 0 );
		createInfo.setPpEnabledLayerNames( nullptr );
	}

	try {
		m_vkInstance = vk::createInstance( createInfo );
	} catch ( const std::exception& e ) {
		Error( "Can't create vulkan instance: %s", e.what( ) );
	}

	if ( !m_vkInstance )
		Error( "Can't create vulkan instance" );
}

static QueueFamilyIndices_t findQueueFamilies( const vk::PhysicalDevice& device, const vk::SurfaceKHR& surface )
{
	QueueFamilyIndices_t indices;
	auto		     queueFamilies = device.getQueueFamilyProperties( );

	int i = 0;
	for ( const auto& queueFamily : queueFamilies ) {
		if ( queueFamily.queueFlags & vk::QueueFlagBits::eGraphics ) indices.presentFamily = i;
		if ( device.getSurfaceSupportKHR( i, surface ) ) indices.presentFamily = i;
		if ( indices.isComplete( ) ) break;
		i++;
	}

	return indices;
}

static bool checkDeviceExtensionSupport( const vk::PhysicalDevice& deviceCandidate )
{
	auto availableExtensions = deviceCandidate.enumerateDeviceExtensionProperties( );

	std::set< const char* > requiredExtensions;
	for ( const auto& ext : VULKAN_DEVICE_EXTENTIONS ) requiredExtensions.emplace( ext );

	for ( const auto& extension : availableExtensions ) requiredExtensions.erase( extension.extensionName );

	return requiredExtensions.empty( );
}

SwapChainSupportDetails_t querySwapChainSupport( const vk::PhysicalDevice& device, const vk::SurfaceKHR& surface )
{
	SwapChainSupportDetails_t details;
	details.capabilities = device.getSurfaceCapabilitiesKHR( surface );
	details.formats	     = device.getSurfaceFormatsKHR( surface );
	details.presentModes = device.getSurfacePresentModesKHR( surface );
	return details;
}

static bool isDeviceSuitable( const vk::PhysicalDevice& deviceCandidate, const vk::SurfaceKHR& surface )
{
	QueueFamilyIndices_t indices = findQueueFamilies( deviceCandidate, surface );

	bool extensionsSupported = checkDeviceExtensionSupport( deviceCandidate );

	bool swapChainAdequate = false;
	if ( extensionsSupported ) {
		SwapChainSupportDetails_t swapChainSupport = querySwapChainSupport( deviceCandidate, surface );
		swapChainAdequate			   = !swapChainSupport.formats.empty( ) && !swapChainSupport.presentModes.empty( );
	}
	return indices.isComplete( ) && extensionsSupported && swapChainAdequate;
}

void CVulkanSystem::PreInitDevice( )
{
	const auto devices = m_vkInstance.enumeratePhysicalDevices( );
	if ( devices.empty( ) )
		Error( "No Graphics device" );
	m_nSelectedPhysicDevice = 0;
	m_vkPhysicDevice	= devices[ m_nSelectedPhysicDevice ];
}

void CVulkanSystem::InitDeivec( )
{
	const auto devices = m_vkInstance.enumeratePhysicalDevices( );

	//
}

LRESULT CVulkanSystem::ChainWindowMessage( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam )
{
	if ( m_pfnChainedWndProc ) return CallWindowProc( m_pfnChainedWndProc, hwnd, uMsg, wParam, lParam );
	return 0;
}

LRESULT CVulkanSystem::WindowProc( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam )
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

static LRESULT CALLBACK VulkanWindowProc( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam ) { return g_VulkanSystem.WindowProc( hwnd, uMsg, wParam, lParam ); }

void CVulkanSystem::AttachToWindow( void* hwnd )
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
		m_vkSurface = m_vkInstance.createWin32SurfaceKHR( createInfo );
	} catch ( const std::exception& e ) {
		Error( "Can't create vulkan surface: %s", e.what( ) );
	}
}

void CVulkanSystem::DetachFromWindow( )
{
	if ( !m_hAttachedHWnd ) return;

	SetWindowLongPtrW( m_hAttachedHWnd, GWLP_WNDPROC, ( LONG_PTR )m_pfnChainedWndProc );
	m_pfnChainedWndProc = nullptr;
	m_hAttachedHWnd	    = nullptr;

	m_vkInstance.destroySurfaceKHR( m_vkSurface );
	m_vkSurface = nullptr;
}

void CVulkanSystem::OnWindowResize( )
{
	m_vkDevice.waitIdle( );

	//
}
