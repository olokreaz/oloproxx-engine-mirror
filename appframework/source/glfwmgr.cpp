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
// Created by olokr on 09.02.2025.
//

namespace std {
	typedef unsigned char byte;
}
#include <OpenImageIO/imageio.h>
// include be must frst

#include "appframework/ilaunchermgr.h"
#include "icommandline.h"
#include "strtools.h"

#include <stdexcept>
#include <utllinkedlist.h>

#include <glfw/glfw3.h>

// memdbgon must last include
#include <tier0/memdbgon.h>

class CGLFWMgr : public ILauncherMgr
{
public:
	CGLFWMgr( );

	// ILauncherMgr impls.
public:
	virtual bool Connect( CreateInterfaceFn factory );
	virtual void Disconnect( );

	virtual void *QueryInterface( const char *pInterfaceName );

	// Init, shutdown
	virtual InitReturnVal_t Init( );
	void			Shutdown( ) override;

	virtual bool CreateGameWindow( const char *pTitle, bool bWindowed, int width, int height );

	virtual void IncWindowRefCount( );
	virtual void DecWindowRefCount( );

	// Get the next N events. The function returns the number of events that were filled into your array.
	virtual int GetEvents( CCocoaEvent *pEvents, int nMaxEventsToReturn, bool debugEvents = false );

	// Set the mouse cursor position.
	virtual void SetCursorPosition( int x, int y );

	virtual void *GetWindowRef( ) { return ( void * )m_Window; }

	virtual void SetWindowFullScreen( bool bFullScreen, int nWidth, int nHeight );
	virtual bool IsWindowFullScreen( ) { return m_bFullScreen; }
	virtual void MoveWindow( int x, int y );
	virtual void SizeWindow( int width, int tall );
	virtual void PumpWindowsMessageLoop( );
	bool	     ShouldClose( ) override { return glfwWindowShouldClose( m_Window ); }
	virtual void DestroyGameWindow( );
	virtual void SetApplicationIcon( const char *pchAppIconFile );

	virtual void GetMouseDelta( int &x, int &y, bool bIgnoreNextMouseDelta = false )
	{
		x = m_nMouseXDelta;
		y = m_nMouseYDelta;
	}

	virtual void GetNativeDisplayInfo( int nDisplay, uint &nWidth, uint &nHeight, uint &nRefreshHz );    // Retrieve the size of the monitor (desktop)
	virtual void RenderedSize( uint &width, uint &height, bool set );				     // either set or retrieve rendered size value (from dxabstract)
	virtual void DisplayedSize( uint &width, uint &height );					     // query backbuffer size (window size whether FS or windowed)

	void SetMouseCursor( GLFWcursor *hCursor ) override;

#if defined( DX_TO_GL_ABSTRACTION )
	virtual void GetDesiredPixelFormatAttribsAndRendererInfo( uint **ptrOut, uint *countOut, GLMRendererInfoFields *rendInfoOut );

	virtual PseudoGLContextPtr GetMainContext( );
	// Get the NSGLContext for a window's main view - note this is the carbon windowref as an argument
	virtual PseudoGLContextPtr GetGLContextForWindow( void *windowref ) { return ( PseudoGLContextPtr )m_GLContext; }
	virtual PseudoGLContextPtr CreateExtraContext( );
	virtual void		   DeleteContext( PseudoGLContextPtr hContext );
	virtual bool		   MakeContextCurrent( PseudoGLContextPtr hContext );
	virtual GLMDisplayDB	  *GetDisplayDB( void );

	virtual void ShowPixels( CShowPixelsParams *params );
#endif

	virtual void GetStackCrawl( CStackCrawlParams *params );

	virtual void WaitUntilUserInput( int msSleepTime );

	// Post an event to the input event queue.
	// if debugEvent is true, post it to the debug event queue.
	void PostEvent( const CCocoaEvent &theEvent, bool debugEvent = false );

	virtual void SetMouseVisible( bool bState );
	virtual void SetForbidMouseGrab( bool bForbidMouseGrab ) { m_bForbidMouseGrab = bForbidMouseGrab; }

	virtual void OnFrameRendered( );

	virtual void SetGammaRamp( const uint16 *pRed, const uint16 *pGreen, const uint16 *pBlue );

	virtual double GetPrevGLSwapWindowTime( ) { return m_flPrevGLSwapWindowTime; }

	// Called to create a game window that will be hidden, designed for
	// getting an OpenGL context going so we can begin initializing things.
	bool CreateHiddenGameWindow( const char *pTitle, int width, int height );

private:
	// #if defined( DX_TO_GL_ABSTRACTION )
	// 	SDL_GLContext m_GLContext;
	// 	GLuint	      m_readFBO;
	// 	GLMDisplayDB *m_displayDB;
	// #endif
	//
	// #if defined( OSX )
	// 	// bool					m_leopard;					// true if <10.6.3 and we have to do extra work for fullscreen handling
	// 	bool m_force_vsync;    // true if 10.6.4 + bad NV driver
	// #endif

	uint m_nWindowRefCount;

	GLFWwindow *m_Window;
	// SDL_Window *m_Window;

	bool	    m_bCursorVisible;
	bool	    m_bSetMouseVisibleCalled;
	GLFWcursor *m_hCursor;
	bool	    m_bSetMouseCursorCalled;

	bool m_bHasFocus;
	bool m_bFullScreen;
	bool m_SizeWindowFullScreenState;    // fullscreen state when SizeWindow() was called.
	bool m_bForbidMouseGrab;

	bool m_WindowShownAndRaised;

	int m_nMouseXDelta;
	int m_nMouseYDelta;

	int m_ScreenWidth;
	int m_ScreenHeight;

	int m_renderedWidth;
	int m_rendererHeight;

	int m_WindowWidth;
	int m_WindowHeight;

	bool m_bExpectSyntheticMouseMotion;
	int  m_nMouseTargetX;
	int  m_nMouseTargetY;
	int  m_nWarpDelta;
	bool m_bRawInput;

	int m_lastKnownSwapInterval;	// -1 if unknown, 0/1 otherwise
	int m_lastKnownSwapLimit;	// -1 if unknown, 0/1 otherwise

	int m_pixelFormatAttribs[ 32 ];
	int m_pixelFormatAttribCount;

	float m_flMouseXScale;
	float m_flMouseYScale;

	// !!! FIXME: can we rename these from "Cocoa"?
	CThreadMutex			   m_CocoaEventsMutex;	  // use for either queue below
	CUtlLinkedList< CCocoaEvent, int > m_CocoaEvents;
	CUtlLinkedList< CCocoaEvent, int > m_DebugEvents;	  // intercepted keys which wil be passed over to GLM

	uint	 m_keyModifierMask;
	uint32_t m_keyModifiers;
	uint32_t m_mouseButtons;

	bool   m_bGotMouseButtonDown;
	uint32 m_MouseButtonDownTimeStamp;
	int    m_MouseButtonDownX;
	int    m_MouseButtonDownY;

	bool m_bResetVsync;
	int  m_nFramesToSkip;

private:
	double m_flPrevGLSwapWindowTime;
};

int  CGLFWMgr::GetEvents( CCocoaEvent *pEvents, int nMaxEventsToReturn, bool debugEvents ) { throw std::logic_error( "Not implemented" ); }
void CGLFWMgr::RenderedSize( uint &width, uint &height, bool set ) { throw std::logic_error( "Not implemented" ); }
void CGLFWMgr::DisplayedSize( uint &width, uint &height ) { throw std::logic_error( "Not implemented" ); }
void CGLFWMgr::GetStackCrawl( CStackCrawlParams *params ) { throw std::logic_error( "Not implemented" ); }
void CGLFWMgr::WaitUntilUserInput( int msSleepTime ) { throw std::logic_error( "Not implemented" ); }
void CGLFWMgr::PostEvent( const CCocoaEvent &theEvent, bool debugEvent ) { throw std::logic_error( "Not implemented" ); }
void CGLFWMgr::SetMouseVisible( bool bState ) { throw std::logic_error( "Not implemented" ); }
void CGLFWMgr::OnFrameRendered( ) { throw std::logic_error( "Not implemented" ); }
void CGLFWMgr::SetGammaRamp( const uint16 *pRed, const uint16 *pGreen, const uint16 *pBlue ) { throw std::logic_error( "Not implemented" ); }

ILauncherMgr *g_pLauncherMgr = nullptr;

void *CreateGLFWMgr( )
{
	if ( g_pLauncherMgr == nullptr ) g_pLauncherMgr = new CGLFWMgr( );
	return g_pLauncherMgr;
}

static int GetLargestDisplaySize( int &Width, int &Height )
{
	int32 nDisplay = 0;

	Width  = 640;
	Height = 480;

	int32 nDisplayCount = 0;
	auto  ppDisplays    = glfwGetMonitors( &nDisplayCount );

	for ( int i = 0; i < nDisplayCount; i++ ) {
		const GLFWvidmode *pMode = glfwGetVideoMode( ppDisplays[ i ] );

		if ( ( pMode->width > Width ) || ( ( pMode->width == Width ) && ( pMode->height > Height ) ) ) {
			Width	 = pMode->width;
			Height	 = pMode->height;
			nDisplay = i;
		}
	}

	return nDisplay;
}

CGLFWMgr::CGLFWMgr( )
{
	m_Window = nullptr;
	Init( );
}

bool CGLFWMgr::Connect( CreateInterfaceFn factory ) { return true; }
void CGLFWMgr::Disconnect( ) {}

void *CGLFWMgr::QueryInterface( const char *pInterfaceName )
{
	if ( !Q_stricmp( pInterfaceName, GLFWMGR_INTERFACE_VERSION ) ) return this;
	return NULL;
}

InitReturnVal_t CGLFWMgr::Init( )
{
	if ( m_Window != nullptr ) return INIT_OK;

	if ( !glfwInit( ) ) {
		const char *reson;
		glfwGetError( &reson );
		Error( "GLFW can't init: %s", reson );
	}

	glfwWindowHint( GLFW_OPENGL_API, GLFW_NO_API );

	Msg( "GLFW video target is '%s'\n", "Vulkan" );

	m_bForbidMouseGrab = true;
	if ( !CommandLine( )->FindParm( "-nomousegrab" ) && CommandLine( )->FindParm( "-mousegrab" ) ) m_bForbidMouseGrab = false;

	m_WindowShownAndRaised = false;

	m_bCursorVisible	 = true;
	m_bSetMouseVisibleCalled = false;
	m_hCursor		 = NULL;
	m_bSetMouseCursorCalled	 = false;

	m_bHasFocus	  = true;
	m_keyModifiers	  = 0;
	m_keyModifierMask = 0;
	m_mouseButtons	  = 0;
#if defined( DX_TO_GL_ABSTRACTION )
	m_GLContext = NULL;
	m_readFBO   = 0;
	m_displayDB = NULL;
#endif
	m_nWindowRefCount	    = 0;
	m_Window		    = NULL;
	m_bFullScreen		    = false;
	m_SizeWindowFullScreenState = false;
	m_nMouseXDelta		    = 0;
	m_nMouseYDelta		    = 0;
	m_ScreenWidth		    = 0;
	m_ScreenHeight		    = 0;
	m_renderedWidth		    = 0;
	m_rendererHeight	    = 0;
	m_WindowWidth		    = 0;
	m_WindowHeight		    = 0;
	m_pixelFormatAttribCount    = 0;
	// m_lastKnownSwapInterval	    = kBogusSwapInterval;
	m_lastKnownSwapLimit = -1;
	m_flMouseXScale	     = 1.0f;
	m_flMouseYScale	     = 1.0f;

	m_bGotMouseButtonDown	   = false;
	m_MouseButtonDownTimeStamp = 0;
	m_MouseButtonDownX	   = 0;
	m_MouseButtonDownY	   = 0;

	m_bExpectSyntheticMouseMotion = false;
	m_nMouseTargetX		      = 0;
	m_nMouseTargetY		      = 0;
	m_nWarpDelta		      = 0;
	m_bRawInput		      = false;

	m_nFramesToSkip = 0;
	m_bResetVsync	= false;

	m_flPrevGLSwapWindowTime = 0.0f;

	return INIT_OK;
}

void CGLFWMgr::Shutdown( )
{
	if ( m_Window ) {
		m_nWindowRefCount = 1;
		DestroyGameWindow( );
	}

	glfwTerminate( );
}

bool CGLFWMgr::CreateGameWindow( const char *pTitle, bool bWindowed, int width, int height )
{
	//

	bool bShowWindow       = true;
	m_WindowShownAndRaised = false;

	if ( ( width <= 0 ) || ( height <= 0 ) ) {
		bShowWindow = false;
		uint defaultWidth;
		uint defaultHeight;
		uint defaultRefreshHz;	  // Not used

		this->GetNativeDisplayInfo( -1, defaultWidth, defaultHeight, defaultRefreshHz );
		if ( 0 == defaultWidth ) defaultWidth = 1024;
		if ( 0 == defaultHeight ) defaultHeight = 768;

		width  = m_WindowWidth ? m_WindowWidth : defaultWidth;
		height = m_WindowHeight ? m_WindowHeight : defaultHeight;
	}

	if ( m_Window ) {
		if ( pTitle ) glfwSetWindowTitle( m_Window, pTitle );

		if ( ( m_bFullScreen != !bWindowed ) ) {
			SetWindowFullScreen( !bWindowed, width, height );
			//
		} else if ( bShowWindow ) {
			SizeWindow( width, height );
		}

		if ( bShowWindow ) {
			glfwShowWindow( m_Window );
			glfwFocusWindow( m_Window );
			m_WindowShownAndRaised = true;
		}

		return true;
	}

	if ( CreateHiddenGameWindow( pTitle, width, height ) ) {
		glfwShowWindow( m_Window );
		return true;
	} else {
		return false;
	}
	//
}

bool CGLFWMgr::CreateHiddenGameWindow( const char *pTitle, int width, int height )
{
	Assert( !m_Window );
	Assert( !m_bFullScreen );

	int x = 0;
	int y = 0;

	glfwWindowHint( GLFW_VISIBLE, GLFW_FALSE );
	m_Window = glfwCreateWindow( width, height, pTitle, nullptr, NULL );

	if ( !m_Window ) {
		const char *desc;
		glfwGetError( &desc );
		Error( "Failed to create GLFW window: %s", desc );
	}

	m_WindowWidth  = width;
	m_WindowHeight = height;

	m_nMouseTargetX = m_WindowWidth / 2;
	m_nMouseTargetY = m_WindowHeight / 2;
	m_nWarpDelta	= Max( m_WindowHeight / 3, 200 );

	return true;
}

void CGLFWMgr::IncWindowRefCount( )
{
	if ( !m_Window ) return;
	m_nWindowRefCount++;
}
void CGLFWMgr::DecWindowRefCount( )
{
	if ( !m_Window ) return;

	Assert( m_nWindowRefCount >= 1 );
	if ( !m_nWindowRefCount ) return;

	m_nWindowRefCount--;

	if ( !m_nWindowRefCount ) {
		glfwSetWindowMonitor( m_Window, nullptr, 0, 0, 0, 0, 0 );
		glfwDestroyWindow( m_Window );
		m_Window = nullptr;
	}
}

void CGLFWMgr::SetCursorPosition( int x, int y ) { glfwSetCursorPos( m_Window, x, y ); }

void CGLFWMgr::SetMouseCursor( GLFWcursor *hCursor )
{
	if ( m_hCursor != hCursor ) {
		if ( hCursor ) SetMouseVisible( false );
		else m_hCursor = hCursor;
		m_bSetMouseCursorCalled = true;
	}
}

void CGLFWMgr::SetWindowFullScreen( bool bFullScreen, int nWidth, int nHeight )
{
	if ( bFullScreen ) {
		// Получаем монитор, на котором находится окно
		GLFWmonitor	  *monitor = glfwGetPrimaryMonitor( );
		const GLFWvidmode *mode	   = glfwGetVideoMode( monitor );

		// Устанавливаем размеры окна в разрешение монитора
		glfwSetWindowMonitor( m_Window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate );

		m_flMouseXScale = ( float )nWidth / ( float )mode->width;
		m_flMouseYScale = ( float )nHeight / ( float )mode->height;
	} else {
		// Возвращаем окно в оконный режим
		glfwSetWindowMonitor( m_Window, nullptr, 100, 100, nWidth, nHeight, 0 );    // Позиция и размеры окна могут быть изменены по вашему усмотрению
		m_flMouseXScale = 1.0f;
		m_flMouseYScale = 1.0f;
	}

	m_bFullScreen = bFullScreen;
}

void CGLFWMgr::MoveWindow( int x, int y ) { glfwSetWindowPos( m_Window, x, y ); }

void CGLFWMgr::SizeWindow( int width, int tall )
{
	if ( ( m_WindowWidth == width ) && ( m_WindowHeight == tall ) && ( m_SizeWindowFullScreenState == m_bFullScreen ) && m_WindowShownAndRaised ) return;

	m_SizeWindowFullScreenState = m_bFullScreen;

	glfwSetWindowSize( m_Window, width, tall );

	m_WindowWidth  = width;
	m_WindowHeight = tall;

	m_nMouseTargetX = m_WindowWidth / 2;
	m_nMouseTargetY = m_WindowHeight / 2;
	m_nWarpDelta	= Max( m_WindowHeight / 3, 200 );

	if ( !m_WindowShownAndRaised ) {
		glfwShowWindow( m_Window );
		glfwFocusWindow( m_Window );
		m_WindowShownAndRaised = true;
	} else {
		glfwFocusWindow( m_Window );
	}
}
void CGLFWMgr::PumpWindowsMessageLoop( ) { glfwPollEvents( ); }

void CGLFWMgr::DestroyGameWindow( )
{
	if ( m_Window ) DecWindowRefCount( );
}

void CGLFWMgr::SetApplicationIcon( const char *pchAppIconFile )
{
	GLFWimage icon;

	using namespace OIIO;

	auto image = ImageInput::open( pchAppIconFile );
	Assert( image );

	if ( !image ) {
		Warning( "CGLFWMgr::SetApplicationIcon(): Cannot open %s", pchAppIconFile );
		return;
	}

	const auto &spec = image->spec( );
	Assert( spec.nchannels == 4 && "Not RGBA format" );

	byte *imgBuf = ( byte * )malloc( spec.width * spec.height * spec.nchannels );
	if ( !imgBuf ) {
		Warning( "CGLFWMgr::SetApplicationIcon(): Memory allocation failed for image buffer" );
		image->close( );
		return;
	}

	if ( !image->read_image( 0, 0, 0, spec.nchannels, TypeDesc::UINT8, imgBuf ) ) {
		Warning( "CGLFWMgr::SetApplicationIcon(): Failed to read image data from %s", pchAppIconFile );
		free( imgBuf );
		image->close( );
		return;
	}

	icon.width  = spec.width;
	icon.height = spec.height;
	icon.pixels = imgBuf;
	glfwSetWindowIcon( m_Window, 1, &icon );
	image->close( );
	free( imgBuf );
}

void CGLFWMgr::GetNativeDisplayInfo( int nDisplay, uint &nWidth, uint &nHeight, uint &nRefreshHz )
{
	//
	int	      nMonitors = 0;
	GLFWmonitor **monitors	= glfwGetMonitors( &nMonitors );

	if ( nDisplay == -1 ) {
		int Width, Height;
		nDisplay = GetLargestDisplaySize( Width, Height );
	}

	const GLFWvidmode *mode = glfwGetVideoMode( monitors[ nDisplay ] );
	if ( mode == nullptr ) {
		Assert( 0 );
		mode = glfwGetVideoMode( glfwGetPrimaryMonitor( ) );
	}

	nRefreshHz = mode->refreshRate;
	nWidth	   = mode->width;
	nHeight	   = mode->height;

	//
}
