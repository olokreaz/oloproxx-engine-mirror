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

#include "engine_launcher_api.h"

#include "KeyValues.h"
#include "filesystem.h"
#include "tier2/tier2.h"

#include <vulkan/vulkan.hpp>

#include <set>

// memdbgon must be the last include file in a .cpp file!!!
#include "memdbgon.h"

const char* VULKAN_INSTANCE_EXTENTIONS[] = {
	// VK_KHR_DISPLAY_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME,
	// VK_KHR_GET_DISPLAY_PROPERTIES_2_EXTENSION_NAME,
	// VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME,
	// VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME,
	// VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME
	VK_KHR_SURFACE_EXTENSION_NAME,				   //
	VK_KHR_WIN32_SURFACE_EXTENSION_NAME,			   //
	VK_KHR_DISPLAY_EXTENSION_NAME,				   //
	VK_KHR_GET_DISPLAY_PROPERTIES_2_EXTENSION_NAME,		   //
	VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME,	   //
	VK_EXT_DIRECT_MODE_DISPLAY_EXTENSION_NAME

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
	void*		QueryInterface( const char* pInterfaceName );
	bool		Connect( CreateInterfaceFn factory );
	InitReturnVal_t Init( );
	void		Shutdown( );
	void		Disconnect( );

public:
	int GetCurrentAdapter( );
	int GetModeCount( int adapter );

private:
	void InitVulkan( );
	void InitDevice( );

private:
	IEngineAPI* m_pEngineAPI;

	vk::UniqueInstance m_vkInstance;
	vk::PhysicalDevice m_vkPhysicDevice;
	vk::UniqueDevice   m_vkDevice;

	int32 m_nSelectedPhysicDevice{ 0 };
	int32 m_nSelectedDisplay{ 0 };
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

	return retVal;
}

InitReturnVal_t CVulkanSystem::Init( )
{
	auto retVal = BaseClass::Init( );
	if ( retVal != INIT_OK ) return retVal;

	InitVulkan( );
	InitDevice( );

	return INIT_OK;
}

void CVulkanSystem::Shutdown( )
{

	m_vkInstance->destroy( );

	BaseClass::Shutdown( );
}

void CVulkanSystem::Disconnect( ) {}

int CVulkanSystem::GetCurrentAdapter( ) { return m_nSelectedDisplay; }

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

	vk::ApplicationInfo info{ };

	// Opening steam.inf failed - try to open gameinfo.txt and read in just SteamAppId from that.
	// (gameinfo.txt lacks the dedicated server steamid, so we'll just have to live until filesystem init to setup
	// breakpad there when we hit this case)
	// Try opening gameinfo.txt

	auto pFS = g_pFullFileSystem;

	FILE* fp = fopen( "gameinfo.txt", "rb" );
	if ( fp ) {
		fseek( fp, 0, SEEK_END );
		size_t bufsize = ftell( fp );
		fseek( fp, 0, SEEK_SET );

		char* buffer = ( char* )_alloca( bufsize + 1 );

		size_t iBytesRead    = fread( buffer, 1, bufsize, fp );
		buffer[ iBytesRead ] = 0;
		fclose( fp );

		KeyValuesAD pkvGameInfo( "gameinfo" );
		if ( pkvGameInfo->LoadFromBuffer( "gameinfo.txt", buffer ) ) {
			//
			info.pApplicationName	= pkvGameInfo->GetString( "System/AppInfo", "LoFrend" );
			info.applicationVersion = pkvGameInfo->GetInt( "System/AppVersion", 1 );

			Assert( info.pApplicationName );
			Assert( info.applicationVersion != 0 );
			if ( !info.pApplicationName || info.applicationVersion == 0 ) Error( "Can't parse gameinfo.txt" );

			info.pEngineName   = "Oloporxx Engine";	   // Hardcoded for now
			info.engineVersion = m_pEngineAPI->GetEngineVersion( );

			info.apiVersion = VK_API_VERSION_1_3;
		}
	}

	auto exts = vk::enumerateInstanceExtensionProperties( );
	for ( const auto& ext : exts ) Msg( "vkInstanceExt: %s\n", ext.extensionName.data( ) );

	vk::InstanceCreateInfo createInfo{ };

	//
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
		m_vkInstance = vk::createInstanceUnique( createInfo );
	} catch ( const std::exception& e ) {
		Error( "Can't create vulkan instance: %s", e.what( ) );
	}

	Assert( m_vkInstance );
	if ( !m_vkInstance ) Error( "Can't create vulkan instance" );
}

static QueueFamilyIndices_t findQueueFamilies( const vk::PhysicalDevice& deviceCandidate )
{
	QueueFamilyIndices_t indices;
	auto		     queueFamilies = deviceCandidate.getQueueFamilyProperties( );
	int		     i		   = 0;
	for ( const auto& queueFamily : queueFamilies ) {
		if ( queueFamily.queueFlags & vk::QueueFlagBits::eGraphics ) {
			indices.graphicsFamily = i;
			indices.presentFamily  = i;
		}

		// VkBool32 presentSupport = deviceCandidate.getSurfaceSupportKHR( i, surface.get( ) );
		// if ( presentSupport ) indices.presentFamily = i;

		if ( indices.isComplete( ) ) break;
		i++;
	}
	return indices;
}

static bool checkDeviceExtensionSupport( const vk::PhysicalDevice& deviceCandidate )
{
	auto			availableExtensions = deviceCandidate.enumerateDeviceExtensionProperties( );
	std::set< std::string > requiredExtensions;
	for ( const auto& ext : VULKAN_DEVICE_EXTENTIONS ) requiredExtensions.emplace( ext );
	for ( const auto& extension : availableExtensions ) requiredExtensions.erase( extension.extensionName );
	return requiredExtensions.empty( );
}

SwapChainSupportDetails_t querySwapChainSupport( const vk::PhysicalDevice& deviceCandidate )
{
	SwapChainSupportDetails_t details;
	// details.capabilities = deviceCandidate.getSurfaceCapabilitiesKHR( surface.get( ) );
	// details.formats	     = deviceCandidate.getSurfaceFormatsKHR( surface.get( ) );
	// details.presentModes = deviceCandidate.getSurfacePresentModesKHR( surface.get( ) );
	return details;
}

static bool isDeviceSuitable( const vk::PhysicalDevice& deviceCandidate )
{
	QueueFamilyIndices_t indices = findQueueFamilies( deviceCandidate );

	bool extensionsSupported = checkDeviceExtensionSupport( deviceCandidate );

	bool swapChainAdequate = false;
	if ( extensionsSupported ) {
		SwapChainSupportDetails_t swapChainSupport = querySwapChainSupport( deviceCandidate );
		swapChainAdequate			   = !swapChainSupport.formats.empty( ) && !swapChainSupport.presentModes.empty( );
	}
	return indices.isComplete( ) && extensionsSupported /* && swapChainAdequate;*/;
}

void CVulkanSystem::InitDevice( )
{
	auto devices = m_vkInstance->enumeratePhysicalDevices( );
	Assert( !devices.empty( ) );
	if ( devices.empty( ) ) Error( "No GPY" );

	int32 i = 0;
	for ( const auto& deviceCandidate : devices ) {
		if ( isDeviceSuitable( deviceCandidate ) ) {
			m_vkPhysicDevice	= deviceCandidate;
			m_nSelectedPhysicDevice = i;
			break;
		}
		++i;
	}
	if ( !m_vkPhysicDevice ) Error( "Can't find GPU" );
	{
		auto displs = m_vkPhysicDevice.getDisplayPropertiesKHR( );
	}
	{
		auto displs = m_vkPhysicDevice.getDisplayProperties2KHR( );
	}
}
