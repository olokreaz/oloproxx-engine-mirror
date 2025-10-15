//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
// $NoKeywords: $
//
//===========================================================================//
#include "shaderdevice.h"
#include "filesystem.h"
#include "shaderapi/ishaderutil.h"
#include "shaderapivk_global.h"
#include "tier0/icommandline.h"
#include "tier2/tier2.h"
// #include "shadershadowdx8.h"
#include "colorformatvk.h"
#include "materialsystem/IShader.h"
#include "shaderapivk.h"
#include "shaderapivk_global.h"
// #include "imeshdx8.h"
#include "materialsystem/materialsystem_config.h"
// #include "vertexshaderdx8.h"
// #include "recording.h"
#include "KeyValues.h"
#include "tier0/vprof_telemetry.h"
#include "winutils.h"
#include <steaminfo.h>

#include <vulkan/vk_enum_string_helper.h>

//#define DX8_COMPATABILITY_MODE

//-----------------------------------------------------------------------------
// Globals
//-----------------------------------------------------------------------------
static CShaderDeviceMgrVk g_ShaderDeviceMgrVk;
CShaderDeviceMgrVk* g_pShaderDeviceMgrVk = &g_ShaderDeviceMgrVk;

CShaderDeviceVK *g_pShaderDeviceVk = nullptr;
IShaderAPIVK *g_pShaderAPIVK = nullptr;

VkDevice g_VkDevice = VK_NULL_HANDLE;
VkInstance g_vkInstance = VK_NULL_HANDLE;
HWND g_hWnd = NULL;
SteamInfVersionInfo_t* pSteamInfVersionInfo;

// In the shaderapidx10.dll, we use its version of IShaderDeviceMgr.
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CShaderDeviceMgrVk, IShaderDeviceMgr,
	SHADER_DEVICE_MGR_INTERFACE_VERSION, g_ShaderDeviceMgrVk )

// HACK: need to pass knowledge of D3D9Ex usage into callers of D3D Create* methods
// so they do not try to specify D3DPOOL_MANAGED, which is unsupported in D3D9Ex
bool g_ShaderDeviceUsingD3D9Ex = false;
static ConVar mat_supports_d3d9ex( "mat_supports_d3d9ex", "0", FCVAR_HIDDEN );

// hook into mat_forcedynamic from the engine.
static ConVar mat_forcedynamic( "mat_forcedynamic", "0", FCVAR_CHEAT );

// this is hooked into the engines convar
ConVar mat_debugalttab( "mat_debugalttab", "0", FCVAR_CHEAT );

//-----------------------------------------------------------------------------
//
// Device manager
//
//-----------------------------------------------------------------------------


//-----------------------------------------------------------------------------
// constructor, destructor
//-----------------------------------------------------------------------------
CShaderDeviceMgrVk::CShaderDeviceMgrVk()
{
	g_vkInstance = VK_NULL_HANDLE;
	m_bObeyDxCommandlineOverride = true;
	m_bPhysicalDeviceInfoIntialized = false;
}

CShaderDeviceMgrVk::~CShaderDeviceMgrVk()
{
}

constexpr char* RQ_INSTANCE_EXTENTIONS[] = {
	VK_KHR_SURFACE_EXTENSION_NAME,
	VK_KHR_WIN32_SURFACE_EXTENSION_NAME,
	VK_KHR_DISPLAY_EXTENSION_NAME,
	VK_EXT_DIRECT_MODE_DISPLAY_EXTENSION_NAME
};

constexpr char* RQ_INSTANCE_LAYERS[] = {
	"VK_LAYER_VALVE_steam_fossilize",
	"VK_LAYER_VALVE_steam_overlay",
#ifdef _DEBUG
	"VK_LAYER_KHRONOS_validation",
	"VK_LAYER_NV_present",
	"VK_LAYER_NV_optimus",
#endif

};

constexpr char* RQ_DEVICE_EXTENTIONS[] = {
	VK_KHR_SWAPCHAIN_EXTENSION_NAME,
	VK_KHR_DISPLAY_EXTENSION_NAME,
	VK_KHR_DISPLAY_SWAPCHAIN_EXTENSION_NAME,
	VK_EXT_FULL_SCREEN_EXCLUSIVE_EXTENSION_NAME,
	VK_KHR_SPIRV_1_4_EXTENSION_NAME,
	VK_KHR_SWAPCHAIN_EXTENSION_NAME,
};

static bool CheckInstanceExtention()
{
	uint32 nCount;
	auto err = vkEnumerateInstanceExtensionProperties( NULL, &nCount, NULL );
	ErrorIfNot( err == VK_SUCCESS, ("VK: vkEnumerateInstanceExtensionProperties() = %s", string_VkResult( err )) );
	CUtlVector<VkExtensionProperties> alloweds;
	alloweds.SetCount( nCount );
	vkEnumerateInstanceExtensionProperties( NULL, &nCount, alloweds.Base() );

	CUtlVector<const char*> accepteds;
	for (const auto& ext : RQ_INSTANCE_EXTENTIONS)
	{
		for ( const auto &[extensionName, _ ] : alloweds)
		{
			if (!Q_stristr(ext, extensionName))
			{
				accepteds.AddToTail( ext );
				break;
			}
		}
	}
	return accepteds.Count(  ) == ARRAYSIZE( RQ_INSTANCE_EXTENTIONS );
};

static bool CheckInstanceLayer()
{
	uint32 nCount;
	auto err = vkEnumerateInstanceLayerProperties( &nCount, NULL );
	ErrorIfNot( err == VK_SUCCESS, ("VK: enumerateInstanceLayerProperties() = %s", string_VkResult( err )) );
	CUtlVector<VkLayerProperties> alloweds;
	alloweds.EnsureCapacity( nCount );
	vkEnumerateInstanceLayerProperties( &nCount, alloweds.Base() );

	CUtlVector<const char*> accepteds;
	for (const auto& szLayer : RQ_INSTANCE_LAYERS)
	{
		FOR_EACH_VEC( alloweds, allowed )
		{
			if (!Q_stristr(szLayer, alloweds[allowed].layerName))
			{
				accepteds.AddToTail( szLayer );
				break;
			}
		}
	}
	return accepteds.Count(  ) == ARRAYSIZE( RQ_INSTANCE_LAYERS );
};



static VkInstance VkCreateInstance(uint32 vkApiVersion, const char* pAppName, uint32 appVersion, const char* pEngName,  uint32 engVersion)
{
	VkInstance instance = VK_NULL_HANDLE;

	VkApplicationInfo appInfo{ };

	appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	appInfo.apiVersion = vkApiVersion;
	appInfo.pEngineName = pEngName;
	appInfo.engineVersion = engVersion;
	appInfo.pApplicationName = pAppName;
	appInfo.applicationVersion = appVersion;

	VkInstanceCreateInfo createInfo{ };
	createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	createInfo.pApplicationInfo = &appInfo;

	if (!CheckInstanceExtention(  ))
		Error("VK: unsupported Instance extention");

	createInfo.enabledExtensionCount = ARRAYSIZE( RQ_INSTANCE_EXTENTIONS );
	createInfo.ppEnabledExtensionNames = RQ_INSTANCE_EXTENTIONS;

	if ( ( CommandLine( )->FindParm( "-vkdebug" ) || CommandLine(  )->FindParm( "-debug" ) || IsDebug( ) ) && CheckInstanceLayer(  ) )
	{
		createInfo.enabledLayerCount   = ARRAYSIZE( RQ_INSTANCE_LAYERS );
		createInfo.ppEnabledLayerNames = RQ_INSTANCE_LAYERS;
	}

	if (const auto err = vkCreateInstance( &createInfo, nullptr, &instance ); err != VK_SUCCESS)
		Warning( "VK: Failed create instance %s\n", string_VkResult( err ) );

	return instance;
}



//-----------------------------------------------------------------------------
// Connect, disconnect
//-----------------------------------------------------------------------------
bool CShaderDeviceMgrVk::Connect( CreateInterfaceFn factory )
{
	if ( !BaseClass::Connect( factory ) )
		return false;

	CSysModule* hEngine = Sys_LoadModule( "engine.dll" );
	CreateInterfaceFn engineFactory = Sys_GetFactory( hEngine );
        pSteamInfVersionInfo = (SteamInfVersionInfo_t*)engineFactory(GET_STEAM_INF_IDVERSION_INFO_VERSION, NULL);
        // pSteamInfVersionInfo = (SteamInfVersionInfo_t*)factory(GET_STEAM_INF_IDVERSION_INFO_VERSION, NULL);
	Assert(pSteamInfVersionInfo != NULL);

	 return true;
}

void CShaderDeviceMgrVk::Disconnect()
{
	LOCK_SHADERAPI();

	if ( g_vkInstance )
		vkDestroyInstance( g_vkInstance, NULL );

	g_vkInstance = VK_NULL_HANDLE;

	BaseClass::Disconnect();
}



//-----------------------------------------------------------------------------
// Initialization
//-----------------------------------------------------------------------------
InitReturnVal_t CShaderDeviceMgrVk::Init( )
{
	LOCK_SHADERAPI();

	KeyValuesAD kv("gameinfo");

	if (!kv->LoadFromFile(g_pFullFileSystem, "gameinfo.txt", "GAME"))
		Error("Can't load gameinfo.txt");

	uint32 vkApiVersion = GetActualVkVersion(  );
	Msg("Version vulkan API: %u.%u.%uv\n", VK_VERSION_MAJOR( vkApiVersion ), VK_VERSION_MINOR( vkApiVersion ), VK_VERSION_PATCH( vkApiVersion ));
	Assert(pSteamInfVersionInfo);

	g_vkInstance = VkCreateInstance( vkApiVersion, pSteamInfVersionInfo->szProductString, pSteamInfVersionInfo->ClientVersion, CFG_ENGINE_NAME, CONF_VERSION_ENGINE );

	// g_vkInstance = VkCreateInstance(vkApiVersion,
		// kv->GetString( "System/AppName", "Unknown" ), kv->GetInt( "System/AppVersion", MAKE_VERSION( 1,0,0 ) ),
		// CFG_ENGINE_NAME, CONF_VERSION_ENGINE
		// );


	if ( !g_vkInstance )
		return INIT_FAILED;

	InitPhysicalDevicesInfo();

	return INIT_OK;
}


//-----------------------------------------------------------------------------
// Shutdown
//-----------------------------------------------------------------------------
void CShaderDeviceMgrVk::Shutdown( )
{
	LOCK_SHADERAPI( );

	// FIXME: Make PIX work
	// BeginPIXEvent( PIX_VALVE_ORANGE, "Shutdown" );

	if ( g_pShaderAPI )
		g_pShaderAPI->OnDeviceShutdown( );

	if ( g_pShaderDevice )
	{
		g_pShaderDevice->ShutdownDevice( );
		g_pMaterialSystemHardwareConfig = NULL;
	}
}
CShaderDeviceMgrBase::PhysicalDeviceInfo_t &CShaderDeviceMgrVk::GetPhysDevice( int nAdapter ) { return m_physicalDevices[nAdapter]; }

//-----------------------------------------------------------------------------
// Inline methods
//-----------------------------------------------------------------------------


//-----------------------------------------------------------------------------
// Initialize adapter information
//-----------------------------------------------------------------------------
void CShaderDeviceMgrVk::InitPhysicalDevicesInfo()
{
	if ( m_bPhysicalDeviceInfoIntialized )
		return;

	m_bPhysicalDeviceInfoIntialized = true;

	m_physicalDevices.RemoveAll();
	Assert(g_vkInstance);
	uint32 nCount;
	auto err = vkEnumeratePhysicalDevices( g_vkInstance, &nCount, NULL );
	ErrorIfNot( err == VK_SUCCESS, ("VK: vkEnumeratePhysicalDevices() = %s", string_VkResult( err )) );
	CUtlVector<VkPhysicalDevice> physDevices;
	physDevices.SetCount( nCount );
	vkEnumeratePhysicalDevices( g_vkInstance, &nCount, physDevices.Base(  ) );

	for( int i = 0; i < nCount; ++i )
	{
		int j = m_physicalDevices.AddToTail();
		PhysicalDeviceInfo_t &info = m_physicalDevices[j];

		VkPhysicalDevice& dev = physDevices[i];
		info.m_PhysicalDevice = dev;
		CUtlVector<VkDisplayPropertiesKHR> displays;

		uint32 nDisplayCount;
		err = vkGetPhysicalDeviceDisplayPropertiesKHR( dev, &nDisplayCount, NULL );
		ErrorIfNot( err == VK_SUCCESS, ("VK: getDisplayPropertiesKHR( &nDisplayCount, NULL ) = %s", string_VkResult( err )) );
		displays.SetCount( nDisplayCount );
		info.m_Displays.SetCount( nDisplayCount );
		vkGetPhysicalDeviceDisplayPropertiesKHR( dev, &nDisplayCount, displays.Base(  ) );

		FOR_EACH_VEC( info.m_Displays, dispIndex )
		{
			auto& disp = displays[dispIndex];
			auto& dispInfo = info.m_Displays[dispIndex];

			dispInfo.m_Display = disp;

			uint32 nModeCount;
			err = vkGetDisplayModePropertiesKHR( dev, disp.display, &nModeCount, NULL );
			ErrorIfNot( err == VK_SUCCESS, ("VK: getDisplayModePropertiesKHR( disp.displayMode, &nModeCount, NULL ) = %s", string_VkResult( err )) );
			dispInfo.m_Modes.SetCount( nModeCount );
			vkGetDisplayModePropertiesKHR( dev, disp.display, &nModeCount, dispInfo.m_Modes.Base(  ) );
		}

#ifdef _DEBUG
		memset( &info.m_ActualCaps, 0xDD, sizeof(info.m_ActualCaps) );
#endif

		info.m_ActualCaps.m_bDeviceOk = ComputeCapsFromVk( &info.m_ActualCaps, i );
		if ( !info.m_ActualCaps.m_bDeviceOk )
			continue;

		ReadVKSupportVersion( info.m_ActualCaps );

		// Read dxsupport.cfg which has config overrides for particular cards.
		ReadHardwareCaps( info.m_ActualCaps, info.m_ActualCaps.m_nMaxVKSupportVersion );

		// What's in "-shader" overrides dxsupport.cfg
		const char *pShaderParam = CommandLine()->ParmValue( "-shader" );
		if ( pShaderParam )
		{
			Q_strncpy( info.m_ActualCaps.m_pShaderDLL, pShaderParam, sizeof( info.m_ActualCaps.m_pShaderDLL ) );
		}
	}
}

//--------------------------------------------------------------------------------
// Code to detect support for texture border color (widely supported but the caps
// bit is messed up in drivers due to a stupid WHQL test that requires this to work
// with float textures which we don't generally care about wrt this address mode)
//--------------------------------------------------------------------------------
void CShaderDeviceMgrVk::CheckBorderColorSupport( HardwareCaps_t *pCaps, int nAdapter )
{
		pCaps->m_bSupportsBorderColor = false;
}

//--------------------------------------------------------------------------------
// Vendor-dependent code to detect support for various flavors of shadow mapping
//--------------------------------------------------------------------------------
void CShaderDeviceMgrVk::CheckVendorDependentShadowMappingSupport( HardwareCaps_t *pCaps, int nAdapter )
{
// 	// Set a default null texture format...may be overridden below by IHV-specific surface type
// 	pCaps->m_NullTextureFormat = IMAGE_FORMAT_ARGB8888;
// 	if ( m_pD3D->CheckDeviceFormat( nAdapter, DX8_DEVTYPE, D3DFMT_X8R8G8B8, D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, D3DFMT_R5G6B5 ) == S_OK )
// 	{
// 		pCaps->m_NullTextureFormat = IMAGE_FORMAT_RGB565;
// 	}
//
// 	if ( IsPC() || !IsX360() )
// 	{
// 		bool bToolsMode = IsWindows() && ( CommandLine()->CheckParm( "-tools" ) != NULL );
// 		bool bFound16Bit = false;
//
// 		if ( ( pCaps->m_VendorID == VENDORID_NVIDIA ) && ( pCaps->m_SupportsShaderModel_3_0  ) )	// ps_3_0 parts from nVidia
// 		{
// 			// First, test for null texture support
// 			if ( m_pD3D->CheckDeviceFormat( nAdapter, DX8_DEVTYPE, D3DFMT_X8R8G8B8, D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, NVFMT_NULL ) == S_OK )
// 			{
// 				pCaps->m_NullTextureFormat = IMAGE_FORMAT_NV_NULL;
// 			}
//
// 			//
// 			// NVIDIA has two no-PCF formats (these are not filtering modes, but surface formats
// 			//   NVFMT_RAWZ is supported by NV4x (not supported here yet...requires a dp3 to reconstruct in shader code, which doesn't seem to work)
// 			//   NVFMT_INTZ is supported on newer chips as of G8x (just read like ATI non-fetch4 mode)
// 			//
// /*
// 			if ( m_pD3D->CheckDeviceFormat( nAdapter, DX8_DEVTYPE, D3DFMT_X8R8G8B8, D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, NVFMT_INTZ ) == S_OK )
// 			{
// 				pCaps->m_ShadowDepthTextureFormat = IMAGE_FORMAT_NV_INTZ;
// 				pCaps->m_bSupportsFetch4 = false;
// 				pCaps->m_bSupportsShadowDepthTextures = true;
// 				return;
// 			}
// */
// 			if ( m_pD3D->CheckDeviceFormat( nAdapter, DX8_DEVTYPE, D3DFMT_X8R8G8B8, D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_TEXTURE, D3DFMT_D16 ) == S_OK )
// 			{
// 				pCaps->m_ShadowDepthTextureFormat = IMAGE_FORMAT_NV_DST16;
// 				pCaps->m_bSupportsFetch4 = false;
// 				pCaps->m_bSupportsShadowDepthTextures = true;
// 				bFound16Bit = true;
//
// 				if ( !bToolsMode )	// Tools will continue on and try for 24 bit...
// 					return;
// 			}
//
// 			if ( m_pD3D->CheckDeviceFormat( nAdapter, DX8_DEVTYPE, D3DFMT_X8R8G8B8, D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_TEXTURE, D3DFMT_D24S8 ) == S_OK )
// 			{
// 				pCaps->m_ShadowDepthTextureFormat = IMAGE_FORMAT_NV_DST24;
// 				pCaps->m_bSupportsFetch4 = false;
// 				pCaps->m_bSupportsShadowDepthTextures = true;
// 				return;
// 			}
//
// 			if ( bFound16Bit )		// Found 16 bit but not 24
// 				return;
// 		}
// 	}
//
// 	// Other vendor or old hardware
// 	pCaps->m_ShadowDepthTextureFormat = IMAGE_FORMAT_UNKNOWN;
// 	pCaps->m_bSupportsShadowDepthTextures = false;
// 	pCaps->m_bSupportsFetch4 = false;
}


//-----------------------------------------------------------------------------
// Vendor-dependent code to detect Alpha To Coverage Backdoors
//-----------------------------------------------------------------------------
void CShaderDeviceMgrVk::CheckVendorDependentAlphaToCoverage( HardwareCaps_t *pCaps, int nAdapter )
{
// 	pCaps->m_bSupportsAlphaToCoverage = false;
//
// 	// Bail out on OpenGL
// #ifdef DX_TO_GL_ABSTRACTION
// 	pCaps->m_bSupportsAlphaToCoverage	 = true;
// 	pCaps->m_AlphaToCoverageEnableValue	 = TRUE;
// 	pCaps->m_AlphaToCoverageDisableValue = FALSE;
// 	pCaps->m_AlphaToCoverageState		 = D3DRS_ADAPTIVETESS_Y; // Just match the NVIDIA state hackery
// 	return;
// #endif
//
// 	if ( pCaps->m_nVKSupportVersion < 90 )
// 		return;
//
// #ifdef _X360
// 	{
// 		pCaps->m_bSupportsAlphaToCoverage	 = true;
// 		pCaps->m_AlphaToCoverageEnableValue	 = TRUE;
// 		pCaps->m_AlphaToCoverageDisableValue = FALSE;
// 		pCaps->m_AlphaToCoverageState		 = D3DRS_ALPHATOMASKENABLE;
// 		return;
// 	}
// #endif // _X360
//
// 	if ( pCaps->m_VendorID == VENDORID_NVIDIA )
// 	{
// 		// nVidia has two modes...assume SSAA is superior to MSAA and hence more desirable (though it's probably not)
// 		//
// 		// Currently, they only seem to expose any of this on 7800 and up though older parts certainly
// 		// support at least the MSAA mode since they support it on OpenGL via the arb_multisample extension
// 		bool bNVIDIA_MSAA = false;
// 		bool bNVIDIA_SSAA = false;
//
// 		if ( m_pD3D->CheckDeviceFormat( nAdapter, DX8_DEVTYPE,					// Check MSAA version
// 			D3DFMT_X8R8G8B8, 0, D3DRTYPE_SURFACE,
// 			(D3DFORMAT)MAKEFOURCC('A', 'T', 'O', 'C')) == S_OK )
// 		{
// 			bNVIDIA_MSAA = true;
// 		}
//
// 		if ( m_pD3D->CheckDeviceFormat( nAdapter, DX8_DEVTYPE,					// Check SSAA version
// 			D3DFMT_X8R8G8B8, 0, D3DRTYPE_SURFACE,
// 			(D3DFORMAT)MAKEFOURCC('S', 'S', 'A', 'A')) == S_OK )
// 		{
// 			bNVIDIA_SSAA = true;
// 		}
//
// 		// nVidia pitches SSAA but we prefer ATOC
// 		if ( bNVIDIA_MSAA )//  || bNVIDIA_SSAA )
// 		{
// 			//			if ( bNVIDIA_SSAA )
// 			//				m_AlphaToCoverageEnableValue  = MAKEFOURCC('S', 'S', 'A', 'A');
// 			//			else
// 			pCaps->m_AlphaToCoverageEnableValue	= MAKEFOURCC('A', 'T', 'O', 'C');
//
// 			pCaps->m_AlphaToCoverageState = D3DRS_ADAPTIVETESS_Y;
// 			pCaps->m_AlphaToCoverageDisableValue = (DWORD)D3DFMT_UNKNOWN;
// 			pCaps->m_bSupportsAlphaToCoverage = true;
// 			return;
// 		}
// 	}
// 	else if ( pCaps->m_VendorID == VENDORID_ATI )
// 	{
// 		// Supported on all ATI parts...just go ahead and set the state when appropriate
// 		pCaps->m_AlphaToCoverageState		= D3DRS_POINTSIZE;
// 		pCaps->m_AlphaToCoverageEnableValue	= MAKEFOURCC('A','2','M','1');
// 		pCaps->m_AlphaToCoverageDisableValue = MAKEFOURCC('A','2','M','0');
// 		pCaps->m_bSupportsAlphaToCoverage = true;
// 		return;
// 	}
}

ConVar mat_hdr_level( "mat_hdr_level", "2", FCVAR_ARCHIVE );
ConVar mat_slopescaledepthbias_shadowmap( "mat_slopescaledepthbias_shadowmap", "16", FCVAR_CHEAT );

ConVar mat_depthbias_shadowmap(	"mat_depthbias_shadowmap", "0.0005", FCVAR_CHEAT  );

// For testing Fast Clip
ConVar mat_fastclip( "mat_fastclip", "0", FCVAR_CHEAT  );

//-----------------------------------------------------------------------------
// Determine capabilities
//-----------------------------------------------------------------------------
bool CShaderDeviceMgrVk::ComputeCapsFromVk( HardwareCaps_t *pCaps, int nAdapter )
{
// 	D3DCAPS caps;
// 	D3DADAPTER_IDENTIFIER9 ident;
// 	HRESULT hr;
//
// 	// NOTE: When getting the caps, we want to be limited by the hardware
// 	// even if we're running with software T&L...
// 	hr = m_pD3D->GetDeviceCaps( nAdapter, DX8_DEVTYPE, &caps );
// 	if ( FAILED( hr ) )
// 		return false;
//
// 	hr = m_pD3D->GetAdapterIdentifier( nAdapter, D3DENUM_WHQL_LEVEL, &ident );
// 	if ( FAILED( hr ) )
// 		return false;
//
// 	if ( IsOpenGL() )
// 	{
// 		if ( !ident.DeviceId && !ident.VendorId )
// 		{
// 			ident.DeviceId = 1; // fake default device/vendor ID for OpenGL
// 			ident.VendorId = 1;
// 		}
// 	}
//
// 	// Intended for debugging only
// 	if ( CommandLine()->CheckParm( "-force_device_id" ) )
// 	{
// 		const char *pDevID = CommandLine()->ParmValue( "-force_device_id", "" );
// 		if ( pDevID )
// 		{
// 			int nDevID = V_atoi( pDevID );	// use V_atoi for hex support
// 			if ( nDevID > 0 )
// 			{
// 				ident.DeviceId = nDevID;
// 			}
// 		}
// 	}
//
// 	// Intended for debugging only
// 	if ( CommandLine()->CheckParm( "-force_vendor_id" ) )
// 	{
// 		const char *pVendorID = CommandLine()->ParmValue( "-force_vendor_id", "" );
// 		if ( pVendorID )
// 		{
// 			int nVendorID = V_atoi( pVendorID );	// use V_atoi for hex support
// 			if ( pVendorID )
// 				ident.VendorId = nVendorID;
// 		}
// 	}
//
// 	Q_strncpy( pCaps->m_pDriverName, ident.Description, MATERIAL_ADAPTER_NAME_LENGTH );
// 	pCaps->m_VendorID = ident.VendorId;
// 	pCaps->m_DeviceID = ident.DeviceId;
// 	pCaps->m_SubSysID = ident.SubSysId;
// 	pCaps->m_Revision = ident.Revision;
//
// 	pCaps->m_nDriverVersionHigh =  ident.DriverVersion.HighPart;
// 	pCaps->m_nDriverVersionLow = ident.DriverVersion.LowPart;
//
// 	pCaps->m_pShaderDLL[0] = 0;
// 	pCaps->m_nMaxViewports = 1;
//
// 	pCaps->m_PreferDynamicTextures = ( caps.Caps2 & D3DCAPS2_DYNAMICTEXTURES ) ? 1 : 0;
//
// 	pCaps->m_HasProjectedBumpEnv = ( caps.TextureCaps & D3DPTEXTURECAPS_NOPROJECTEDBUMPENV ) == 0;
//
// 	pCaps->m_HasSetDeviceGammaRamp = (caps.Caps2 & D3DCAPS2_CANCALIBRATEGAMMA) != 0;
// 	pCaps->m_SupportsVertexShaders = ((caps.VertexShaderVersion >> 8) & 0xFF) >= 1;
// 	pCaps->m_SupportsPixelShaders = ((caps.PixelShaderVersion >> 8) & 0xFF) >= 1;
//
// 	pCaps->m_bScissorSupported = ( caps.RasterCaps & D3DPRASTERCAPS_SCISSORTEST ) !=  0;
//
// #if defined( DX8_COMPATABILITY_MODE )
// 	pCaps->m_SupportsPixelShaders_1_4  = false;
// 	pCaps->m_SupportsPixelShaders_2_0  = false;
// 	pCaps->m_SupportsPixelShaders_2_b  = false;
// 	pCaps->m_SupportsVertexShaders_2_0 = false;
// 	pCaps->m_SupportsShaderModel_3_0  = false;
// 	pCaps->m_SupportsMipmappedCubemaps = false;
// #else
// 	pCaps->m_SupportsPixelShaders_1_4 = ( caps.PixelShaderVersion & 0xffff ) >= 0x0104;
// 	pCaps->m_SupportsPixelShaders_2_0 = ( caps.PixelShaderVersion & 0xffff ) >= 0x0200;
// 	pCaps->m_SupportsPixelShaders_2_b = ( ( caps.PixelShaderVersion & 0xffff ) >= 0x0200) && (caps.PS20Caps.NumInstructionSlots >= 512); // More caps to this, but this will do
// 	pCaps->m_SupportsVertexShaders_2_0 = ( caps.VertexShaderVersion & 0xffff ) >= 0x0200;
// 	pCaps->m_SupportsShaderModel_3_0 = ( caps.PixelShaderVersion & 0xffff ) >= 0x0300;
// 	pCaps->m_SupportsMipmappedCubemaps = ( caps.TextureCaps & D3DPTEXTURECAPS_MIPCUBEMAP ) ? true : false;
// #endif
//
// 	// Slam this off for OpenGL
// 	if ( IsOpenGL() )
// 	{
// 		pCaps->m_SupportsShaderModel_3_0 = false;
// 	}
//
// 	// Slam 3.0 shaders off for Intel
// 	if ( pCaps->m_VendorID == VENDORID_INTEL )
// 	{
// 		pCaps->m_SupportsShaderModel_3_0 = false;
// 	}
//
// 	pCaps->m_MaxVertexShader30InstructionSlots = 0;
// 	pCaps->m_MaxPixelShader30InstructionSlots  = 0;
//
// 	if ( pCaps->m_SupportsShaderModel_3_0 )
// 	{
// 		pCaps->m_MaxVertexShader30InstructionSlots = caps.MaxVertexShader30InstructionSlots;
// 		pCaps->m_MaxPixelShader30InstructionSlots  = caps.MaxPixelShader30InstructionSlots;
// 	}
//
// 	if( CommandLine()->CheckParm( "-nops2b" ) )
// 	{
// 		pCaps->m_SupportsPixelShaders_2_b = false;
// 	}
//
// 	pCaps->m_bSoftwareVertexProcessing = false;
// 	if ( IsWindows() && CommandLine()->CheckParm( "-mat_softwaretl" ) )
// 	{
// 		pCaps->m_bSoftwareVertexProcessing = true;
// 	}
//
// 	if ( IsWindows() && !( caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT ) )
// 	{
// 		// no hardware t&l. . use software
// 		pCaps->m_bSoftwareVertexProcessing = true;
// 	}
//
// 	// Set mat_forcedynamic if software vertex processing since the software vp pipe has
// 	// problems with sparse vertex buffers (it transforms the whole thing.)
// 	if ( pCaps->m_bSoftwareVertexProcessing )
// 	{
// 		mat_forcedynamic.SetValue( 1 );
// 	}
//
// 	if ( pCaps->m_bSoftwareVertexProcessing )
// 	{
// 		pCaps->m_SupportsVertexShaders = true;
// 		pCaps->m_SupportsVertexShaders_2_0 = true;
// 	}
//
// #ifdef OSX
// 	// Static control flow is disabled by default on OSX (the Mac version of togl has known bugs preventing this path from working properly that we've fixed in togl linux/win)
// 	pCaps->m_bSupportsStaticControlFlow = CommandLine()->CheckParm( "-glslcontrolflow" ) != NULL;
// #else
// 	pCaps->m_bSupportsStaticControlFlow = !CommandLine()->CheckParm( "-noglslcontrolflow" );
// #endif
//
// 	// NOTE: Texture stages is a fixed-function concept
// 	// NOTE: Normally, the number of texture units == the number of texture
// 	// stages except for NVidia hardware, which reports more stages than units.
// 	// The reason for this is because they expose the inner hardware pixel
// 	// pipeline through the extra stages. The only thing we use stages for
// 	// in the hardware is for configuring the color + alpha args + ops.
// 	pCaps->m_NumSamplers = caps.MaxSimultaneousTextures;
// 	pCaps->m_NumTextureStages = caps.MaxTextureBlendStages;
// 	if ( pCaps->m_SupportsPixelShaders_2_0 )
// 	{
// 		pCaps->m_NumSamplers = 16;
// 	}
// 	else
// 	{
// 		Assert( pCaps->m_NumSamplers <= pCaps->m_NumTextureStages );
// 	}
//
// 	// Clamp
// 	pCaps->m_NumSamplers = min( pCaps->m_NumSamplers, (int)MAX_SAMPLERS );
// 	pCaps->m_NumTextureStages = min( pCaps->m_NumTextureStages, (int)MAX_TEXTURE_STAGES );
//
// 	if ( D3DSupportsCompressedTextures() )
// 	{
// 		pCaps->m_SupportsCompressedTextures = COMPRESSED_TEXTURES_ON;
// 	}
// 	else
// 	{
// 		pCaps->m_SupportsCompressedTextures = COMPRESSED_TEXTURES_OFF;
// 	}
//
// 	pCaps->m_bSupportsAnisotropicFiltering = (caps.TextureFilterCaps & D3DPTFILTERCAPS_MINFANISOTROPIC) != 0;
// 	pCaps->m_bSupportsMagAnisotropicFiltering = (caps.TextureFilterCaps & D3DPTFILTERCAPS_MAGFANISOTROPIC) != 0;
//
// 	// OpenGL does not support this--at least not on OSX which is the primary GL target, so just don't use that path on GL at all.
// #if !defined( DX_TO_GL_ABSTRACTION )
// 	pCaps->m_bCanStretchRectFromTextures = ( ( caps.DevCaps2 & D3DDEVCAPS2_CAN_STRETCHRECT_FROM_TEXTURES ) != 0 ) && ( pCaps->m_VendorID != VENDORID_INTEL );
// #else
// 	pCaps->m_bCanStretchRectFromTextures = false;
// #endif
//
// 	pCaps->m_nMaxAnisotropy = pCaps->m_bSupportsAnisotropicFiltering ? caps.MaxAnisotropy : 1;
//
// 	pCaps->m_SupportsCubeMaps = ( caps.TextureCaps & D3DPTEXTURECAPS_CUBEMAP ) ? true : false;
// 	pCaps->m_SupportsNonPow2Textures =
// 		( !( caps.TextureCaps & D3DPTEXTURECAPS_POW2 ) ||
// 		( caps.TextureCaps & D3DPTEXTURECAPS_NONPOW2CONDITIONAL ) );
//
// 	Assert( caps.TextureCaps & D3DPTEXTURECA PS_PROJECTED );
//
// 	if ( pCaps->m_bSoftwareVertexProcessing )
// 	{
// 		// This should be pushed down based on pixel shaders.
// 		pCaps->m_NumVertexShaderConstants = 256;
// 		pCaps->m_NumBooleanVertexShaderConstants = pCaps->m_SupportsPixelShaders_2_0 ? 16 : 0;	// 2.0 parts have 16 bool vs registers
// 		pCaps->m_NumBooleanPixelShaderConstants = pCaps->m_SupportsPixelShaders_2_0 ? 16 : 0;	// 2.0 parts have 16 bool ps registers
// 		pCaps->m_NumIntegerVertexShaderConstants = pCaps->m_SupportsPixelShaders_2_0 ? 16 : 0;	// 2.0 parts have 16 bool vs registers
// 		pCaps->m_NumIntegerPixelShaderConstants = pCaps->m_SupportsPixelShaders_2_0 ? 16 : 0;	// 2.0 parts have 16 bool ps registers
// 	}
// 	else
// 	{
// 		pCaps->m_NumVertexShaderConstants = caps.MaxVertexShaderConst;
// 		if ( CommandLine()->FindParm( "-limitvsconst" ) )
// 		{
// 			pCaps->m_NumVertexShaderConstants = min( 256, pCaps->m_NumVertexShaderConstants );
// 		}
// 		pCaps->m_NumBooleanVertexShaderConstants = pCaps->m_SupportsPixelShaders_2_0 ? 16 : 0;	// 2.0 parts have 16 bool vs registers
// 		pCaps->m_NumBooleanPixelShaderConstants = pCaps->m_SupportsPixelShaders_2_0 ? 16 : 0;	// 2.0 parts have 16 bool ps registers
//
// 		// This is a little misleading...this is really 16 int4 registers
// 		pCaps->m_NumIntegerVertexShaderConstants = pCaps->m_SupportsPixelShaders_2_0 ? 16 : 0;	// 2.0 parts have 16 bool vs registers
// 		pCaps->m_NumIntegerPixelShaderConstants = pCaps->m_SupportsPixelShaders_2_0 ? 16 : 0;	// 2.0 parts have 16 bool ps registers
// 	}
//
// 	if ( pCaps->m_SupportsPixelShaders )
// 	{
// 		if ( pCaps->m_SupportsPixelShaders_2_0 )
// 		{
// 			pCaps->m_NumPixelShaderConstants = 32;
// 		}
// 		else
// 		{
// 			pCaps->m_NumPixelShaderConstants = 8;
// 		}
// 	}
// 	else
// 	{
// 		pCaps->m_NumPixelShaderConstants = 0;
// 	}
//
// 	pCaps->m_SupportsHardwareLighting = (caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) != 0;
//
// 	pCaps->m_MaxNumLights = caps.MaxActiveLights;
// 	if ( pCaps->m_MaxNumLights > MAX_NUM_LIGHTS )
// 	{
// 		pCaps->m_MaxNumLights = MAX_NUM_LIGHTS;
// 	}
//
// 	if ( IsOpenGL() )
// 	{
// 		// Set according to control flow bit on OpenGL
// 		pCaps->m_MaxNumLights = MIN( pCaps->m_MaxNumLights, ( pCaps->m_bSupportsStaticControlFlow && pCaps->m_SupportsPixelShaders_2_b ) ? MAX_NUM_LIGHTS : ( MAX_NUM_LIGHTS - 2 ) );
// 	}
//
// 	if ( pCaps->m_bSoftwareVertexProcessing )
// 	{
// 		pCaps->m_SupportsHardwareLighting = true;
// 		pCaps->m_MaxNumLights = 2;
// 	}
// 	pCaps->m_MaxTextureWidth = caps.MaxTextureWidth;
// 	pCaps->m_MaxTextureHeight = caps.MaxTextureHeight;
// 	pCaps->m_MaxTextureDepth = caps.MaxVolumeExtent ? caps.MaxVolumeExtent : 1;
// 	pCaps->m_MaxTextureAspectRatio = caps.MaxTextureAspectRatio;
// 	if ( pCaps->m_MaxTextureAspectRatio == 0 )
// 	{
// 		pCaps->m_MaxTextureAspectRatio = max( pCaps->m_MaxTextureWidth, pCaps->m_MaxTextureHeight);
// 	}
// 	pCaps->m_MaxPrimitiveCount = caps.MaxPrimitiveCount;
// 	pCaps->m_MaxBlendMatrices = caps.MaxVertexBlendMatrices;
// 	pCaps->m_MaxBlendMatrixIndices = caps.MaxVertexBlendMatrixIndex;
//
// 	bool addSupported = (caps.TextureOpCaps & D3DTEXOPCAPS_ADD) != 0;
// 	bool modSupported = (caps.TextureOpCaps & D3DTEXOPCAPS_MODULATE2X) != 0;
//
// 	pCaps->m_bNeedsATICentroidHack = false;
// 	pCaps->m_bDisableShaderOptimizations = false;
//
// 	pCaps->m_SupportsMipmapping = true;
// 	pCaps->m_SupportsOverbright = true;
//
// 	// Thank you to all you driver writers who actually correctly return caps
// 	if ( !modSupported || !addSupported )
// 	{
// 		Assert( 0 );
// 		pCaps->m_SupportsOverbright = false;
// 	}
//
// 	// Check if ZBias and SlopeScaleDepthBias are supported. .if not, tweak the projection matrix instead
// 	// for polyoffset.
// 	pCaps->m_ZBiasAndSlopeScaledDepthBiasSupported =
// 		( ( caps.RasterCaps & D3DPRASTERCAPS_DEPTHBIAS) != 0 ) &&
// 		( ( caps.RasterCaps & D3DPRASTERCAPS_SLOPESCALEDEPTHBIAS ) != 0 );
// 	if ( IsX360() )
// 	{
// 		// driver lies, force it
// 		pCaps->m_ZBiasAndSlopeScaledDepthBiasSupported = true;
// 	}
//
// 	// Spheremapping supported?
// 	pCaps->m_bSupportsSpheremapping = (caps.VertexProcessingCaps & D3DVTXPCAPS_TEXGEN_SPHEREMAP) != 0;
//
// 	// How many user clip planes?
// 	pCaps->m_MaxUserClipPlanes = caps.MaxUserClipPlanes;
// 	if ( CommandLine()->CheckParm( "-nouserclip" ) /* || (IsOpenGL() && (!CommandLine()->FindParm("-glslmode"))) || r_emulategl.GetBool() */ )
// 	{
// 		// rbarris 03Feb10: this now ignores POSIX / -glslmode / r_emulategl because we're defaulting GLSL mode "on".
// 		// so this will mean that the engine will always ask for user clip planes.
// 		// this will misbehave under ARB mode, since ARB shaders won't respect that state.
// 		// it's difficult to make this fluid without teaching the engine about a cap that could change during run.
//
// 		pCaps->m_MaxUserClipPlanes = 0;
// 	}
//
// 	if ( pCaps->m_MaxUserClipPlanes > MAXUSERCLIPPLANES )
// 	{
// 		pCaps->m_MaxUserClipPlanes = MAXUSERCLIPPLANES;
// 	}
//
// 	pCaps->m_FakeSRGBWrite = false;
// 	pCaps->m_CanDoSRGBReadFromRTs = true;
// 	pCaps->m_bSupportsGLMixedSizeTargets = false;
// #ifdef DX_TO_GL_ABSTRACTION
// 	// using #if because we're referencing fields in the RHS which don't exist in Windows headers for the caps9 struct
// 	pCaps->m_FakeSRGBWrite = caps.FakeSRGBWrite != 0;
// 	pCaps->m_CanDoSRGBReadFromRTs = caps.CanDoSRGBReadFromRTs != 0;
// 	pCaps->m_bSupportsGLMixedSizeTargets = caps.MixedSizeTargets != 0;
// #endif
//
// 	// Query for SRGB support as needed for our DX 9 stuff
// 	if ( IsPC() || !IsX360() )
// 	{
// 		pCaps->m_SupportsSRGB = ( D3D()->CheckDeviceFormat( nAdapter, DX8_DEVTYPE, D3DFMT_X8R8G8B8, D3DUSAGE_QUERY_SRGBREAD, D3DRTYPE_TEXTURE, D3DFMT_DXT1 ) == S_OK);
//
// 		if ( pCaps->m_SupportsSRGB )
// 		{
// 			pCaps->m_SupportsSRGB = ( D3D()->CheckDeviceFormat( nAdapter, DX8_DEVTYPE, D3DFMT_X8R8G8B8, D3DUSAGE_QUERY_SRGBREAD | D3DUSAGE_QUERY_SRGBWRITE, D3DRTYPE_TEXTURE, D3DFMT_A8R8G8B8 ) == S_OK);
// 		}
// 	}
// 	else
// 	{
// 		// 360 does support it, but is queried in the wrong manner, so force it
// 		pCaps->m_SupportsSRGB = true;
// 	}
//
// 	if ( CommandLine()->CheckParm( "-nosrgb" ) )
// 	{
// 		pCaps->m_SupportsSRGB = false;
// 	}
//
// 	pCaps->m_bSupportsVertexTextures = ( D3D()->CheckDeviceFormat( nAdapter, DX8_DEVTYPE, D3DFMT_X8R8G8B8,
// 		D3DUSAGE_QUERY_VERTEXTEXTURE, D3DRTYPE_TEXTURE, D3DFMT_R32F ) == S_OK );
//
// 	if ( IsOpenGL() )
// 	{
// 		pCaps->m_bSupportsVertexTextures = false;
// 	}
//
// 	// FIXME: vs30 has a fixed setting here at 4.
// 	// Future hardware will need some other way of computing this.
// 	pCaps->m_nVertexTextureCount = pCaps->m_bSupportsVertexTextures ? 4 : 0;
//
// 	// FIXME: How do I actually compute this?
// 	pCaps->m_nMaxVertexTextureDimension = pCaps->m_bSupportsVertexTextures ? 4096 : 0;
//
// 	// Does the device support filterable int16 textures?
// 	bool bSupportsInteger16Textures =
// 		( D3D()->CheckDeviceFormat( nAdapter, DX8_DEVTYPE,
// 		D3DFMT_X8R8G8B8, D3DUSAGE_QUERY_FILTER,
// 		D3DRTYPE_TEXTURE, D3DFMT_A16B16G16R16 ) == S_OK );
//
// 	// Does the device support filterable fp16 textures?
// 	bool bSupportsFloat16Textures =
// 		( D3D()->CheckDeviceFormat( nAdapter, DX8_DEVTYPE,
// 		D3DFMT_X8R8G8B8, D3DUSAGE_QUERY_FILTER,
// 		D3DRTYPE_TEXTURE, D3DFMT_A16B16G16R16F ) == S_OK );
//
// 	// Does the device support blendable fp16 render targets?
// 	bool bSupportsFloat16RenderTargets =
// 		( D3D()->CheckDeviceFormat( nAdapter, DX8_DEVTYPE,
// 		D3DFMT_X8R8G8B8, D3DUSAGE_QUERY_POSTPIXELSHADER_BLENDING | D3DUSAGE_RENDERTARGET,
// 		D3DRTYPE_TEXTURE, D3DFMT_A16B16G16R16F ) == S_OK );
//
// 	// Essentially a proxy for a DX10 device running DX9 code path
// 	pCaps->m_bSupportsFloat32RenderTargets = ( D3D()->CheckDeviceFormat( nAdapter, DX8_DEVTYPE,
// 	D3DFMT_X8R8G8B8, D3DUSAGE_QUERY_POSTPIXELSHADER_BLENDING | D3DUSAGE_RENDERTARGET,
// 		D3DRTYPE_TEXTURE, D3DFMT_A32B32G32R32F ) == S_OK );
//
// 	pCaps->m_bFogColorSpecifiedInLinearSpace = false;
// 	pCaps->m_bFogColorAlwaysLinearSpace = false;
//
// 	// Assume not DX10.  Check below.
// 	pCaps->m_bDX10Card = false;
// 	pCaps->m_bDX10Blending = false;
//
// 	if ( IsOpenGL() && ( pCaps->m_VendorID == 1 ) )
// 	{
// 		// Linux/Win OpenGL - always assume the device supports DX10 style blending
// 		pCaps->m_bFogColorAlwaysLinearSpace = true;
// 		pCaps->m_bDX10Card = true;
// 		pCaps->m_bDX10Blending = true;
// 	}
//
// 	// NVidia wants fog color to be specified in linear space
// 	if ( IsPC() && pCaps->m_SupportsSRGB )
// 	{
// 		if ( pCaps->m_VendorID == VENDORID_NVIDIA )
// 		{
// 			pCaps->m_bFogColorSpecifiedInLinearSpace = true;
//
// 			if ( IsOpenGL() )
// 			{
// 				// If we're not the Quadro 4500 or GeForce 7x000, we're an NVIDIA DX10 part on MacOS
// 				if ( !( (pCaps->m_DeviceID == 0x009d) || ( (pCaps->m_DeviceID >= 0x0391) && (pCaps->m_DeviceID <= 0x0395) ) ) )
// 				{
// 					pCaps->m_bFogColorAlwaysLinearSpace = true;
// 					pCaps->m_bDX10Card = true;
// 					pCaps->m_bDX10Blending = true;
// 				}
// 			}
// 			else
// 			{
// 				// On G80 and later, always specify in linear space
// 				if ( pCaps->m_bSupportsFloat32RenderTargets )
// 				{
// 					pCaps->m_bFogColorAlwaysLinearSpace = true;
// 					pCaps->m_bDX10Card = true;
// 					pCaps->m_bDX10Blending = true;
// 				}
// 			}
// 		}
// 		else if ( pCaps->m_VendorID == VENDORID_ATI )
// 		{
// 			if ( IsOpenGL() )
// 			{
// 				// If we're not a Radeon X1x00 (device IDs in this range), we're a DX10 chip
// 				if ( !( (pCaps->m_DeviceID >= 0x7109) && (pCaps->m_DeviceID <= 0x7291) ) )
// 				{
// 					pCaps->m_bFogColorSpecifiedInLinearSpace = true;
// 					pCaps->m_bFogColorAlwaysLinearSpace = true;
// 					pCaps->m_bDX10Card = true;
// 					pCaps->m_bDX10Blending = true;
// 				}
// 			}
// 			else
// 			{
// 				// Check for DX10 part
// 				pCaps->m_bDX10Card = pCaps->m_SupportsShaderModel_3_0 &&
// 				( pCaps->m_MaxVertexShader30InstructionSlots > 1024 ) &&
// 				( pCaps->m_MaxPixelShader30InstructionSlots > 512 ) ;
//
// 				// On ATI, DX10 card means DX10 blending
// 				pCaps->m_bDX10Blending = pCaps->m_bDX10Card;
//
// 				if( pCaps->m_bDX10Blending )
// 				{
// 					pCaps->m_bFogColorSpecifiedInLinearSpace = true;
// 					pCaps->m_bFogColorAlwaysLinearSpace = true;
// 				}
// 			}
// 		}
// 		else if ( pCaps->m_VendorID == VENDORID_INTEL )
// 		{
// 			// Intel does not have performant vertex textures
// 			pCaps->m_bDX10Card = false;
//
// 			// Intel supports DX10 SRGB on Broadwater and better
// 			// The two checks are for devices from GMA generation (0x29A2-0x2A43) and HD graphics (0x0042-0x2500)
// 			pCaps->m_bDX10Blending = ( ( pCaps->m_DeviceID >= 0x29A2 ) && ( pCaps->m_DeviceID <= 0x2A43  ) ) ||
// 									 ( ( pCaps->m_DeviceID >= 0x0042 ) && ( pCaps->m_DeviceID <= 0x2500  ) );
//
// 			if( pCaps->m_bDX10Blending )
// 			{
// 				pCaps->m_bFogColorSpecifiedInLinearSpace = true;
// 				pCaps->m_bFogColorAlwaysLinearSpace = true;
// 			}
// 		}
// 	}
//
//
// #ifdef TOGLES
// 	bSupportsInteger16Textures = caps.SupportInt16Format;
// #endif
//
// 	// Do we have everything necessary to run with integer HDR?  Note that
// 	// even if we don't support integer 16-bit/component textures, we
// 	// can still run in this mode if fp16 textures are supported.
// 	bool bSupportsIntegerHDR = pCaps->m_SupportsPixelShaders_2_0 &&
// 		pCaps->m_SupportsVertexShaders_2_0 &&
// 		//		(caps.Caps3 & D3DCAPS3_ALPHA_FULLSCREEN_FLIP_OR_DISCARD) &&
// 		//		(caps.PrimitiveMiscCaps & D3DPMISCCAPS_SEPARATEALPHABLEND) &&
// 		bSupportsInteger16Textures &&
// 		pCaps->m_SupportsSRGB;
//
// 	// Do we have everything necessary to run with float HDR?
// 	bool bSupportsFloatHDR = pCaps->m_SupportsShaderModel_3_0 &&
// 		//		(caps.Caps3 & D3DCAPS3_ALPHA_FULLSCREEN_FLIP_OR_DISCARD) &&
// 		//		(caps.PrimitiveMiscCaps & D3DPMISCCAPS_SEPARATEALPHABLEND) &&
// 		bSupportsFloat16Textures &&
// 		bSupportsFloat16RenderTargets &&
// 		pCaps->m_SupportsSRGB &&
// 		!IsX360();
//
// 	pCaps->m_MaxHDRType = HDR_TYPE_NONE;
// 	if ( bSupportsFloatHDR )
// 		pCaps->m_MaxHDRType = HDR_TYPE_FLOAT;
// 	else
// 		if ( bSupportsIntegerHDR )
// 			pCaps->m_MaxHDRType = HDR_TYPE_INTEGER;
//
// 	if ( bSupportsFloatHDR  && ( mat_hdr_level.GetInt() == 3 ) )
// 	{
// 		pCaps->m_HDRType = HDR_TYPE_FLOAT;
// 	}
// 	else if ( bSupportsIntegerHDR )
// 	{
// 		pCaps->m_HDRType = HDR_TYPE_INTEGER;
// 	}
// 	else
// 	{
// 		pCaps->m_HDRType = HDR_TYPE_NONE;
// 	}
//
// 	pCaps->m_bColorOnSecondStream = caps.MaxStreams > 1;
//
// 	pCaps->m_bSupportsStreamOffset = ( ( caps.DevCaps2 & D3DDEVCAPS2_STREAMOFFSET ) &&	// Tie these caps together since we want to filter out
// 										pCaps->m_SupportsPixelShaders_2_0 );			// any DX8 parts which export D3DDEVCAPS2_STREAMOFFSET
//
// 	pCaps->m_flMinGammaControlPoint = 0.0f;
// 	pCaps->m_flMaxGammaControlPoint = 65535.0f;
// 	pCaps->m_nGammaControlPointCount = 256;
//
// 	// Compute the effective DX support level based on all the other caps
// 	ComputeDXSupportLevel( *pCaps );
// 	int nCmdlineMaxDXLevel = CommandLine()->ParmValue( "-maxdxlevel", 0 );
// 	if ( IsOpenGL() && ( nCmdlineMaxDXLevel > 0 ) )
// 	{
// 		// Prevent customers from slamming us below DX level 90 in OpenGL mode.
// 		nCmdlineMaxDXLevel = MAX( nCmdlineMaxDXLevel, 90 );
// 	}
// 	if( nCmdlineMaxDXLevel > 0 )
// 	{
// 		pCaps->m_nMaxDXSupportLevel = min( pCaps->m_nMaxDXSupportLevel, nCmdlineMaxDXLevel );
// 	}
// 	pCaps->m_nVKSupportVersion = pCaps->m_nMaxDXSupportLevel;
//
// 	int nModelIndex = pCaps->m_nVKSupportVersion < 90 ? VERTEX_SHADER_MODEL - 10 : VERTEX_SHADER_MODEL;
// 	pCaps->m_MaxVertexShaderBlendMatrices = (pCaps->m_NumVertexShaderConstants - nModelIndex) / 3;
//
// 	if ( pCaps->m_MaxVertexShaderBlendMatrices > NUM_MODEL_TRANSFORMS )
// 	{
// 		pCaps->m_MaxVertexShaderBlendMatrices = NUM_MODEL_TRANSFORMS;
// 	}
//
// 	CheckBorderColorSupport( pCaps, nAdapter );
//
// 	// This may get more complex if we start using multiple flavors of compressed vertex - for now it's "on or off"
// 	pCaps->m_SupportsCompressedVertices = ( pCaps->m_nVKSupportVersion >= 90 ) && ( pCaps->m_CanDoSRGBReadFromRTs ) ? VERTEX_COMPRESSION_ON : VERTEX_COMPRESSION_NONE;
// 	if ( CommandLine()->CheckParm( "-no_compressed_verts" ) )						  // m_CanDoSRGBReadFromRTs limits us to Snow Leopard or later on OSX
// 	{
// 		pCaps->m_SupportsCompressedVertices = VERTEX_COMPRESSION_NONE;
// 	}
//
// 	// Various vendor-dependent checks...
// 	CheckVendorDependentAlphaToCoverage( pCaps, nAdapter );
// 	CheckVendorDependentShadowMappingSupport( pCaps, nAdapter );
//
// 	// If we're not on a 3.0 part, these values are more appropriate (X800 & X850 parts from ATI do shadow mapping but not 3.0 )
// 	if ( !IsOpenGL() )
// 	{
// 		if ( !pCaps->m_SupportsShaderModel_3_0 )
// 		{
// 			mat_slopescaledepthbias_shadowmap.SetValue( 5.9f );
// 			mat_depthbias_shadowmap.SetValue( 0.003f );
// 		}
// 	}
//
// 	if( pCaps->m_MaxUserClipPlanes == 0 )
// 	{
// 		pCaps->m_UseFastClipping = true;
// 	}
//
// 	pCaps->m_MaxSimultaneousRenderTargets = caps.NumSimultaneousRTs;

	return true;
}

//-----------------------------------------------------------------------------
// Compute the effective DX support level based on all the other caps
//-----------------------------------------------------------------------------
void CShaderDeviceMgrVk::ComputeVKSupportVersion( HardwareCaps_t &caps )
{
	// // NOTE: Support level is actually DX level * 10 + subversion
	// // So, 70 = DX7, 80 = DX8, 81 = DX8 w/ 1.4 pixel shaders
	// // 90 = DX9 w/ 2.0 pixel shaders
	// // 95 = DX9 w/ 3.0 pixel shaders and vertex textures
	// // 98 = DX9 XBox360
	// // NOTE: 82 = NVidia nv3x cards, which can't run dx9 fast
	//
	// // FIXME: Improve this!! There should be a whole list of features
	// // we require in order to be considered a DX7 board, DX8 board, etc.
	//
	// if ( IsX360() )
	// {
	// 	caps.m_nMaxDXSupportLevel = 98;
	// 	return;
	// }
	//
	// bool bIsOpenGL = IsOpenGL();
	//
	// if ( caps.m_SupportsShaderModel_3_0 && !bIsOpenGL ) // Note that we don't tie vertex textures to 30 shaders anymore
	// {
	// 	caps.m_nMaxDXSupportLevel = 95;
	// 	return;
	// }
	//
	// // NOTE: sRGB is currently required for DX90 because it isn't doing
	// // gamma correctly if that feature doesn't exist
	// if ( caps.m_SupportsVertexShaders_2_0 && caps.m_SupportsPixelShaders_2_0 && caps.m_SupportsSRGB )
	// {
	// 	caps.m_nMaxDXSupportLevel = 90;
	// 	return;
	// }
	//
	// if ( caps.m_SupportsPixelShaders && caps.m_SupportsVertexShaders )// && caps.m_bColorOnSecondStream)
	// {
	// 	if (caps.m_SupportsPixelShaders_1_4)
	// 	{
	// 		caps.m_nMaxDXSupportLevel = 81;
	// 		return;
	// 	}
	// 	caps.m_nMaxDXSupportLevel = 80;
	// 	return;
	// }
	//
	// if( caps.m_SupportsCubeMaps && ( caps.m_MaxBlendMatrices >= 2 ) )
	// {
	// 	caps.m_nMaxDXSupportLevel = 70;
	// 	return;
	// }
	//
	// if ( ( caps.m_NumSamplers >= 2) && caps.m_SupportsMipmapping )
	// {
	// 	caps.m_nMaxDXSupportLevel = 60;
	// 	return;
	// }
	//
	// Assert( 0 );
	// // we don't support this!
	// caps.m_nMaxDXSupportLevel = 50;
}



//-----------------------------------------------------------------------------
// Gets the number of adapters...
//-----------------------------------------------------------------------------
int CShaderDeviceMgrVk::GetDeviceCount() const
{
	// FIXME: Remove call to InitAdapterInfo once Steam startup issues are resolved.
	// const_cast<CShaderDeviceMgrVk*>( this )->InitAdapterInfo();

	return m_physicalDevices.Count();
}


//-----------------------------------------------------------------------------
// Returns info about each adapter
//-----------------------------------------------------------------------------
void CShaderDeviceMgrVk::GetDeviceInfo( int nAdapter, MaterialAdapterInfo_t& info ) const
{
	// FIXME: Remove call to InitAdapterInfo once Steam startup issues are resolved.
	// const_cast<CShaderDeviceMgrVk*>( this )->InitAdapterInfo();

	Assert( ( nAdapter >= 0 ) && ( nAdapter < m_physicalDevices.Count() ) );
	const HardwareCaps_t &caps = m_physicalDevices[ nAdapter ].m_ActualCaps;
	memcpy( &info, &caps, sizeof(MaterialAdapterInfo_t) );
}


//-----------------------------------------------------------------------------
// Sets the adapter
//-----------------------------------------------------------------------------
bool CShaderDeviceMgrVk::SetAdapter( int nAdapter, int nAdapterFlags )
{
	LOCK_SHADERAPI();

	// FIXME:
	//	g_pShaderDeviceVk->m_bReadPixelsEnabled = (nAdapterFlags & MATERIAL_INIT_READ_PIXELS_ENABLED) != 0;

	// Set up hardware information for this adapter...

	g_pShaderDeviceVk->m_DisplayAdapter = nAdapter;
	if ( g_pShaderDeviceVk->m_DisplayAdapter >= (uint32)GetDeviceCount() )
	{
		g_pShaderDeviceVk->m_DisplayAdapter = 0;
	}

	// backward compat
	if ( !g_pShaderDeviceVk->OnAdapterSet() )
		return false;

	ShaderDeviceInfo_t deviceInfo{};

	if ( !g_pShaderDeviceVk->InitDevice( /*hwnd*/ 0, nAdapter, deviceInfo ) )
	{
		Warning( "Unable to initialize vk device!\n" );
		return false;
	}

	g_pShaderDevice = g_pShaderDeviceVk;

	return true;
}


//-----------------------------------------------------------------------------
// Returns the number of modes
//-----------------------------------------------------------------------------
int CShaderDeviceMgrVk::GetModeCount( int nAdapter, int nDisplay ) const
{
	LOCK_SHADERAPI();
	Assert( g_vkInstance && (nAdapter < GetDeviceCount() ) );

	uint32 nCount;
	VkDisplayKHR disp;

	uint32_t displayPropCount = 0;
	auto err = vkGetDisplayModePropertiesKHR( m_physicalDevices[nAdapter].m_PhysicalDevice, m_physicalDevices[nAdapter].m_Displays[nDisplay].m_Display.display, &displayPropCount, NULL);
	ErrorIfNot( err == VK_SUCCESS, ("VK: getDisplayPropertiesKHR() = %s", string_VkResult(err)) );
	return displayPropCount;
}


//-----------------------------------------------------------------------------
// Returns mode information..
//-----------------------------------------------------------------------------
void CShaderDeviceMgrVk::GetModeInfo( ShaderDisplayMode_t *pInfo, int nAdapter, int nDisplay, int nMode ) const
{
	Assert( pInfo->m_nVersion == SHADER_DISPLAY_MODE_VERSION );

	LOCK_SHADERAPI();
	Assert( g_vkInstance && (nAdapter < GetDeviceCount() ) );
	Assert( nDisplay < GetModeCount( nAdapter, nDisplay ) );
	Assert( nMode < GetModeCount( nAdapter, nDisplay ) );

	auto mode = m_physicalDevices[nAdapter].m_Displays[nDisplay].m_Modes[nMode];

	pInfo->m_nWidth = mode.parameters.visibleRegion.width;
	pInfo->m_nHeight = mode.parameters.visibleRegion.width;
	pInfo->m_Format = IMAGE_FORMAT_RGBA8888;
	pInfo->m_nRefreshRateNumerator = mode.parameters.refreshRate;
	pInfo->m_nRefreshRateDenominator = 1;
}


//-----------------------------------------------------------------------------
// Returns the current mode information for an adapter
//-----------------------------------------------------------------------------
void CShaderDeviceMgrVk::GetCurrentModeInfo( ShaderDisplayMode_t* pInfo, int nAdapter ) const
{
	Assert( pInfo->m_nVersion == SHADER_DISPLAY_MODE_VERSION );

	LOCK_SHADERAPI();
	Assert( g_vkInstance );

	const VkPhysicalDevice& physicalDevice = m_physicalDevices[nAdapter].m_PhysicalDevice;

	CUtlVector<VkSurfaceFormatKHR> formats;
	uint32 formatCount = 0;
	// Получение поддерживаемых форматов поверхности

	// Assert( m_surface != VK_NULL_HANDLE );
	// auto err = vkGetPhysicalDeviceSurfaceFormatsKHR( physicalDevice, m_surface, &formatCount, NULL );
	// // auto err = physicalDevice.getSurfaceFormatsKHR(m_vkSurface, &formatCount, nullptr);
	// ErrorIfNot( err == VK_SUCCESS, ("VK: getSurfaceFormatsKHR() = %s", string_VkResult(err)) );
	// if (formatCount == 0)
	// {
	// 	Assert(!"No surface formats available");
	// 	return;
	// }
	// formats.EnsureCapacity(formatCount);
	// vkGetPhysicalDeviceSurfaceFormatsKHR( physicalDevice, m_surface, &formatCount, formats.Base() );

	VkSurfaceCapabilitiesKHR capabilities{};
	// // Получение возможностей поверхности, включая текущий `extent` (текущий размер экрана)
	// err = vkGetPhysicalDeviceSurfaceCapabilitiesKHR( physicalDevice, m_surface, &capabilities );
	// // err = physicalDevice.getSurfaceCapabilitiesKHR(m_vkSurface, &capabilities, nullptr );
	// ErrorIfNot( err == VK_SUCCESS, ("VK: getSurfaceCapabilitiesKHR() = %s", string_VkResult(err)) );

	pInfo->m_nWidth = capabilities.currentExtent.width;
	pInfo->m_nHeight = capabilities.currentExtent.height;
	pInfo->m_Format = IMAGE_FORMAT_RGBA8888;
	pInfo->m_nRefreshRateNumerator =
	pInfo->m_nRefreshRateDenominator = 1;

	DevMsg("Mode Info - Width: %d, Height: %d, Format: %d\n", pInfo->m_nWidth, pInfo->m_nHeight, pInfo->m_Format);
}


//-----------------------------------------------------------------------------
// Sets the video mode
//-----------------------------------------------------------------------------
CreateInterfaceFn CShaderDeviceMgrVk::SetMode( void *hWnd, int nAdapter, const ShaderDeviceInfo_t& mode )
{
	LOCK_SHADERAPI();

	Assert( nAdapter < GetDeviceCount() );

	bool bReacquireResourcesNeeded = false;
	if ( g_pShaderDevice )
	{
		bReacquireResourcesNeeded = IsPC();
		g_pShaderDevice->ReleaseResources();
	}

	if ( g_pShaderAPI )
	{
		g_pShaderAPI->OnDeviceShutdown();
		g_pShaderAPI = NULL;
	}

	if ( g_pShaderDevice )
	{
		g_pShaderDevice->ShutdownDevice();
		g_pShaderDevice = NULL;
	}

	g_pShaderShadow = NULL;

	ShaderDeviceInfo_t adjustedMode = mode;
	adjustedMode.m_nDXLevel = GetActualVkVersion( );
	if ( !g_pShaderDeviceVk->InitDevice( hWnd, nAdapter, adjustedMode ) )
		return NULL;

	if ( !g_pShaderAPIVK->OnDeviceInit() )
		return NULL;

	g_pShaderDevice = g_pShaderDeviceVk;
	g_pShaderAPI = g_pShaderAPIVK;
	// g_pShaderShadow = g_pShaderShadowDx8;

	if ( bReacquireResourcesNeeded )
	{
		g_pShaderDevice->ReacquireResources();
	}

	return ShaderInterfaceFactory;
}


//-----------------------------------------------------------------------------
// Validates the mode...
//-----------------------------------------------------------------------------
bool CShaderDeviceMgrVk::ValidateMode( int nAdapter, const ShaderDeviceInfo_t &info ) const
{
	if ( nAdapter >= GetDeviceCount( ) )
		return false;

	ShaderDisplayMode_t displayMode;

	if ( info.m_bWindowed )
	{
		// windowed mode always appears on the primary display, so we should use that adapter's
		// settings
		GetCurrentModeInfo( &displayMode, 0 );

		// make sure the window fits within the current video mode
		if ( ( info.m_DisplayMode.m_nWidth > displayMode.m_nWidth ) ||
			 ( info.m_DisplayMode.m_nHeight > displayMode.m_nHeight ) )
			return false;
	}
	else
	{
		GetCurrentModeInfo( &displayMode, nAdapter );
	}

	// Make sure the image format requested is valid
	ImageFormat backBufferFormat = IMAGE_FORMAT_RGBA8888; // FindNearestSupportedBackBufferFormat( nAdapter,	DX8_DEVTYPE, displayMode.m_Format, info.m_DisplayMode.m_Format, info.m_bWindowed );
	return ( backBufferFormat != IMAGE_FORMAT_UNKNOWN );
}

//-----------------------------------------------------------------------------
// Returns the amount of video memory in bytes for a particular adapter
//-----------------------------------------------------------------------------
int CShaderDeviceMgrVk::GetVidMemBytes( int nAdapter ) const
{
	const VkPhysicalDevice &physicalDevice = m_physicalDevices[ nAdapter ].m_PhysicalDevice;

	VkPhysicalDeviceMemoryProperties memoryProperties;
	vkGetPhysicalDeviceMemoryProperties( physicalDevice, &memoryProperties );

	VkDeviceSize totalDeviceLocalMemory = 0;

	for ( uint32_t i = 0; i < memoryProperties.memoryHeapCount; ++i )
	{
		const auto &[ size, flags ] = memoryProperties.memoryHeaps[ i ];
		if ( flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT )
			totalDeviceLocalMemory += size;
	}

	return totalDeviceLocalMemory;
}

//-----------------------------------------------------------------------------
// Constructor, destructor
//-----------------------------------------------------------------------------
CShaderDeviceVK::CShaderDeviceVK()
{
	// g_pD3DDevice = NULL;
	for ( int i = 0; i < ARRAYSIZE(m_pFrameSyncQueryObject); i++ )
	{
		m_pFrameSyncQueryObject[i] = NULL;
		m_bQueryIssued[i] = false;
	}
	m_pFrameSyncTexture = NULL;
	m_bQueuedDeviceLost = false;
	m_DeviceState = DEVICE_STATE_OK;
	m_bOtherAppInitializing = false;
	m_IsResizing = false;
	m_bPendingVideoModeChange = false;
	// m_DeviceSupportsCreateQuery = -1;
	m_bUsingStencil = false;
	m_bResourcesReleased = false;
	m_iStencilBufferBits = 0;
	// m_NonInteractiveRefresh.m_Mode = MATERIAL_NON_INTERACTIVE_MODE_NONE;
	// m_NonInteractiveRefresh.m_pVertexShader = vk::ShaderModule{};
	// m_NonInteractiveRefresh.m_pPixelShader = vk::ShaderModule{};
	// m_NonInteractiveRefresh.m_pPixelShaderStartup = vk::ShaderModule{};
	// m_NonInteractiveRefresh.m_pPixelShaderStartupPass2 = vk::ShaderModule{};
	// m_NonInteractiveRefresh.m_pVertexDecl = {};
	// m_NonInteractiveRefresh.m_nPacifierFrame = 0;
	m_numReleaseResourcesRefCount = 0;
}

CShaderDeviceVK::~CShaderDeviceVK()
{
}


//-----------------------------------------------------------------------------
// Computes device creation paramters
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// Computes the supersample flags
//-----------------------------------------------------------------------------
VkSampleCountFlagBits CShaderDeviceVK::ComputeMultisampleType( int nSampleCount )
{
	switch ( nSampleCount )
	{
		case 1:	 return VK_SAMPLE_COUNT_1_BIT;
		case 2:	 return VK_SAMPLE_COUNT_2_BIT;
		case 4:	 return VK_SAMPLE_COUNT_4_BIT;
		case 8:	 return VK_SAMPLE_COUNT_8_BIT;
		case 16: return VK_SAMPLE_COUNT_16_BIT;
		case 32: return VK_SAMPLE_COUNT_32_BIT;
		case 64: return VK_SAMPLE_COUNT_64_BIT;
	}
	return VK_SAMPLE_COUNT_1_BIT;
}


//-----------------------------------------------------------------------------
// Set Window HWND
//-----------------------------------------------------------------------------
void CShaderDeviceMgrVk::SetWindow( void *hwnd )
{
	g_hWnd = (HWND)hwnd;
}

//-----------------------------------------------------------------------------
// Sets the present parameters
//-----------------------------------------------------------------------------
void CShaderDeviceVK::SetPresentParameters( void* hWnd, int nAdapter, const ShaderDeviceInfo_t &info )
{
// 	ShaderDisplayMode_t mode;
// 	g_pShaderDeviceMgr->GetCurrentModeInfo( &mode, nAdapter );
//
// 	HRESULT hr;
// 	ZeroMemory( &m_PresentParameters, sizeof(m_PresentParameters) );
//
// 	m_PresentParameters.Windowed = info.m_bWindowed;
// 	m_PresentParameters.SwapEffect = info.m_bUsingMultipleWindows ? D3DSWAPEFFECT_COPY : D3DSWAPEFFECT_DISCARD;
//
// 	// for 360, we want to create it ourselves for hierarchical z support
// 	m_PresentParameters.EnableAutoDepthStencil = IsX360() ? FALSE : TRUE;
//
// 	// What back-buffer format should we use?
// 	ImageFormat backBufferFormat = FindNearestSupportedBackBufferFormat( nAdapter,
// 		DX8_DEVTYPE, m_AdapterFormat, info.m_DisplayMode.m_Format, info.m_bWindowed );
//
// 	// What depth format should we use?
// 	m_bUsingStencil = info.m_bUseStencil;
// 	if ( info.m_nDXLevel >= 80 )
// 	{
// 		// always stencil for dx9/hdr
// 		m_bUsingStencil = true;
// 	}
// #if defined( _X360 )
// 	D3DFORMAT nDepthFormat = ReverseDepthOnX360() ? D3DFMT_D24FS8 : D3DFMT_D24S8;
// #else
// 	D3DFORMAT nDepthFormat = m_bUsingStencil ? D3DFMT_D24S8 : D3DFMT_D24X8;
// #endif
// 	m_PresentParameters.AutoDepthStencilFormat = FindNearestSupportedDepthFormat(
// 		nAdapter, m_AdapterFormat, backBufferFormat, nDepthFormat );
// 	m_PresentParameters.hDeviceWindow = (VD3DHWND)hWnd;
//
// 	// store how many stencil buffer bits we have available with the depth/stencil buffer
// 	switch( m_PresentParameters.AutoDepthStencilFormat )
// 	{
// 	case D3DFMT_D24S8:
// 		m_iStencilBufferBits = 8;
// 		break;
// #if defined( _X360 )
// 	case D3DFMT_D24FS8:
// 		m_iStencilBufferBits = 8;
// 		break;
// #else
// 	case D3DFMT_D24X4S4:
// 		m_iStencilBufferBits = 4;
// 		break;
// 	case D3DFMT_D15S1:
// 		m_iStencilBufferBits = 1;
// 		break;
// #endif
// 	default:
// 		m_iStencilBufferBits = 0;
// 		m_bUsingStencil = false; //couldn't acquire a stencil buffer
// 	};
//
// 	if ( IsX360() || !info.m_bWindowed )
// 	{
// 		bool useDefault = ( info.m_DisplayMode.m_nWidth == 0 ) || ( info.m_DisplayMode.m_nHeight == 0 );
// 		m_PresentParameters.BackBufferCount = 1;
// 		m_PresentParameters.BackBufferWidth = useDefault ? mode.m_nWidth : info.m_DisplayMode.m_nWidth;
// 		m_PresentParameters.BackBufferHeight = useDefault ? mode.m_nHeight : info.m_DisplayMode.m_nHeight;
// 		m_PresentParameters.BackBufferFormat = ImageLoader::ImageFormatToVKFormat( backBufferFormat );
// #if defined( _X360 )
// 		m_PresentParameters.FrontBufferFormat = D3DFMT_LE_X8R8G8B8;
// #endif
// 		if ( !info.m_bWaitForVSync || CommandLine()->FindParm( "-forcenovsync" ) )
// 		{
// 			m_PresentParameters.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
// 		}
// 		else
// 		{
// 			m_PresentParameters.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
// 		}
//
// 		m_PresentParameters.FullScreen_RefreshRateInHz = info.m_DisplayMode.m_nRefreshRateDenominator ?
// 			info.m_DisplayMode.m_nRefreshRateNumerator / info.m_DisplayMode.m_nRefreshRateDenominator : D3DPRESENT_RATE_DEFAULT;
//
// #if defined( _X360 )
// 		XVIDEO_MODE videoMode;
// 		XGetVideoMode( &videoMode );
//
// 		// want 30 for 60Hz, and 25 for 50Hz (PAL)
// 		int nNewFpsMax = ( ( int )( videoMode.RefreshRate + 0.5f ) ) >> 1;
// 		// slam to either 30 or 25 so that we don't end up with any other cases.
// 		if( nNewFpsMax < 26 )
// 		{
// 			nNewFpsMax = 25;
// 		}
// 		else
// 		{
// 			nNewFpsMax = 30;
// 		}
// 		DevMsg( "*******Monitor refresh is %f, setting fps_max to %d*********\n", videoMode.RefreshRate, nNewFpsMax );
// 		ConVarRef fps_max( "fps_max" );
// 		fps_max.SetValue( nNewFpsMax );
//
// 		// setup hardware scaling - should be native 720p upsampling to 1080i
// 		if ( info.m_bScaleToOutputResolution )
// 		{
// 			m_PresentParameters.VideoScalerParameters.ScalerSourceRect.x2 = m_PresentParameters.BackBufferWidth;
// 			m_PresentParameters.VideoScalerParameters.ScalerSourceRect.y2 = m_PresentParameters.BackBufferHeight;
// 			m_PresentParameters.VideoScalerParameters.ScaledOutputWidth = videoMode.dwDisplayWidth;
// 			m_PresentParameters.VideoScalerParameters.ScaledOutputHeight = videoMode.dwDisplayHeight;
// 			DevMsg( "VIDEO SCALING: scaling from %dx%d to %dx%d\n", ( int )m_PresentParameters.BackBufferWidth, ( int )m_PresentParameters.BackBufferHeight,
// 				( int )videoMode.dwDisplayWidth, ( int )videoMode.dwDisplayHeight );
// 		}
// 		else
// 		{
// 			DevMsg( "VIDEO SCALING: No scaling: %dx%d\n", ( int )m_PresentParameters.BackBufferWidth, ( int )m_PresentParameters.BackBufferHeight );
// 		}
// #endif
// 	}
// 	else
// 	{
// 		// NJS: We are seeing a lot of time spent in present in some cases when this isn't set.
// 		m_PresentParameters.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
// 		if ( info.m_bResizing )
// 		{
// 			if ( info.m_bLimitWindowedSize &&
// 				( info.m_nWindowedSizeLimitWidth < mode.m_nWidth || info.m_nWindowedSizeLimitHeight < mode.m_nHeight ) )
// 			{
// 				// When using material system in windowed resizing apps, it's
// 				// sometimes not a good idea to allocate stuff as big as the screen
// 				// video cards can soo run out of resources
// 				m_PresentParameters.BackBufferWidth = info.m_nWindowedSizeLimitWidth;
// 				m_PresentParameters.BackBufferHeight = info.m_nWindowedSizeLimitHeight;
// 			}
// 			else
// 			{
// 				// When in resizing windowed mode,
// 				// we want to allocate enough memory to deal with any resizing...
// 				m_PresentParameters.BackBufferWidth = mode.m_nWidth;
// 				m_PresentParameters.BackBufferHeight = mode.m_nHeight;
// 			}
// 		}
// 		else
// 		{
// 			m_PresentParameters.BackBufferWidth = info.m_DisplayMode.m_nWidth;
// 			m_PresentParameters.BackBufferHeight = info.m_DisplayMode.m_nHeight;
// 		}
// 		m_PresentParameters.BackBufferFormat = ImageLoader::ImageFormatToVKFormat( backBufferFormat );
// 		m_PresentParameters.BackBufferCount = 1;
// 	}
//
// 	if ( info.m_nAASamples > 0 && ( m_PresentParameters.SwapEffect == D3DSWAPEFFECT_DISCARD ) )
// 	{
// 		D3DMULTISAMPLE_TYPE multiSampleType = ComputeMultisampleType( info.m_nAASamples );
// 		DWORD nQualityLevel;
//
// 		// FIXME: Should we add the quality level to the ShaderAdapterMode_t struct?
// 		// 16x on nVidia refers to CSAA or "Coverage Sampled Antialiasing"
// 		const HardwareCaps_t &adapterCaps = g_ShaderDeviceMgrVk.GetHardwareCaps( nAdapter );
// 		if ( ( info.m_nAASamples == 16 ) && ( adapterCaps.m_VendorID == VENDORID_NVIDIA ) )
// 		{
// 			multiSampleType = ComputeMultisampleType(4);
// 			hr = D3D()->CheckDeviceMultiSampleType( nAdapter, DX8_DEVTYPE,
// 				m_PresentParameters.BackBufferFormat, m_PresentParameters.Windowed,
// 				multiSampleType, &nQualityLevel );						// 4x at highest quality level
//
// 			if ( !FAILED( hr ) && ( nQualityLevel == 16 ) )
// 			{
// 				nQualityLevel = nQualityLevel - 1;						// Highest quality level triggers 16x CSAA
// 			}
// 			else
// 			{
// 				nQualityLevel  = 0;										// No CSAA
// 			}
// 		}
// 		else	// Regular MSAA on any old vendor
// 		{
// 			hr = D3D()->CheckDeviceMultiSampleType( nAdapter, DX8_DEVTYPE,
// 				m_PresentParameters.BackBufferFormat, m_PresentParameters.Windowed,
// 				multiSampleType, &nQualityLevel );
//
// 			nQualityLevel = 0;
// 		}
//
// 		if ( !FAILED( hr ) )
// 		{
// 			m_PresentParameters.MultiSampleType = multiSampleType;
// 			m_PresentParameters.MultiSampleQuality = nQualityLevel;
// 		}
// 	}
// 	else
// 	{
// 		m_PresentParameters.MultiSampleType = D3DMULTISAMPLE_NONE;
// 		m_PresentParameters.MultiSampleQuality = 0;
// 	}
}


//-----------------------------------------------------------------------------
// Initializes, shuts down the D3D device
//-----------------------------------------------------------------------------
bool CShaderDeviceVK::InitDevice( void* hwnd, int nAdapter, const ShaderDeviceInfo_t &info )
{
	// windowed
	if ( !CreateVKDevice( hwnd, nAdapter, info ) )
		return false;

	// Hook up our own windows proc to get at messages to tell us when
	// other instances of the material system are trying to set the mode
	InstallWindowHook( m_hWnd );
	return true;
}

void CShaderDeviceVK::ShutdownDevice()
{
	if ( IsPC() && IsActive() )
	{
		vkDestroyDevice( g_VkDevice, NULL );
		g_VkDevice = VK_NULL_HANDLE;
	}
}


//-----------------------------------------------------------------------------
// Are we using graphics?
//-----------------------------------------------------------------------------
bool CShaderDeviceVK::IsUsingGraphics() const
{
	//*****LOCK_SHADERAPI();
	return IsActive();
}


//-----------------------------------------------------------------------------
// Returns the current adapter in use
//-----------------------------------------------------------------------------
int CShaderDeviceVK::GetCurrentAdapter() const
{
	LOCK_SHADERAPI();
	return m_DisplayAdapter;
}


//-----------------------------------------------------------------------------
// Returns the current adapter in use
//-----------------------------------------------------------------------------
char *CShaderDeviceVK::GetDisplayDeviceName()
{
	if( m_sDisplayDeviceName.IsEmpty() )
	{
		// On Win10, this function is getting called with m_nAdapter still initialized to -1.
		// It's failing, and m_sDisplayDeviceName has garbage, and tf2 fails to launch.
		// To repro this, run "hl2.exe -dev -fullscreen -game tf" on Win10.
		VkPhysicalDeviceProperties prop{};
		auto phys = g_ShaderDeviceMgrVk.GetPhysDevice( Max( m_nAdapter, 0 ) ).m_PhysicalDevice;
		vkGetPhysicalDeviceProperties( phys, &prop );
		m_sDisplayDeviceName = prop.deviceName;
	}
	return m_sDisplayDeviceName.GetForModify();
}


//-----------------------------------------------------------------------------
// Use this to spew information about the 3D layer
//-----------------------------------------------------------------------------
void CShaderDeviceVK::SpewDriverInfo() const
{
	LOCK_SHADERAPI();
	auto phys = g_ShaderDeviceMgrVk.GetPhysDevice( m_nAdapter ).m_PhysicalDevice;
	VkPhysicalDeviceProperties prop{};
	vkGetPhysicalDeviceProperties( phys, &prop );

	Warning("Shader API Driver Info:\n\nDriver : %s Version : %d\n",
		"vulkan-1" DLL_EXT_STRING, g_pShaderDeviceMgrVk->GetActualVkVersion( ));
	Warning("Driver Description : %s\n", prop.deviceName );
	Warning("VendorID -%d, DeviceID - %d\n\n", prop.vendorID, prop.deviceID );

	ShaderDisplayMode_t mode;
	g_pShaderDeviceMgr->GetCurrentModeInfo( &mode, m_nAdapter );
	Warning( "Display mode : %d x %d (%s)\n", mode.m_nWidth, mode.m_nHeight, ImageLoader::GetName( mode.m_Format ) );
	Warning( "Shader Model : 5.0+ (SPIR-V)\n" );
	Warning( "SPIR-V Version : 1.0+ (Vulkan %u.%u.%u)\n",
		 VK_VERSION_MAJOR( prop.apiVersion ),
		 VK_VERSION_MINOR( prop.apiVersion ),
		 VK_VERSION_PATCH( prop.apiVersion ) );

	VkPhysicalDeviceFeatures features;
	vkGetPhysicalDeviceFeatures( phys, &features );
	Warning("Shader Capabilities:\n");
	Warning("  Vertex Shaders: Supported (SM 5.0+)\n");
	Warning("  Fragment Shaders: Supported (SM 5.0+)\n");
	Warning("  Geometry Shaders: %s\n", features.geometryShader ? "Supported" : "Not Supported");
	Warning("  Tessellation Shaders: %s\n", features.tessellationShader ? "Supported" : "Not Supported");
	Warning("  Compute Shaders: Supported\n");


	// Warning("Vertex Shader Version : %d.%d Pixel Shader Version : %d.%d\n",
	// 	(caps.VertexShaderVersion >> 8) & 0xFF, caps.VertexShaderVersion & 0xFF,
	// 	(caps.PixelShaderVersion >> 8) & 0xFF, caps.PixelShaderVersion & 0xFF);
	// Warning("\nDevice Caps :\n");
	// Warning("CANBLTSYSTONONLOCAL %s CANRENDERAFTERFLIP %s HWRASTERIZATION %s\n",
	// 	(caps.DevCaps & D3DDEVCAPS_CANBLTSYSTONONLOCAL) ? " Y " : " N ",
	// 	(caps.DevCaps & D3DDEVCAPS_CANRENDERAFTERFLIP) ? " Y " : " N ",
	// 	(caps.DevCaps & D3DDEVCAPS_HWRASTERIZATION) ? " Y " : "*N*" );
	// Warning("HWTRANSFORMANDLIGHT %s NPATCHES %s PUREDEVICE %s\n",
	// 	(caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) ? " Y " : " N ",
	// 	(caps.DevCaps & D3DDEVCAPS_NPATCHES) ? " Y " : " N ",
	// 	(caps.DevCaps & D3DDEVCAPS_PUREDEVICE) ? " Y " : " N " );
	// Warning("SEPARATETEXTUREMEMORIES %s TEXTURENONLOCALVIDMEM %s TEXTURESYSTEMMEMORY %s\n",
	// 	(caps.DevCaps & D3DDEVCAPS_SEPARATETEXTUREMEMORIES) ? "*Y*" : " N ",
	// 	(caps.DevCaps & D3DDEVCAPS_TEXTURENONLOCALVIDMEM) ? " Y " : " N ",
	// 	(caps.DevCaps & D3DDEVCAPS_TEXTURESYSTEMMEMORY) ? " Y " : " N " );
	// Warning("TEXTUREVIDEOMEMORY %s TLVERTEXSYSTEMMEMORY %s TLVERTEXVIDEOMEMORY %s\n",
	// 	(caps.DevCaps & D3DDEVCAPS_TEXTUREVIDEOMEMORY) ? " Y " : "*N*",
	// 	(caps.DevCaps & D3DDEVCAPS_TLVERTEXSYSTEMMEMORY) ? " Y " : "*N*",
	// 	(caps.DevCaps & D3DDEVCAPS_TLVERTEXVIDEOMEMORY) ? " Y " : " N " );

	// Warning("\nPrimitive Caps :\n");
	// Warning("BLENDOP %s CLIPPLANESCALEDPOINTS %s CLIPTLVERTS %s\n",
	// 	(caps.PrimitiveMiscCaps & D3DPMISCCAPS_BLENDOP) ? " Y " : " N ",
	// 	(caps.PrimitiveMiscCaps & D3DPMISCCAPS_CLIPPLANESCALEDPOINTS) ? " Y " : " N ",
	// 	(caps.PrimitiveMiscCaps & D3DPMISCCAPS_CLIPTLVERTS) ? " Y " : " N " );
	// Warning("COLORWRITEENABLE %s MASKZ %s TSSARGTEMP %s\n",
	// 	(caps.PrimitiveMiscCaps & D3DPMISCCAPS_COLORWRITEENABLE) ? " Y " : " N ",
	// 	(caps.PrimitiveMiscCaps & D3DPMISCCAPS_MASKZ) ? " Y " : "*N*",
	// 	(caps.PrimitiveMiscCaps & D3DPMISCCAPS_TSSARGTEMP) ? " Y " : " N " );

	// Warning("\nRaster Caps :\n");
	// Warning("FOGRANGE %s FOGTABLE %s FOGVERTEX %s ZFOG %s WFOG %s\n",
	// 	(caps.RasterCaps & D3DPRASTERCAPS_FOGRANGE) ? " Y " : " N ",
	// 	(caps.RasterCaps & D3DPRASTERCAPS_FOGTABLE) ? " Y " : " N ",
	// 	(caps.RasterCaps & D3DPRASTERCAPS_FOGVERTEX) ? " Y " : " N ",
	// 	(caps.RasterCaps & D3DPRASTERCAPS_ZFOG) ? " Y " : " N ",
	// 	(caps.RasterCaps & D3DPRASTERCAPS_WFOG) ? " Y " : " N " );
	// Warning("MIPMAPLODBIAS %s WBUFFER %s ZBIAS %s ZTEST %s\n",
	// 	(caps.RasterCaps & D3DPRASTERCAPS_MIPMAPLODBIAS) ? " Y " : " N ",
	// 	(caps.RasterCaps & D3DPRASTERCAPS_WBUFFER) ? " Y " : " N ",
	// 	(caps.RasterCaps & D3DPRASTERCAPS_DEPTHBIAS) ? " Y " : " N ",
	// 	(caps.RasterCaps & D3DPRASTERCAPS_ZTEST) ? " Y " : "*N*" );

	Warning("Size of Texture Memory : %d kb\n", g_pHardwareConfig->Caps().m_TextureMemorySize / 1024 );
	// Warning("Max Texture Dimensions : %d x %d\n",
	// 	caps.MaxTextureWidth, caps.MaxTextureHeight );
	// if (caps.MaxTextureAspectRatio != 0)
	// 	Warning("Max Texture Aspect Ratio : *%d*\n", caps.MaxTextureAspectRatio );
	// Warning("Max Textures : %d Max Stages : %d\n",
	// 	caps.MaxSimultaneousTextures, caps.MaxTextureBlendStages );

	// Warning("\nTexture Caps :\n");
	// Warning("ALPHA %s CUBEMAP %s MIPCUBEMAP %s SQUAREONLY %s\n",
	// 	(caps.TextureCaps & D3DPTEXTURECAPS_ALPHA) ? " Y " : " N ",
	// 	(caps.TextureCaps & D3DPTEXTURECAPS_CUBEMAP) ? " Y " : " N ",
	// 	(caps.TextureCaps & D3DPTEXTURECAPS_MIPCUBEMAP) ? " Y " : " N ",
	// 	(caps.TextureCaps & D3DPTEXTURECAPS_SQUAREONLY) ? "*Y*" : " N " );

	Warning( "vendor id: 0x%x\n", g_pHardwareConfig->ActualCaps().m_VendorID );
	Warning( "device id: 0x%x\n", g_pHardwareConfig->ActualCaps().m_DeviceID );

	Warning( "SHADERAPI CAPS:\n" );
	Warning( "m_NumSamplers: %d\n", g_pHardwareConfig->Caps().m_NumSamplers );
	Warning( "m_NumTextureStages: %d\n", g_pHardwareConfig->Caps().m_NumTextureStages );
	Warning( "m_HasSetDeviceGammaRamp: %s\n", g_pHardwareConfig->Caps().m_HasSetDeviceGammaRamp ? "yes" : "no" );
	Warning( "m_SupportsVertexShaders (1.1): %s\n", g_pHardwareConfig->Caps().m_SupportsVertexShaders ? "yes" : "no" );
	Warning( "m_SupportsVertexShaders_2_0: %s\n", g_pHardwareConfig->Caps().m_SupportsVertexShaders_2_0 ? "yes" : "no" );
	Warning( "m_SupportsPixelShaders (1.1): %s\n", g_pHardwareConfig->Caps().m_SupportsPixelShaders ? "yes" : "no" );
	Warning( "m_SupportsPixelShaders_1_4: %s\n", g_pHardwareConfig->Caps().m_SupportsPixelShaders_1_4 ? "yes" : "no" );
	Warning( "m_SupportsPixelShaders_2_0: %s\n", g_pHardwareConfig->Caps().m_SupportsPixelShaders_2_0 ? "yes" : "no" );
	Warning( "m_SupportsPixelShaders_2_b: %s\n", g_pHardwareConfig->Caps().m_SupportsPixelShaders_2_b ? "yes" : "no" );
	Warning( "m_SupportsShaderModel_3_0: %s\n", g_pHardwareConfig->Caps().m_SupportsShaderModel_3_0 ? "yes" : "no" );

	switch( g_pHardwareConfig->Caps().m_SupportsCompressedTextures )
	{
	case COMPRESSED_TEXTURES_ON:
		Warning( "m_SupportsCompressedTextures: COMPRESSED_TEXTURES_ON\n" );
		break;
	case COMPRESSED_TEXTURES_OFF:
		Warning( "m_SupportsCompressedTextures: COMPRESSED_TEXTURES_ON\n" );
		break;
	case COMPRESSED_TEXTURES_NOT_INITIALIZED:
		Warning( "m_SupportsCompressedTextures: COMPRESSED_TEXTURES_NOT_INITIALIZED\n" );
		break;
	default:
		Assert( 0 );
		break;
	}
	Warning( "m_SupportsCompressedVertices: %d\n", g_pHardwareConfig->Caps().m_SupportsCompressedVertices );
	Warning( "m_bSupportsAnisotropicFiltering: %s\n", g_pHardwareConfig->Caps().m_bSupportsAnisotropicFiltering ? "yes" : "no" );
	Warning( "m_nMaxAnisotropy: %d\n", g_pHardwareConfig->Caps().m_nMaxAnisotropy );
	Warning( "m_MaxTextureWidth: %d\n", g_pHardwareConfig->Caps().m_MaxTextureWidth );
	Warning( "m_MaxTextureHeight: %d\n", g_pHardwareConfig->Caps().m_MaxTextureHeight );
	Warning( "m_MaxTextureAspectRatio: %d\n", g_pHardwareConfig->Caps().m_MaxTextureAspectRatio );
	Warning( "m_MaxPrimitiveCount: %d\n", g_pHardwareConfig->Caps().m_MaxPrimitiveCount );
	Warning( "m_ZBiasAndSlopeScaledDepthBiasSupported: %s\n", g_pHardwareConfig->Caps().m_ZBiasAndSlopeScaledDepthBiasSupported ? "yes" : "no" );
	Warning( "m_SupportsMipmapping: %s\n", g_pHardwareConfig->Caps().m_SupportsMipmapping ? "yes" : "no" );
	Warning( "m_SupportsOverbright: %s\n", g_pHardwareConfig->Caps().m_SupportsOverbright ? "yes" : "no" );
	Warning( "m_SupportsCubeMaps: %s\n", g_pHardwareConfig->Caps().m_SupportsCubeMaps ? "yes" : "no" );
	Warning( "m_NumPixelShaderConstants: %d\n", g_pHardwareConfig->Caps().m_NumPixelShaderConstants );
	Warning( "m_NumVertexShaderConstants: %d\n", g_pHardwareConfig->Caps().m_NumVertexShaderConstants );
	Warning( "m_NumBooleanVertexShaderConstants: %d\n", g_pHardwareConfig->Caps().m_NumBooleanVertexShaderConstants );
	Warning( "m_NumIntegerVertexShaderConstants: %d\n", g_pHardwareConfig->Caps().m_NumIntegerVertexShaderConstants );
	Warning( "m_TextureMemorySize: %d\n", g_pHardwareConfig->Caps().m_TextureMemorySize );
	Warning( "m_MaxNumLights: %d\n", g_pHardwareConfig->Caps().m_MaxNumLights );
	Warning( "m_SupportsHardwareLighting: %s\n", g_pHardwareConfig->Caps().m_SupportsHardwareLighting ? "yes" : "no" );
	Warning( "m_MaxBlendMatrices: %d\n", g_pHardwareConfig->Caps().m_MaxBlendMatrices );
	Warning( "m_MaxBlendMatrixIndices: %d\n", g_pHardwareConfig->Caps().m_MaxBlendMatrixIndices );
	Warning( "m_MaxVertexShaderBlendMatrices: %d\n", g_pHardwareConfig->Caps().m_MaxVertexShaderBlendMatrices );
	Warning( "m_SupportsMipmappedCubemaps: %s\n", g_pHardwareConfig->Caps().m_SupportsMipmappedCubemaps ? "yes" : "no" );
	Warning( "m_SupportsNonPow2Textures: %s\n", g_pHardwareConfig->Caps().m_SupportsNonPow2Textures ? "yes" : "no" );
	Warning( "m_nDXSupportLevel: %d\n", g_pHardwareConfig->Caps().m_nVKSupportVersion );
	Warning( "m_PreferDynamicTextures: %s\n", g_pHardwareConfig->Caps().m_PreferDynamicTextures ? "yes" : "no" );
	Warning( "m_HasProjectedBumpEnv: %s\n", g_pHardwareConfig->Caps().m_HasProjectedBumpEnv ? "yes" : "no" );
	Warning( "m_MaxUserClipPlanes: %d\n", g_pHardwareConfig->Caps().m_MaxUserClipPlanes );
	Warning( "m_SupportsSRGB: %s\n", g_pHardwareConfig->Caps().m_SupportsSRGB ? "yes" : "no" );
	switch( g_pHardwareConfig->Caps().m_HDRType )
	{
	case HDR_TYPE_NONE:
		Warning( "m_HDRType: HDR_TYPE_NONE\n" );
		break;
	case HDR_TYPE_INTEGER:
		Warning( "m_HDRType: HDR_TYPE_INTEGER\n" );
		break;
	case HDR_TYPE_FLOAT:
		Warning( "m_HDRType: HDR_TYPE_FLOAT\n" );
		break;
	default:
		Assert( 0 );
		break;
	}
	Warning( "m_bSupportsSpheremapping: %s\n", g_pHardwareConfig->Caps().m_bSupportsSpheremapping ? "yes" : "no" );
	Warning( "m_UseFastClipping: %s\n", g_pHardwareConfig->Caps().m_UseFastClipping ? "yes" : "no" );
	Warning( "m_pShaderDLL: %s\n", g_pHardwareConfig->Caps().m_pShaderDLL );
	Warning( "m_bNeedsATICentroidHack: %s\n", g_pHardwareConfig->Caps().m_bNeedsATICentroidHack ? "yes" : "no" );
	Warning( "m_bDisableShaderOptimizations: %s\n", g_pHardwareConfig->Caps().m_bDisableShaderOptimizations ? "yes" : "no" );
	Warning( "m_bColorOnSecondStream: %s\n", g_pHardwareConfig->Caps().m_bColorOnSecondStream ? "yes" : "no" );
	Warning( "m_MaxSimultaneousRenderTargets: %d\n", g_pHardwareConfig->Caps().m_MaxSimultaneousRenderTargets );
}


//-----------------------------------------------------------------------------
// Back buffer information
//-----------------------------------------------------------------------------
ImageFormat CShaderDeviceVK::GetBackBufferFormat() const
{
	return IMAGE_FORMAT_RGBA8888;
}

void CShaderDeviceVK::GetBackBufferDimensions( int& width, int& height ) const
{
	width = m_PresentParameters.imageExtent.height;
	height = m_PresentParameters.imageExtent.width;
}


//-----------------------------------------------------------------------------
// Detects support for CreateQuery
//-----------------------------------------------------------------------------
bool CShaderDeviceVK::DetectQuerySupport( VkPhysicalDevice vkDevice )
{
	// Detect queue families and select ones suitable for our needs
	CUtlVector< VkQueueFamilyProperties > props;
	uint32 nCount = 0;
	vkGetPhysicalDeviceQueueFamilyProperties( vkDevice, &nCount, NULL );
	if ( nCount == 0 )
		return false;
	props.EnsureCapacity( nCount );
	vkGetPhysicalDeviceQueueFamilyProperties( vkDevice, &nCount, props.Base() );

	// Store selected queue family indices
	QueueFamilyIndices_t indices {-1,-1,-1};

	// Find queue families that support our required operations
	for ( uint32_t i = 0; i < props.Count( ); i++ )
	{
		const auto &queueFamily = props[ i ];

		// Graphics queue must support graphics operations
		if ( queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT )
			indices.graphicsFamily = i;

		// Compute queue should ideally be separate from graphics
		if ( queueFamily.queueFlags & VK_QUEUE_COMPUTE_BIT )
		{
			if ( indices.computeFamily < 0 || !( queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT ) )
				indices.computeFamily = i;
		}

		// Transfer queue should ideally be separate from graphics and compute
		if ( queueFamily.queueFlags & VK_QUEUE_TRANSFER_BIT )
		{
			if ( indices.transferFamily < 0 || !( queueFamily.queueFlags & ( VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT ) ) )
				indices.transferFamily = i;
		}

		if ( indices.isComplete( ) )
			break;
	}

	// Fall back to graphics queue for compute/transfer if needed
	if ( indices.computeFamily < 0 )
		indices.computeFamily = indices.graphicsFamily;
	if ( indices.transferFamily < 0 )
		indices.transferFamily = indices.graphicsFamily;

	m_QueueFamilyIndices = indices;

	return indices.graphicsFamily != -1;
}

const char *GetVKErrorText( VkResult result )
{
	const char *pszMoreInfo = nullptr;

	switch ( result )
	{
		case VK_ERROR_INVALID_SHADER_NV: pszMoreInfo = "VK_ERROR_INVALID_SHADER_NV: The shader format or content is not valid."; break;
		case VK_ERROR_FORMAT_NOT_SUPPORTED: pszMoreInfo = "VK_ERROR_FORMAT_NOT_SUPPORTED: The requested format is not supported on this device."; break;
		case VK_ERROR_FEATURE_NOT_PRESENT: pszMoreInfo = "VK_ERROR_FEATURE_NOT_PRESENT: The requested feature is not supported on this device."; break;
		case VK_ERROR_TOO_MANY_OBJECTS: pszMoreInfo = "VK_ERROR_TOO_MANY_OBJECTS: Too many objects of the type have been created."; break;
		case VK_ERROR_DEVICE_LOST: pszMoreInfo = "VK_ERROR_DEVICE_LOST: The logical or physical device has been lost. Reset required."; break;
		case VK_ERROR_INITIALIZATION_FAILED: pszMoreInfo = "VK_ERROR_INITIALIZATION_FAILED: Device initialization failed."; break;
		case VK_ERROR_OUT_OF_POOL_MEMORY: pszMoreInfo = "VK_ERROR_OUT_OF_POOL_MEMORY: A pool memory allocation has failed."; break;
		case VK_ERROR_OUT_OF_HOST_MEMORY: pszMoreInfo = "VK_ERROR_OUT_OF_HOST_MEMORY: A host memory allocation has failed."; break;
		case VK_ERROR_OUT_OF_DEVICE_MEMORY: pszMoreInfo = "VK_ERROR_OUT_OF_DEVICE_MEMORY: A device memory allocation has failed."; break;
		case VK_ERROR_INVALID_EXTERNAL_HANDLE: pszMoreInfo = "VK_ERROR_INVALID_EXTERNAL_HANDLE: An external handle is not a valid handle."; break;
		case VK_ERROR_SURFACE_LOST_KHR: pszMoreInfo = "VK_ERROR_SURFACE_LOST_KHR: A surface is no longer available."; break;
		case VK_ERROR_NATIVE_WINDOW_IN_USE_KHR: pszMoreInfo = "VK_ERROR_NATIVE_WINDOW_IN_USE_KHR: The requested window is already in use."; break;
		case VK_ERROR_FRAGMENTATION: pszMoreInfo = "VK_ERROR_FRAGMENTATION: A memory allocation failed due to fragmentation."; break;
		case VK_ERROR_INVALID_OPAQUE_CAPTURE_ADDRESS: pszMoreInfo = "VK_ERROR_INVALID_OPAQUE_CAPTURE_ADDRESS: An invalid opaque capture address was provided."; break;
		case VK_SUCCESS: pszMoreInfo = "VK_SUCCESS: Operation completed successfully."; break;
		case VK_NOT_READY: pszMoreInfo = "VK_NOT_READY: A fence or query has not yet completed."; break;
		case VK_TIMEOUT: pszMoreInfo = "VK_TIMEOUT: A wait operation has not completed in the specified time."; break;
		case VK_EVENT_SET: pszMoreInfo = "VK_EVENT_SET: An event is signaled."; break;
		case VK_EVENT_RESET: pszMoreInfo = "VK_EVENT_RESET: An event is unsignaled."; break;
		case VK_INCOMPLETE: pszMoreInfo = "VK_INCOMPLETE: A return array was too small for the result."; break;
		case VK_ERROR_MEMORY_MAP_FAILED: pszMoreInfo = "VK_ERROR_MEMORY_MAP_FAILED: A memory mapping operation has failed."; break;
		case VK_ERROR_LAYER_NOT_PRESENT: pszMoreInfo = "VK_ERROR_LAYER_NOT_PRESENT: A requested layer is not present or could not be loaded."; break;
		case VK_ERROR_EXTENSION_NOT_PRESENT: pszMoreInfo = "VK_ERROR_EXTENSION_NOT_PRESENT: A requested extension is not supported."; break;
		case VK_ERROR_INCOMPATIBLE_DRIVER: pszMoreInfo = "VK_ERROR_INCOMPATIBLE_DRIVER: The requested version of Vulkan is not supported by the driver."; break;
		case VK_ERROR_FRAGMENTED_POOL: pszMoreInfo = "VK_ERROR_FRAGMENTED_POOL: A pool allocation has failed due to fragmentation."; break;
		case VK_ERROR_UNKNOWN: pszMoreInfo = "VK_ERROR_UNKNOWN: An unknown error has occurred."; break;
		case VK_PIPELINE_COMPILE_REQUIRED: pszMoreInfo = "VK_PIPELINE_COMPILE_REQUIRED: A pipeline must be compiled before use."; break;
		case VK_ERROR_NOT_PERMITTED_KHR: pszMoreInfo = "VK_ERROR_NOT_PERMITTED_KHR: The requested operation is not permitted."; break;
		case VK_SUBOPTIMAL_KHR: pszMoreInfo = "VK_SUBOPTIMAL_KHR: A swapchain no longer matches the surface properties exactly."; break;
		case VK_ERROR_OUT_OF_DATE_KHR: pszMoreInfo = "VK_ERROR_OUT_OF_DATE_KHR: A surface has changed in a way that makes the swapchain incompatible."; break;
		case VK_ERROR_INCOMPATIBLE_DISPLAY_KHR: pszMoreInfo = "VK_ERROR_INCOMPATIBLE_DISPLAY_KHR: The display used by a swapchain does not use the same presentable image layout."; break;
		case VK_ERROR_VALIDATION_FAILED_EXT: pszMoreInfo = "VK_ERROR_VALIDATION_FAILED_EXT: A validation layer found an error."; break;
		case VK_ERROR_IMAGE_USAGE_NOT_SUPPORTED_KHR: pszMoreInfo = "VK_ERROR_IMAGE_USAGE_NOT_SUPPORTED_KHR: The requested image usage is not supported."; break;
		case VK_ERROR_VIDEO_PICTURE_LAYOUT_NOT_SUPPORTED_KHR: pszMoreInfo = "VK_ERROR_VIDEO_PICTURE_LAYOUT_NOT_SUPPORTED_KHR: The requested video picture layout is not supported."; break;
		case VK_ERROR_VIDEO_PROFILE_OPERATION_NOT_SUPPORTED_KHR: pszMoreInfo = "VK_ERROR_VIDEO_PROFILE_OPERATION_NOT_SUPPORTED_KHR: The requested video profile operation is not supported."; break;
		case VK_ERROR_VIDEO_PROFILE_FORMAT_NOT_SUPPORTED_KHR: pszMoreInfo = "VK_ERROR_VIDEO_PROFILE_FORMAT_NOT_SUPPORTED_KHR: The requested video profile format is not supported."; break;
		case VK_ERROR_VIDEO_PROFILE_CODEC_NOT_SUPPORTED_KHR: pszMoreInfo = "VK_ERROR_VIDEO_PROFILE_CODEC_NOT_SUPPORTED_KHR: The requested video profile codec is not supported."; break;
		case VK_ERROR_VIDEO_STD_VERSION_NOT_SUPPORTED_KHR: pszMoreInfo = "VK_ERROR_VIDEO_STD_VERSION_NOT_SUPPORTED_KHR: The requested video standard version is not supported."; break;
		case VK_ERROR_INVALID_DRM_FORMAT_MODIFIER_PLANE_LAYOUT_EXT: pszMoreInfo = "VK_ERROR_INVALID_DRM_FORMAT_MODIFIER_PLANE_LAYOUT_EXT: The DRM format modifier plane layout is invalid."; break;
		case VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT: pszMoreInfo = "VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT: The fullscreen exclusive mode has been lost."; break;
		case VK_THREAD_IDLE_KHR: pszMoreInfo = "VK_THREAD_IDLE_KHR: A deferred operation is not complete but there is currently no work for this thread to do."; break;
		case VK_THREAD_DONE_KHR: pszMoreInfo = "VK_THREAD_DONE_KHR: A deferred operation is complete."; break;
		case VK_OPERATION_DEFERRED_KHR: pszMoreInfo = "VK_OPERATION_DEFERRED_KHR: A deferred operation was requested and will complete in the future."; break;
		case VK_OPERATION_NOT_DEFERRED_KHR: pszMoreInfo = "VK_OPERATION_NOT_DEFERRED_KHR: A deferred operation was requested and has completed immediately."; break;
		case VK_ERROR_INVALID_VIDEO_STD_PARAMETERS_KHR: pszMoreInfo = "VK_ERROR_INVALID_VIDEO_STD_PARAMETERS_KHR: The video standard parameters are invalid."; break;
		case VK_ERROR_COMPRESSION_EXHAUSTED_EXT: pszMoreInfo = "VK_ERROR_COMPRESSION_EXHAUSTED_EXT: The compression pool is exhausted."; break;
		case VK_INCOMPATIBLE_SHADER_BINARY_EXT: pszMoreInfo = "VK_INCOMPATIBLE_SHADER_BINARY_EXT: The shader binary is incompatible with this device."; break;
		case VK_PIPELINE_BINARY_MISSING_KHR: pszMoreInfo = "VK_PIPELINE_BINARY_MISSING_KHR: The pipeline binary is missing."; break;
		case VK_ERROR_NOT_ENOUGH_SPACE_KHR: pszMoreInfo = "VK_ERROR_NOT_ENOUGH_SPACE_KHR: Not enough space is available."; break;
	}

	return pszMoreInfo;
}

//-----------------------------------------------------------------------------
// Actually creates the D3D Device once the present parameters are set up
//-----------------------------------------------------------------------------
VkDevice CShaderDeviceVK::InvokeCreateDevice( void* hWnd, int nAdapter, DWORD deviceCreationFlags )
{
	VkDevice device{};

	device = static_cast< decltype( device ) >( hWnd );

	return device;
}


//-----------------------------------------------------------------------------
// Creates the D3D Device
//-----------------------------------------------------------------------------
bool CShaderDeviceVK::CreateVKDevice( void* pHWnd, int nAdapter, const ShaderDeviceInfo_t &info )
{
	Assert( info.m_nVersion == SHADER_DEVICE_INFO_VERSION );

	MEM_ALLOC_CREDIT_( __FILE__ "VK Device" );

	// Get some caps....
	// D3DCAPS caps;
	// HRESULT hr = D3D()->GetDeviceCaps( nAdapter, DX8_DEVTYPE, &caps );
	// if ( FAILED( hr ) )
	// 	return false;

	// Determine the adapter format
	ShaderDisplayMode_t mode;
	g_pShaderDeviceMgrVk->GetCurrentModeInfo( &mode, nAdapter );
	m_AdapterFormat = mode.m_Format;

	// FIXME: Need to do this prior to SetPresentParameters. Fix.
	// Make it part of HardwareCaps_t
	// InitializeColorInformation( nAdapter, DX8_DEVTYPE, m_AdapterFormat );

	const HardwareCaps_t &adapterCaps = g_ShaderDeviceMgrVk.GetHardwareCaps( nAdapter );
	// DWORD deviceCreationFlags = ComputeDeviceCreationFlags( caps, adapterCaps.m_bSoftwareVertexProcessing );
	SetPresentParameters( pHWnd, nAdapter, info );

	// Tell all other instances of the material system to let go of memory
	SendIPCMessage( RELEASE_MESSAGE );

	// Creates the device
	auto device = InvokeCreateDevice( pHWnd, nAdapter, /*deviceCreationFlags*/0 );

	if ( !device )
		return false;

	// Check to see if query is supported

	g_VkDevice = device;

	// CheckDeviceLost();

	// Tell all other instances of the material system it's ok to grab memory
	// SendIPCMessage( REACQUIRE_MESSAGE );

	m_hWnd = pHWnd;
	m_nAdapter = m_DisplayAdapter = nAdapter;
	m_DeviceState = DEVICE_STATE_OK;
	m_bIsMinimized = false;
	m_bQueuedDeviceLost = false;

	m_IsResizing = info.m_bWindowed && info.m_bResizing;

	// This is our current view.
	GetWindowSize( m_nWindowWidth, m_nWindowHeight );

	g_pHardwareConfig->SetupHardwareCaps( info, g_ShaderDeviceMgrVk.GetHardwareCaps( nAdapter ) );

	// FIXME: Bake this into hardware config
	// What texture formats do we support?
	// if ( D3DSupportsCompressedTextures() )
	// {
	// 	g_pHardwareConfig->ActualCapsForEdit().m_SupportsCompressedTextures = COMPRESSED_TEXTURES_ON;
	// 	g_pHardwareConfig->CapsForEdit().m_SupportsCompressedTextures = COMPRESSED_TEXTURES_ON;
	// }
	// else
	// {
	// 	g_pHardwareConfig->ActualCapsForEdit().m_SupportsCompressedTextures = COMPRESSED_TEXTURES_OFF;
	// 	g_pHardwareConfig->CapsForEdit().m_SupportsCompressedTextures = COMPRESSED_TEXTURES_OFF;
	// }

	return /*( !FAILED( hr ) )*/0;
}


//-----------------------------------------------------------------------------
// Frame sync
//-----------------------------------------------------------------------------
void CShaderDeviceVK::AllocFrameSyncTextureObject()
{
	if ( IsX360() )
		return;

	FreeFrameSyncTextureObject();

	// Create a tiny managed texture.
	// HRESULT hr = Dx9Device()->CreateTexture(
	// 	1, 1,	// width, height
	// 	0,		// levels
	// 	// D3DUSAGE_DYNAMIC,	// usage
	// 	// D3DFMT_A8R8G8B8,	// format
	// 	// D3DPOOL_DEFAULT,
	// 	&m_pFrameSyncTexture,
	// 	NULL );
	// if ( FAILED( hr ) )
	// {
	// 	m_pFrameSyncTexture = NULL;
	// }
}

void CShaderDeviceVK::FreeFrameSyncTextureObject()
{
	if ( IsX360() )
		return;

	if ( m_pFrameSyncTexture )
	{
		// m_pFrameSyncTexture->Release();
		m_pFrameSyncTexture = NULL;
	}
}

void CShaderDeviceVK::AllocFrameSyncObjects( void )
{
	if ( IsX360() )
		return;

	if ( mat_debugalttab.GetBool() )
	{
		Warning( "mat_debugalttab: CShaderAPIDX8::AllocFrameSyncObjects\n" );
	}

	// Allocate the texture for frame syncing in case we force that to be on.
	AllocFrameSyncTextureObject();

	// if ( m_DeviceSupportsCreateQuery == 0 )
	// {
	// 	for ( int i = 0; i < ARRAYSIZE(m_pFrameSyncQueryObject); i++ )
	// 	{
	// 		m_pFrameSyncQueryObject[i] = NULL;
	// 		m_bQueryIssued[i] = false;
	// 	}
	// 	return;
	// }

	// FIXME FIXME FIXME!!!!!  Need to record this.
	for ( int i = 0; i < ARRAYSIZE(m_pFrameSyncQueryObject); i++ )
	{
		// HRESULT hr = Dx9Device()->CreateQuery( D3DQUERYTYPE_EVENT, &m_pFrameSyncQueryObject[i] );
		// if( hr == D3DERR_NOTAVAILABLE )
		// {
		// 	Warning( "D3DQUERYTYPE_EVENT not available on this driver\n" );
		// 	Assert( m_pFrameSyncQueryObject[i] == NULL );
		// }
		// else
		// {
		// 	Assert( hr == D3D_OK );
		// 	Assert( m_pFrameSyncQueryObject[i] );
		// 	// m_pFrameSyncQueryObject[i]->Issue( D3DISSUE_END );
		// 	m_bQueryIssued[i] = true;
		// }
	}
}

void CShaderDeviceVK::FreeFrameSyncObjects( void )
{
	if ( IsX360() )
		return;

	if ( mat_debugalttab.GetBool() )
	{
		Warning( "mat_debugalttab: CShaderAPIDX8::FreeFrameSyncObjects\n" );
	}

	FreeFrameSyncTextureObject();

	// FIXME FIXME FIXME!!!!!  Need to record this.
	for ( int i = 0; i < ARRAYSIZE(m_pFrameSyncQueryObject); i++ )
	{
		if ( m_pFrameSyncQueryObject[i] )
		{
			if ( m_bQueryIssued[i] )
			{
				tmZone( TELEMETRY_LEVEL1, TMZF_NONE, "D3DQueryGetData %t", tmSendCallStack( TELEMETRY_LEVEL0, 0 ) );

				double flStartTime = Plat_FloatTime();
				BOOL dummyData = 0;
				HRESULT hr = S_OK;

				// Make every attempt (within 2 seconds) to get the result from the query.  Doing so may prevent
				// crashes in the driver if we try to release outstanding queries.
				do
				{
					// hr = m_pFrameSyncQueryObject[i]->GetData( &dummyData, sizeof( dummyData ), D3DGETDATA_FLUSH );
					double flCurrTime = Plat_FloatTime();

					// don't wait more than 2 seconds for these
					if ( flCurrTime - flStartTime > 2.00 )
						break;
				} while ( hr == S_FALSE );
			}
// #ifdef DBGFLAG_ASSERT
// 			int nRetVal =
// #endif
			// m_pFrameSyncQueryObject[i]->Release();
			// Assert( nRetVal == 0 );
			m_pFrameSyncQueryObject[i] = NULL;
			m_bQueryIssued[i] = false;
		}
	}
}


//-----------------------------------------------------------------------------
// Occurs when another application is initializing
//-----------------------------------------------------------------------------
void CShaderDeviceVK::OtherAppInitializing( bool initializing )
{
	if ( !ThreadOwnsDevice() || !ThreadInMainThread() )
	{
		if ( initializing )
		{
			ShaderUtil()->OnThreadEvent( SHADER_THREAD_OTHER_APP_START );
		}
		else
		{
			ShaderUtil()->OnThreadEvent( SHADER_THREAD_OTHER_APP_END );
		}
		return;
	}
	Assert( m_bOtherAppInitializing != initializing );

	if ( !IsDeactivated() )
	{
		// Dx9Device()->EndScene();
	}

	// NOTE: OtherApp is set in this way because we need to know we're
	// active as we release and restore everything
	// CheckDeviceLost( initializing );

	if ( !IsDeactivated() )
	{
		// Dx9Device()->BeginScene();
	}
}


void CShaderDeviceVK::HandleThreadEvent( uint32 threadEvent )
{
	Assert(ThreadOwnsDevice());
	switch ( threadEvent )
	{
	case SHADER_THREAD_OTHER_APP_START:
		OtherAppInitializing(true);
		break;
	case SHADER_THREAD_RELEASE_RESOURCES:
		ReleaseResources();
		break;
	case SHADER_THREAD_EVICT_RESOURCES:
		EvictManagedResourcesInternal();
		break;
	case SHADER_THREAD_RESET_RENDER_STATE:
		ResetRenderState();
		break;
	case SHADER_THREAD_ACQUIRE_RESOURCES:
		ReacquireResources();
		break;
	case SHADER_THREAD_OTHER_APP_END:
		OtherAppInitializing(false);
		break;

	}
}

//-----------------------------------------------------------------------------
// We lost the device, but we have a chance to recover
//-----------------------------------------------------------------------------
// bool CShaderDeviceVK::TryDeviceReset()
// {
// 	if ( IsX360() )
// 		return true;
//
// 	// Don't try to reset the device until we're sure our resources have been released
// 	if ( !m_bResourcesReleased )
// 	{
// 		return false;
// 	}
//
// 	// FIXME: Make this rebuild the Dx9Device from scratch!
// 	// Helps with compatibility
// 	HRESULT hr = /*Dx9Device()->Reset( &m_PresentParameters )*/0;
// 	bool bResetSuccess = !FAILED(hr);
//
// #if defined(IS_WINDOWS_PC) && defined(SHADERAPIDX9)
// 	if ( bResetSuccess && g_ShaderDeviceUsingD3D9Ex )
// 	{
// 		bResetSuccess = SUCCEEDED( Dx9Device()->TestCooperativeLevel() );
// 		if ( bResetSuccess )
// 		{
// 			Warning("video driver has crashed and been reset, re-uploading resources now");
// 		}
// 	}
// #endif
//
// 	if ( bResetSuccess )
// 		m_bResourcesReleased = false;
// 	return bResetSuccess;
// }


//-----------------------------------------------------------------------------
// Release, reacquire resources
//-----------------------------------------------------------------------------
void CShaderDeviceVK::ReleaseResources()
{
	if ( !ThreadOwnsDevice() || !ThreadInMainThread() )
	{
		// Set our resources as not being released yet.
		// We reset this in two places since release resources can be called without a call to TryDeviceReset.
		m_bResourcesReleased = false;
		ShaderUtil()->OnThreadEvent( SHADER_THREAD_RELEASE_RESOURCES );
		return;
	}

	// Only the initial "ReleaseResources" actually has effect
	if ( m_numReleaseResourcesRefCount ++ != 0 )
	{
		Warning( "ReleaseResources has no effect, now at level %d.\n", m_numReleaseResourcesRefCount );
		DevWarning( "ReleaseResources called twice is a bug: use IsDeactivated to check for a valid device.\n" );
		Assert( 0 );
		return;
	}

	LOCK_SHADERAPI();
	CPixEvent( PIX_VALVE_ORANGE, "ReleaseResources" );

	FreeFrameSyncObjects();
	FreeNonInteractiveRefreshObjects();
	ShaderUtil()->ReleaseShaderObjects();
	// MeshMgr()->ReleaseBuffers();
	g_pShaderAPI->ReleaseShaderObjects();

#ifdef _DEBUG
	// if ( MeshMgr()->BufferCount() != 0 )
	// {
	// 	for( int i = 0; i < MeshMgr()->BufferCount(); i++ )
	// 	{
	// 	}
	// }
#endif

	// All meshes cleaned up?
	// Assert( MeshMgr()->BufferCount() == 0 );

	// Signal that our resources have been released so that we can try to reset the device
	m_bResourcesReleased = true;
}


void CShaderDeviceVK::ReacquireResources()
{
	ReacquireResourcesInternal();
}

void CShaderDeviceVK::ReacquireResourcesInternal( bool bResetState, bool bForceReacquire, char const *pszForceReason )
{
	if ( !ThreadOwnsDevice() || !ThreadInMainThread() )
	{
		if ( bResetState )
		{
			ShaderUtil()->OnThreadEvent( SHADER_THREAD_RESET_RENDER_STATE );
		}
		ShaderUtil()->OnThreadEvent( SHADER_THREAD_ACQUIRE_RESOURCES );
		return;
	}
	if ( bForceReacquire )
	{
		// If we are forcing reacquire then warn if release calls are remaining unpaired
		if ( m_numReleaseResourcesRefCount > 1 )
		{
			Warning( "Forcefully resetting device (%s), resources release level was %d.\n", pszForceReason ? pszForceReason : "unspecified", m_numReleaseResourcesRefCount );
			Assert( 0 );
		}
		m_numReleaseResourcesRefCount = 0;
	}
	else
	{
		// Only the final "ReacquireResources" actually has effect
		if ( -- m_numReleaseResourcesRefCount != 0 )
		{
			Warning( "ReacquireResources has no effect, now at level %d.\n", m_numReleaseResourcesRefCount );
			DevWarning( "ReacquireResources being discarded is a bug: use IsDeactivated to check for a valid device.\n" );
			Assert( 0 );

			if ( m_numReleaseResourcesRefCount < 0 )
			{
				m_numReleaseResourcesRefCount = 0;
			}

			return;
		}
	}

	if ( bResetState )
	{
		ResetRenderState();
	}

	LOCK_SHADERAPI();
	CPixEvent event( PIX_VALVE_ORANGE, "ReacquireResources" );

	g_pShaderAPI->RestoreShaderObjects();
	AllocFrameSyncObjects();
	AllocNonInteractiveRefreshObjects();
	// MeshMgr()->RestoreBuffers();
	ShaderUtil()->RestoreShaderObjects( CShaderDeviceMgrBase::ShaderInterfaceFactory );
}


//-----------------------------------------------------------------------------
// Changes the window size
//-----------------------------------------------------------------------------
bool CShaderDeviceVK::ResizeWindow( const ShaderDeviceInfo_t &info )
{
	m_bPendingVideoModeChange = false;

	// We don't need to do crap if the window was set up to set up
	// to be resizing...
	if ( info.m_bResizing )
		return false;

	g_pShaderDeviceMgr->InvokeModeChangeCallbacks();

	ReleaseResources();

	SetPresentParameters( m_hWnd, m_DisplayAdapter, info );
	HRESULT hr = /*Dx9Device()->Reset( &m_PresentParameters )*/0;
	if ( FAILED( hr ) )
	{
		Warning( "ResizeWindow: Reset failed, hr = 0x%08lX.\n", hr );
		return false;
	}
	else
	{
		ReacquireResourcesInternal( true, true, "ResizeWindow" );
	}

	return true;
}


//-----------------------------------------------------------------------------
// Queue up the fact that the device was lost
//-----------------------------------------------------------------------------
// void CShaderDeviceVK::MarkDeviceLost( )
// {
// 	if ( IsX360() )
// 		return;
//
// 	m_bQueuedDeviceLost = true;
// }


//-----------------------------------------------------------------------------
// Checks if the device was lost
//-----------------------------------------------------------------------------
#if defined( _DEBUG ) && !defined( _X360 )
ConVar mat_forcelostdevice( "mat_forcelostdevice", "0" );
#endif

// void CShaderDeviceVK::CheckDeviceLost( bool bOtherAppInitializing )
// {
// #if !defined( _X360 )
// 	// FIXME: We could also queue up if WM_SIZE changes and look at that
// 	// but that seems to only make sense if we have resizable windows where
// 	// we do *not* allocate buffers as large as the entire current video mode
// 	// which we're not doing
// #ifdef _WIN32
// 	m_bIsMinimized = ( static_cast<BOOL>(IsIconic( ( HWND )m_hWnd )) == (BOOL)TRUE );
// #else
// 	m_bIsMinimized = ( IsIconic( (VD3DHWND)m_hWnd ) == TRUE );
// #endif
// 	m_bOtherAppInitializing = bOtherAppInitializing;
//
// #ifdef _DEBUG
// 	if ( mat_forcelostdevice.GetBool() )
// 	{
// 		mat_forcelostdevice.SetValue( 0 );
// 		MarkDeviceLost();
// 	}
// #endif
//
// 	HRESULT hr = /*D3D_OK*/0;
//
// 	{
// 		// RECORD_COMMAND( DX8_TEST_COOPERATIVE_LEVEL, 0 );
// 		// hr = Dx9Device()->TestCooperativeLevel();
// 	}
//
// 	// If some other call returned device lost previously in the frame, spoof the return value from TCL
// 	if ( m_bQueuedDeviceLost )
// 	{
// 		hr = (hr != /*D3D_OK*/0) ? hr : /*D3DERR_DEVICENOTRESET*/0;
// 		m_bQueuedDeviceLost = false;
// 	}
//
// 	if ( m_DeviceState == DEVICE_STATE_OK )
// 	{
// 		// We can transition out of ok if bOtherAppInitializing is set
// 		// or if we become minimized, or if TCL returns anything other than D3D_OK.
// 		if ( ( hr != /*D3D_OK*/0 ) || m_bIsMinimized )
// 		{
// 			// purge unreferenced materials
// 			g_pShaderUtil->UncacheUnusedMaterials( true );
//
// 			// We were ok, now we're not. Release resources
// 			ReleaseResources();
// 			m_DeviceState = DEVICE_STATE_LOST_DEVICE;
// 		}
// 		else if ( bOtherAppInitializing )
// 		{
// 			// purge unreferenced materials
// 			g_pShaderUtil->UncacheUnusedMaterials( true );
//
// 			// We were ok, now we're not. Release resources
// 			ReleaseResources();
// 			m_DeviceState = DEVICE_STATE_OTHER_APP_INIT;
// 		}
// 	}
//
// 	// Immediately checking devicelost after ok helps in the case where we got D3DERR_DEVICENOTRESET
// 	// in which case we want to immdiately try to switch out of DEVICE_STATE_LOST and into DEVICE_STATE_NEEDS_RESET
// 	if ( m_DeviceState == DEVICE_STATE_LOST_DEVICE )
// 	{
// 		// We can only try to reset if we're not minimized and not lost
// 		if ( !m_bIsMinimized && (hr != /*D3DERR_DEVICELOST*/0) )
// 		{
// 			m_DeviceState = DEVICE_STATE_NEEDS_RESET;
// 		}
// 	}
//
// 	// Immediately checking needs reset also helps for the case where we got D3DERR_DEVICENOTRESET
// 	if ( m_DeviceState == DEVICE_STATE_NEEDS_RESET )
// 	{
// 		if ( ( hr == /*D3DERR_DEVICELOST*/0 ) || m_bIsMinimized )
// 		{
// 			m_DeviceState = DEVICE_STATE_LOST_DEVICE;
// 		}
// 		else
// 		{
// 			bool bResetSucceeded = TryDeviceReset();
// 			if ( bResetSucceeded )
// 			{
// 				if ( !bOtherAppInitializing	)
// 				{
// 					m_DeviceState = DEVICE_STATE_OK;
//
// 					// We were bad, now we're ok. Restore resources and reset render state.
// 					ReacquireResourcesInternal( true, true, "NeedsReset" );
// 				}
// 				else
// 				{
// 					m_DeviceState = DEVICE_STATE_OTHER_APP_INIT;
// 				}
// 			}
// 		}
// 	}
//
// 	if ( m_DeviceState == DEVICE_STATE_OTHER_APP_INIT )
// 	{
// 		if ( ( hr != /*D3D_OK*/0 ) || m_bIsMinimized )
// 		{
// 			m_DeviceState = DEVICE_STATE_LOST_DEVICE;
// 		}
// 		else if ( !bOtherAppInitializing )
// 		{
// 			m_DeviceState = DEVICE_STATE_OK;
//
// 			// We were bad, now we're ok. Restore resources and reset render state.
// 			ReacquireResourcesInternal( true, true, "OtherAppInit" );
// 		}
// 	}
//
// 	// Do mode change if we have a video mode change.
// 	if ( m_bPendingVideoModeChange && !IsDeactivated() )
// 	{
// #ifdef _DEBUG
// 		Warning( "mode change!\n" );
// #endif
// 		// now purge unreferenced materials
// 		g_pShaderUtil->UncacheUnusedMaterials( true );
//
// 		ResizeWindow( m_PendingVideoModeChangeConfig );
// 	}
// #endif
// }


//-----------------------------------------------------------------------------
// Special method to refresh the screen on the XBox360
//-----------------------------------------------------------------------------
bool CShaderDeviceVK::AllocNonInteractiveRefreshObjects()
{

	return true;
}

void CShaderDeviceVK::FreeNonInteractiveRefreshObjects()
{
	// if ( m_NonInteractiveRefresh.m_pVertexShader )
	// {
	// 	// m_NonInteractiveRefresh.m_pVertexShader->Release();
	// 	// m_NonInteractiveRefresh.m_pVertexShader = NULL;
	// }
	//
	// if ( m_NonInteractiveRefresh.m_pPixelShader )
	// {
	// 	// m_NonInteractiveRefresh.m_pPixelShader->Release();
	// 	// m_NonInteractiveRefresh.m_pPixelShader = NULL;
	// }
	//
	// if ( m_NonInteractiveRefresh.m_pPixelShaderStartup )
	// {
	// 	// m_NonInteractiveRefresh.m_pPixelShaderStartup->Release();
	// 	// m_NonInteractiveRefresh.m_pPixelShaderStartup = NULL;
	// }
	//
	// if ( m_NonInteractiveRefresh.m_pPixelShaderStartupPass2 )
	// {
	// 	// m_NonInteractiveRefresh.m_pPixelShaderStartupPass2->Release();
	// 	// m_NonInteractiveRefresh.m_pPixelShaderStartupPass2 = NULL;
	// }
	//
	// if ( m_NonInteractiveRefresh.m_pVertexDecl )
	// {
	// 	// m_NonInteractiveRefresh.m_pVertexDecl->Release();
	// 	m_NonInteractiveRefresh.m_pVertexDecl = NULL;
	// }
}

bool CShaderDeviceVK::InNonInteractiveMode() const
{
	// return m_NonInteractiveRefresh.m_Mode != MATERIAL_NON_INTERACTIVE_MODE_NONE;
	return false;
}

void CShaderDeviceVK::EnableNonInteractiveMode( MaterialNonInteractiveMode_t mode, ShaderNonInteractiveInfo_t *pInfo )
{
	if ( !IsX360() )
		return;
	if ( pInfo && ( pInfo->m_hTempFullscreenTexture == INVALID_SHADERAPI_TEXTURE_HANDLE ) )
	{
		mode = MATERIAL_NON_INTERACTIVE_MODE_NONE;
	}
	// m_NonInteractiveRefresh.m_Mode = mode;
	// if ( pInfo )
	// {
	// 	m_NonInteractiveRefresh.m_Info = *pInfo;
	// }
	// m_NonInteractiveRefresh.m_nPacifierFrame = 0;

	if ( mode != MATERIAL_NON_INTERACTIVE_MODE_NONE )
	{
		ConVarRef mat_monitorgamma( "mat_monitorgamma" );
		ConVarRef mat_monitorgamma_tv_range_min( "mat_monitorgamma_tv_range_min" );
		ConVarRef mat_monitorgamma_tv_range_max( "mat_monitorgamma_tv_range_max" );
		ConVarRef mat_monitorgamma_tv_exp( "mat_monitorgamma_tv_exp" );
		ConVarRef mat_monitorgamma_tv_enabled( "mat_monitorgamma_tv_enabled" );
		SetHardwareGammaRamp( mat_monitorgamma.GetFloat(), mat_monitorgamma_tv_range_min.GetFloat(), mat_monitorgamma_tv_range_max.GetFloat(),
			mat_monitorgamma_tv_exp.GetFloat(), mat_monitorgamma_tv_enabled.GetBool() );
	}

#ifdef _X360
	if ( mode != MATERIAL_NON_INTERACTIVE_MODE_NONE )
	{
		// HACK: VSync off (prevents us wasting time blocking on VSync due to our irregular present intervals)
		Dx9Device()->SetRenderState( D3DRS_PRESENTINTERVAL, D3DPRESENT_INTERVAL_IMMEDIATE );
	}
	else
	{
		// HACK: VSync on (defaulting to on on 360 is fine, but really should save+restore this state)
		Dx9Device()->SetRenderState( D3DRS_PRESENTINTERVAL, D3DPRESENT_INTERVAL_ONE );
	}
#endif

//	Msg( "Time elapsed: %.3f Peak %.3f Ave %.5f Count %d Count Above %d\n", Plat_FloatTime() - m_NonInteractiveRefresh.m_flStartTime,
//		m_NonInteractiveRefresh.m_flPeakDt, m_NonInteractiveRefresh.m_flTotalDt / m_NonInteractiveRefresh.m_nSamples, m_NonInteractiveRefresh.m_nSamples, m_NonInteractiveRefresh.m_nCountAbove66 );

	// m_NonInteractiveRefresh.m_flStartTime = m_NonInteractiveRefresh.m_flLastPresentTime = m_NonInteractiveRefresh.m_flLastPacifierTime = Plat_FloatTime();
	// m_NonInteractiveRefresh.m_flPeakDt = 0.0f;
	// m_NonInteractiveRefresh.m_flTotalDt = 0.0f;
	// m_NonInteractiveRefresh.m_nSamples = 0;
	// m_NonInteractiveRefresh.m_nCountAbove66 = 0;
}

void CShaderDeviceVK::UpdatePresentStats()
{
	float t = Plat_FloatTime();
	// float flActualDt = t - m_NonInteractiveRefresh.m_flLastPresentTime;
	// if ( flActualDt > m_NonInteractiveRefresh.m_flPeakDt )
	// {
	// 	m_NonInteractiveRefresh.m_flPeakDt = flActualDt;
	// }
	// if ( flActualDt > 0.066 )
	// {
	// 	++m_NonInteractiveRefresh.m_nCountAbove66;
	// }
	//
	// m_NonInteractiveRefresh.m_flTotalDt += flActualDt;
	// ++m_NonInteractiveRefresh.m_nSamples;
	//
	// t = Plat_FloatTime();
	// m_NonInteractiveRefresh.m_flLastPresentTime = t;
}

void CShaderDeviceVK::RefreshFrontBufferNonInteractive()
{
	if ( !IsX360() || !InNonInteractiveMode() )
		return;

	// Other code should not be talking to D3D at the same time as this
	// AUTO_LOCK( m_nonInteractiveModeMutex );

#ifdef _X360
	g_pShaderAPI->OwnGPUResources( false );
	IDirect3DBaseTexture *pTexture = g_pShaderAPI->GetD3DTexture( m_NonInteractiveRefresh.m_Info.m_hTempFullscreenTexture );

	int w, h;
	g_pShaderAPI->GetBackBufferDimensions( w, h );
	XMMATRIX matWVP = XMMatrixOrthographicOffCenterLH( 0, (FLOAT)w, (FLOAT)h, 0, 0, 1 );

	// Structure to hold vertex data.
	struct TEXVERTEX
	{
		FLOAT       Position[3];
		FLOAT       TexCoord[2];
	};
	TEXVERTEX Vertices[4];

	Vertices[0].Position[0] = -0.5f;
	Vertices[0].Position[1] = -0.5f;
	Vertices[0].Position[2] = 0;
	Vertices[0].TexCoord[0] = 0;
	Vertices[0].TexCoord[1] = 0;

	Vertices[1].Position[0] = w-0.5f;
	Vertices[1].Position[1] = -0.5f;
	Vertices[1].Position[2] = 0;
	Vertices[1].TexCoord[0] = 1;
	Vertices[1].TexCoord[1] = 0;

	Vertices[2].Position[0] = w-0.5f;
	Vertices[2].Position[1] = h-0.5f;
	Vertices[2].Position[2] = 0;
	Vertices[2].TexCoord[0] = 1;
	Vertices[2].TexCoord[1] = 1;

	Vertices[3].Position[0] = -0.5f;
	Vertices[3].Position[1] = h-0.5f;
	Vertices[3].Position[2] = 0;
	Vertices[3].TexCoord[0] = 0;
	Vertices[3].TexCoord[1] = 1;

	D3DVIEWPORT9 viewport;
	viewport.X = viewport.Y = 0;
	viewport.Width = w; viewport.Height = h;
	viewport.MinZ = ReverseDepthOnX360() ? 1.0f : 0.0f;
	viewport.MaxZ = 1.0f - viewport.MinZ;

	bool bInStartupMode = ( m_NonInteractiveRefresh.m_Mode == MATERIAL_NON_INTERACTIVE_MODE_STARTUP );

	float flDepth = (ShaderUtil()->GetConfig().bReverseDepth ^ ReverseDepthOnX360()) ? 0.0f : 1.0f;
	Dx9Device()->Clear( 0, NULL, D3DCLEAR_ZBUFFER, 0, flDepth, 0L );

	Dx9Device()->SetViewport( &viewport );
	Dx9Device()->SetTexture( 0, pTexture );
	Dx9Device()->SetVertexShader( m_NonInteractiveRefresh.m_pVertexShader );
	Dx9Device()->SetPixelShader( bInStartupMode ? m_NonInteractiveRefresh.m_pPixelShaderStartup : m_NonInteractiveRefresh.m_pPixelShader );
	Dx9Device()->SetVertexShaderConstantF( 0, (FLOAT*)&matWVP, 4 );
	Dx9Device()->SetVertexDeclaration( m_NonInteractiveRefresh.m_pVertexDecl );
	Dx9Device()->SetSamplerState( 0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP );
	Dx9Device()->SetSamplerState( 0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP );
	Dx9Device()->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR );
	Dx9Device()->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR );

	tmZone( TELEMETRY_LEVEL1, TMZF_NONE, "%s", __FUNCTION__ );

	Dx9Device()->DrawPrimitiveUP( D3DPT_QUADLIST, 1, Vertices, sizeof( TEXVERTEX ) );

	if ( bInStartupMode )
	{
		float flXPos = m_NonInteractiveRefresh.m_Info.m_flNormalizedX;
		float flYPos = m_NonInteractiveRefresh.m_Info.m_flNormalizedY;
		float flHeight = m_NonInteractiveRefresh.m_Info.m_flNormalizedSize;
		int nSize = h * flHeight;
		int x = w * flXPos - nSize * 0.5f;
		int y = h * flYPos - nSize * 0.5f;
		w = h = nSize;

		Vertices[0].Position[0] = x - 0.5f;
		Vertices[0].Position[1] = y - 0.5f;
		Vertices[1].Position[0] = x+w-0.5f;
		Vertices[1].Position[1] = y - 0.5f;
		Vertices[2].Position[0] = x+w-0.5f;
		Vertices[2].Position[1] = y+h-0.5f;
		Vertices[3].Position[0] = x - 0.5f;
		Vertices[3].Position[1] = y+h-0.5f;

		float t = Plat_FloatTime();
		float flDt = t - m_NonInteractiveRefresh.m_flLastPacifierTime;
		if ( flDt > 0.030f )
		{
			if ( ++m_NonInteractiveRefresh.m_nPacifierFrame >= m_NonInteractiveRefresh.m_Info.m_nPacifierCount )
			{
				m_NonInteractiveRefresh.m_nPacifierFrame = 0;
			}
			m_NonInteractiveRefresh.m_flLastPacifierTime = t;
		}

		pTexture = g_pShaderAPI->GetD3DTexture( m_NonInteractiveRefresh.m_Info.m_pPacifierTextures[ m_NonInteractiveRefresh.m_nPacifierFrame ] );
		Dx9Device()->SetRenderState( D3DRS_ALPHABLENDENABLE, 1 );
		Dx9Device()->SetRenderState( D3DRS_SRCBLEND, D3DBLEND_SRCALPHA );
		Dx9Device()->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );
		Dx9Device()->SetTexture( 0, pTexture );
		Dx9Device()->SetPixelShader( m_NonInteractiveRefresh.m_pPixelShaderStartupPass2 );
		Dx9Device()->DrawPrimitiveUP( D3DPT_QUADLIST, 1, Vertices, sizeof( TEXVERTEX ) );
	}

	Dx9Device()->SetVertexShader( NULL );
	Dx9Device()->SetPixelShader( NULL );
	Dx9Device()->SetTexture( 0, NULL );
	Dx9Device()->SetVertexDeclaration( NULL );

	tmZone( TELEMETRY_LEVEL1, TMZF_NONE, "D3DPresent" );

	Dx9Device()->Present( 0, 0, 0, 0 );
	g_pShaderAPI->QueueResetRenderState();
	g_pShaderAPI->OwnGPUResources( true );

	UpdatePresentStats();
#endif
}


//-----------------------------------------------------------------------------
// Page flip
//-----------------------------------------------------------------------------
void CShaderDeviceVK::Present()
{
	LOCK_SHADERAPI();

	// need to flush the dynamic buffer
	g_pShaderAPI->FlushBufferedPrimitives();

	if ( !IsDeactivated() )
	{
		// Dx9Device()->EndScene();
	}

	HRESULT hr = S_OK;

	// if we're in queued mode, don't present if the device is already lost
	bool bValidPresent = true;
	bool bInMainThread = ThreadInMainThread();
	if ( !bInMainThread )
	{
		// don't present if the device is in an invalid state and in queued mode
		if ( m_DeviceState != DEVICE_STATE_OK )
		{
			bValidPresent = false;
		}
		// check for lost device early in threaded mode
		// CheckDeviceLost( m_bOtherAppInitializing );
		if ( m_DeviceState != DEVICE_STATE_OK )
		{
			bValidPresent = false;
		}
	}
	// Copy the back buffer into the non-interactive temp buffer
	// if ( m_NonInteractiveRefresh.m_Mode == MATERIAL_NON_INTERACTIVE_MODE_LEVEL_LOAD )
	// {
	// 	g_pShaderAPI->CopyRenderTargetToTextureEx( m_NonInteractiveRefresh.m_Info.m_hTempFullscreenTexture, 0, NULL, NULL );
	// }

	// If we're not iconified, try to present (without this check, we can flicker when Alt-Tabbed away)
	if ((IsIconic( ( HWND )m_hWnd ) == 0 && bValidPresent) )
	{
		if ( IsPC() && ( m_IsResizing ) )
		{
			RECT destRect;
			GetClientRect( ( HWND )m_hWnd, &destRect );


			ShaderViewport_t viewport;
			g_pShaderAPI->GetViewports( &viewport, 1 );

			RECT srcRect;
			srcRect.left = viewport.m_nTopLeftX;
			srcRect.right = viewport.m_nTopLeftX + viewport.m_nWidth;
			srcRect.top = viewport.m_nTopLeftY;
			srcRect.bottom = viewport.m_nTopLeftY + viewport.m_nHeight;

			// hr = VKDevice()->Present( &srcRect, &destRect, m_ViewHWnd, 0 );
		}
		else
		{
			g_pShaderAPI->OwnGPUResources( false );
			// hr = VKDevice()->Present( 0, 0, 0, 0 );
		}
	}

	UpdatePresentStats();

	if ( IsWindows() )
	{
		if ( hr != 0/*D3DERR_DRIVERINTERNALERROR*/ )
		{
			/*	Usually this bug means that the driver has run out of internal video
				memory, due to leaking it slowly over several application restarts.
				As of summer 2007, IE in particular seemed to leak a lot of driver
				memory for every image context it created in the browser window. A
				reboot clears out the leaked memory and will generally allow the game
				to be run again; occasionally (but not frequently) it's necessary to
				reduce video settings in the game as well to run. But, this is too
				fine a distinction to explain in a dialog, so place the guilt on the
				user and ask them to reduce video settings regardless.
			*/

			Error( "Internal driver error at Present.\n"
				   "You're likely out of OS Paged Pool Memory! For more info, see\n"
				   "http://support.steampowered.com/cgi-bin/steampowered.cfg/php/enduser/std_adp.php?p_faqid=150\n" );
		}
		if ( hr != 0/*D3DERR_DEVICELOST*/ )
		{
			// MarkDeviceLost();
		}
	}

	// MeshMgr()->DiscardVertexBuffers();

	if ( bInMainThread )
	{
		// CheckDeviceLost( m_bOtherAppInitializing );
	}

	g_pShaderAPI->AdvancePIXFrame();

	if ( !IsDeactivated() )
	{
		if ( ( ShaderUtil()->GetConfig().bMeasureFillRate || ShaderUtil()->GetConfig().bVisualizeFillRate ) )
		{
			g_pShaderAPI->ClearBuffers( true, true, true, -1, -1 );
		}
		// VKDevice()->BeginScene();
	}
}


// We need to scale our colors to the range [16, 235] to keep our colors within TV standards.  Some colors might
//    still be out of gamut if any of the R, G, or B channels are more than 191 units apart from each other in
//    the 0-255 scale, but it looks like the 360 deals with this for us by lowering the bright saturated color components.
// NOTE: I'm leaving the max at 255 to retain whiter than whites.  On most TV's, we seems a little dark in the bright colors
//    compared to TV and movies when played in the same conditions.  This keeps out brights on par with what customers are
//    used to seeing.
// TV's generally have a 2.5 gamma, so we need to convert our 2.2 frame buffer into a 2.5 frame buffer for display on a TV

void CShaderDeviceVK::SetHardwareGammaRamp( float fGamma, float fGammaTVRangeMin, float fGammaTVRangeMax, float fGammaTVExponent, bool bTVEnabled )
{
	DevMsg( 2, "SetHardwareGammaRamp( %f )\n", fGamma );

	Assert( g_VkDevice );
	if( !g_VkDevice )
		return;

	// D3DGAMMARAMP gammaRamp;
	for ( int i = 0; i < 256; i++ )
	{
		float flInputValue = float( i ) / 255.0f;

		// Since the 360's sRGB read/write is a piecewise linear approximation, we need to correct for the difference in gamma space here
		float flSrgbGammaValue;
		if ( IsX360() ) // Should we also do this for the PS3?
		{
			// First undo the 360 broken sRGB curve by bringing the value back into linear space
			float flLinearValue = X360GammaToLinear( flInputValue );
			flLinearValue = clamp( flLinearValue, 0.0f, 1.0f );

			// Now apply a true sRGB curve to mimic PC hardware
			flSrgbGammaValue = SrgbLinearToGamma( flLinearValue ); // ( flLinearValue <= 0.0031308f ) ? ( flLinearValue * 12.92f ) : ( 1.055f * powf( flLinearValue, ( 1.0f / 2.4f ) ) ) - 0.055f;
			flSrgbGammaValue = clamp( flSrgbGammaValue, 0.0f, 1.0f );
		}
		else
		{
			flSrgbGammaValue = flInputValue;
		}

		// Apply the user controlled exponent curve
		float flCorrection = pow( flSrgbGammaValue, ( fGamma / 2.2f ) );
		flCorrection = clamp( flCorrection, 0.0f, 1.0f );

		// TV adjustment - Apply an exp and a scale and bias
		if ( bTVEnabled )
		{
			// Adjust for TV gamma of 2.5 by applying an exponent of 2.2 / 2.5 = 0.88
			flCorrection = pow( flCorrection, 2.2f / fGammaTVExponent );
			flCorrection = clamp( flCorrection, 0.0f, 1.0f );

			// Scale and bias to fit into the 16-235 range for TV's
			flCorrection = ( flCorrection * ( fGammaTVRangeMax - fGammaTVRangeMin ) / 255.0f ) + ( fGammaTVRangeMin / 255.0f );
			flCorrection = clamp( flCorrection, 0.0f, 1.0f );
		}

		// Generate final int value
		unsigned int val = ( int )( flCorrection * 65535.0f );
		// gammaRamp.red[i] = val;
		// gammaRamp.green[i] = val;
		// gammaRamp.blue[i] = val;
	}

	// Dx9Device()->SetGammaRamp( 0, D3DSGR_NO_CALIBRATION, &gammaRamp );
}


//-----------------------------------------------------------------------------
// Shader compilation
//-----------------------------------------------------------------------------
IShaderBuffer* CShaderDeviceVK::CompileShader( const char *pProgram, size_t nBufLen, const char *pShaderVersion )
{
	// return ShaderManager()->CompileShader( pProgram, nBufLen, pShaderVersion );
}

VertexShaderHandle_t CShaderDeviceVK::CreateVertexShader( IShaderBuffer *pBuffer )
{
	// return ShaderManager()->CreateVertexShader( pBuffer );
}

void CShaderDeviceVK::DestroyVertexShader( VertexShaderHandle_t hShader )
{
	// ShaderManager()->DestroyVertexShader( hShader );
}

GeometryShaderHandle_t CShaderDeviceVK::CreateGeometryShader( IShaderBuffer* pShaderBuffer )
{
	Assert( 0 );
	return GEOMETRY_SHADER_HANDLE_INVALID;
}

void CShaderDeviceVK::DestroyGeometryShader( GeometryShaderHandle_t hShader )
{
	Assert( hShader == GEOMETRY_SHADER_HANDLE_INVALID );
}

PixelShaderHandle_t CShaderDeviceVK::CreatePixelShader( IShaderBuffer *pBuffer )
{
return nullptr;
// 	return ShaderManager()->CreatePixelShader( pBuffer );
}

void CShaderDeviceVK::DestroyPixelShader( PixelShaderHandle_t hShader )
{
// return nullptr;
	// ShaderManager()->DestroyPixelShader( hShader );
}

//-----------------------------------------------------------------------------
// Creates/destroys Mesh
// NOTE: Will be deprecated soon!
//-----------------------------------------------------------------------------
IMesh* CShaderDeviceVK::CreateStaticMesh( VertexFormat_t vertexFormat, const char *pTextureBudgetGroup, IMaterial * pMaterial )
{
	LOCK_SHADERAPI();
	return nullptr;
	// return MeshMgr()->CreateStaticMesh( vertexFormat, pTextureBudgetGroup, pMaterial );
}

void CShaderDeviceVK::DestroyStaticMesh( IMesh* pMesh )
{
	LOCK_SHADERAPI();
	// MeshMgr()->DestroyStaticMesh( pMesh );
}


//-----------------------------------------------------------------------------
// Creates/destroys vertex buffers + index buffers
//-----------------------------------------------------------------------------
IVertexBuffer *CShaderDeviceVK::CreateVertexBuffer( ShaderBufferType_t type, VertexFormat_t fmt, int nVertexCount, const char *pBudgetGroup )
{
	LOCK_SHADERAPI();
	return nullptr;
	// return MeshMgr()->CreateVertexBuffer( type, fmt, nVertexCount, pBudgetGroup );
}

void CShaderDeviceVK::DestroyVertexBuffer( IVertexBuffer *pVertexBuffer )
{
	LOCK_SHADERAPI();
	// MeshMgr()->DestroyVertexBuffer( pVertexBuffer );
}

IIndexBuffer *CShaderDeviceVK::CreateIndexBuffer( ShaderBufferType_t bufferType, MaterialIndexFormat_t fmt, int nIndexCount, const char *pBudgetGroup )
{
	LOCK_SHADERAPI();
	return nullptr;
	// return MeshMgr()->CreateIndexBuffer( bufferType, fmt, nIndexCount, pBudgetGroup );
}

void CShaderDeviceVK::DestroyIndexBuffer( IIndexBuffer *pIndexBuffer )
{
	LOCK_SHADERAPI();
	// MeshMgr()->DestroyIndexBuffer( pIndexBuffer );
}

IVertexBuffer *CShaderDeviceVK::GetDynamicVertexBuffer( int streamID, VertexFormat_t vertexFormat, bool bBuffered )
{
	LOCK_SHADERAPI();
	return nullptr;
	// return MeshMgr()->GetDynamicVertexBuffer( streamID, vertexFormat, bBuffered );
}

IIndexBuffer *CShaderDeviceVK::GetDynamicIndexBuffer( MaterialIndexFormat_t fmt, bool bBuffered )
{
	LOCK_SHADERAPI();
	return nullptr;
	// return MeshMgr()->GetDynamicIndexBuffer( fmt, bBuffered );
}