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
// Created by olokr on 16.03.2025.
//

#include "render.h"

#include "view_shared.h"
#include "tier3/tier3.h"
#include "tier1/utlstack.h"
#include "igame.h"
#include "iconfig.h"
#include "winlite.h"

#include "materialsystem/itexture.h"

#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_win32.h>

#include <tracy/Tracy.hpp>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


class CRender : IRender
{
public:
	CRender() {};
	~CRender() {};

public:

	void PreInit( CreateInterfaceFn pfnConfigFactory );
	void PostInit( );

public:
	void FrameBegin( );
	void FrameEnd( );
	void ViewSetupVis( bool novis, int numorigins, const Vector origin[] );
	void DrawSceneBegin( );
	void DrawSceneEnd( );

	const Vector&  ViewOrigin( );
	const QAngle&  ViewAngles( );
	const VMatrix& ViewMatrix( );
	const VMatrix& WorldToScreenMatrix( );

	float GetFramerate( );
	float GetZNear( );
	float GetZFar( );
	float GetFov( );
	float GetFovY( );
	float GetFovViewmodel( );

	bool ClipTransformWithProjection( const VMatrix& worldToScreen, const Vector& point, Vector* pClip );
	bool ClipTransform( const Vector& point, Vector* pClip );

	bool ScreenTransform( const Vector& point, Vector* pScreen );
	void SetMainView( const Vector& vecOrigin, const QAngle& angles );

	void ViewSetupVisEx( bool novis, int numorigins, const Vector origin[], unsigned& returnFlags );
	void BeginUpdateLightmaps( );
	void EndUpdateLightmaps( );
	bool InLightmapUpdate( ) const;
private:
	void InitVulkanInstance();

private:
	// Clear the view (assumes the render target has already been pushed)
	void ClearView( CViewSetup& view, int nFlags, ITexture* pRenderTarget, ITexture* pDepthTexture = NULL );

	const CViewSetup& CurrentView( ) const { return m_ViewStack.Top( ).m_View; }
	CViewSetup&	  CurrentView( ) { return m_ViewStack.Top( ).m_View; }

	// Stack of view info
	struct ViewStack_t
	{
		CViewSetup m_View;

		// matrices
		VMatrix m_matrixView;
		VMatrix m_matrixProjection;
		VMatrix m_matrixWorldToScreen;

		bool m_bIs2DView;
		bool m_bNoDraw;
	};

	// Y field of view, calculated from X FOV and screen aspect ratio.
	float m_yFOV;

	// timing
	double m_frameStartTime;
	float  m_framerate;

	float m_zNear;
	float m_zFar;

	// matrices
	VMatrix m_matrixView;
	VMatrix m_matrixProjection;
	VMatrix m_matrixWorldToScreen;

	Vector m_vecViewOrigin;
	QAngle m_vecViewAngles;

	CUtlStack< ViewStack_t > m_ViewStack;
	int			 m_iLightmapUpdateDepth;

	// config
	IConfig* m_pClientConfig;
	IConfig* m_pEngineConfig;

	// vulkan
	vk::Instance m_vkInstance;

	vk::PhysicalDevice m_vkPhysicalDevice;
	vk::Device m_vkDevice;



};

CRender s_Render;
IRender* g_pRenderEngine = ( IRender* )&s_Render;

void CRender::FrameBegin( ) {}
void CRender::FrameEnd( ) {}
void CRender::ViewSetupVis( bool novis, int numorigins, const Vector origin[] ) {}
void CRender::DrawSceneBegin( ) {}
void CRender::DrawSceneEnd( ) {}
const Vector&  CRender::ViewOrigin( ) { return m_vecViewOrigin; }
const QAngle&  CRender::ViewAngles( ) { return m_vecViewAngles; }
const VMatrix& CRender::ViewMatrix( ) { return m_matrixView; }
const VMatrix& CRender::WorldToScreenMatrix( ) { return m_matrixWorldToScreen; }
float CRender::GetFramerate( ) { return 0; }
float CRender::GetZNear( ) { return 0; }
float CRender::GetZFar( ) { return 0; }
float CRender::GetFov( ) { return 0; }
float CRender::GetFovY( ) { return 0; }
float CRender::GetFovViewmodel( ) { return 0; }
bool CRender::ClipTransformWithProjection( const VMatrix& worldToScreen, const Vector& point, Vector* pClip ) { return false; }
bool CRender::ClipTransform( const Vector& point, Vector* pClip ) { return false; }
bool CRender::ScreenTransform( const Vector& point, Vector* pScreen ) { return false; }
void CRender::SetMainView( const Vector& vecOrigin, const QAngle& angles ) {}
void CRender::ViewSetupVisEx( bool novis, int numorigins, const Vector origin[], unsigned& returnFlags ) {}
void CRender::BeginUpdateLightmaps( ) {}
void CRender::EndUpdateLightmaps( ) {}
bool CRender::InLightmapUpdate( ) const { return false; }
void CRender::ClearView( CViewSetup& view, int nFlags, ITexture* pRenderTarget, ITexture* pDepthTexture ) {}

static const char *s_aVkInstanceExtensions[] = {
	VK_KHR_SURFACE_EXTENSION_NAME,
	VK_KHR_WIN32_SURFACE_EXTENSION_NAME,
};

static const char *s_aVkInstanceLayers[] = {
	"VK_LAYER_KHRONOS_validation",
};

void CRender::InitVulkanInstance( )
{
	vk::ApplicationInfo appinfo{};
	appinfo.setApiVersion( VK_API_VERSION_1_4 );
	appinfo.setPEngineName( m_pEngineConfig->GetString( "engine/name", "oloproxx" ) );
	appinfo.setEngineVersion( m_pEngineConfig->GetInt( "engine/version", MAKE_VERSION(0,0,0)) );
	Msg( "Vulkan: Engine: %s %d\n", appinfo.pEngineName, appinfo.engineVersion );

	appinfo.setPApplicationName( m_pClientConfig->GetString( "app/name", "oloproxx" ) );
	appinfo.setApplicationVersion( m_pClientConfig->GetInt( "app/version", MAKE_VERSION( 0,0,0 ) ) );
	Msg( "Vulkan: Application %s %d\n", appinfo.pApplicationName, appinfo.applicationVersion );

	vk::InstanceCreateInfo info{};

	info.setPApplicationInfo( &appinfo );

	info.setEnabledExtensionCount( ARRAYSIZE( s_aVkInstanceExtensions ) );
	info.setPpEnabledExtensionNames( s_aVkInstanceExtensions );

	info.setEnabledLayerCount( ARRAYSIZE( s_aVkInstanceLayers ) );
	info.setPpEnabledLayerNames( s_aVkInstanceLayers );

	m_vkInstance = vk::createInstance( info );
}


void CRender::PreInit( CreateInterfaceFn pfnConfigFactory )
{
	ZoneScoped;
	Assert( pfnConfigFactory );

	m_pClientConfig = ( IConfig* )pfnConfigFactory( CLIENTCONFIG_INTERFACE_VERSION, nullptr );
	ErrorIfNot( m_pClientConfig, ( "Unable to load interface '%s' from config.dll", CLIENTCONFIG_INTERFACE_VERSION ) );

	m_pEngineConfig = ( IConfig* )pfnConfigFactory( ENGINECONFIG_INTERFACE_VERSION, nullptr );
	ErrorIfNot( m_pEngineConfig, ( "Unable to load interface '%s' from config.dll", ENGINECONFIG_INTERFACE_VERSION ) );

	try {
		InitVulkanInstance(  );
	} catch ( const std::exception& e ) {
		Error( "Failed to initialize Vulkan: %s", e.what( ) );
	}
}

void CRender::PostInit( )
{
	game->GetMainDeviceWindow( );
	game->GetMainWindow( );

	HWND* hWnd = ( HWND* )game->GetMainDeviceWindow( );
}
