//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
// $NoKeywords: $
//
//===========================================================================//
#ifndef INPUTSYSTEM_H
#define INPUTSYSTEM_H
#ifdef _WIN32
	#pragma once
#endif

#ifdef WIN32
	#if !defined( _X360 )
		#define _WIN32_WINNT 0x502
		// #include "../../dx9sdk/include/XInput.h"
		#include "../common/xbox/xboxstubs.h"
		#include <windows.h>
		#include <zmouse.h>
	#endif
#endif

#ifdef POSIX
	#include "posix_stubs.h"
#endif	  // POSIX

#include "appframework/ilaunchermgr.h"

#include "inputsystem/iinputsystem.h"
#include "tier2/tier2.h"

#include "bitvec.h"
#include "inputsystem/AnalogCode.h"
#include "inputsystem/ButtonCode.h"
#include "tier1/utlflags.h"
#include "tier1/utlvector.h"

#if defined( _X360 )
	#include "xbox/xbox_console.h"
	#include "xbox/xbox_win32stubs.h"
#endif

#include "steam/steam_api.h"

#define TOUCH_FINGER_MAX_COUNT 10

//-----------------------------------------------------------------------------
// Implementation of the input system
//-----------------------------------------------------------------------------
class CInputSystem : public CTier2AppSystem< IInputSystem >
{
	typedef CTier2AppSystem< IInputSystem > BaseClass;

public:
	// Constructor, destructor
	CInputSystem( );
	virtual ~CInputSystem( );

	// Inherited from IAppSystem
	virtual InitReturnVal_t Init( );
	virtual bool		Connect( CreateInterfaceFn factory );

	virtual void Shutdown( );

	// Inherited from IInputSystem
	virtual void		    AttachToWindow( void *hWnd );
	virtual void		    DetachFromWindow( );
	virtual void		    EnableInput( bool bEnable );
	virtual void		    EnableMessagePump( bool bEnable );
	virtual int		    GetPollTick( ) const;
	virtual void		    PollInputState( );
	virtual bool		    IsButtonDown( ButtonCode_t code ) const;
	virtual int		    GetButtonPressedTick( ButtonCode_t code ) const;
	virtual int		    GetButtonReleasedTick( ButtonCode_t code ) const;
	virtual int		    GetAnalogValue( AnalogCode_t code ) const;
	virtual int		    GetAnalogDelta( AnalogCode_t code ) const;
	virtual int		    GetEventCount( ) const;
	virtual const InputEvent_t *GetEventData( ) const;
	virtual void		    PostUserEvent( const InputEvent_t &event );
	virtual int		    GetJoystickCount( ) const;
	virtual void		    EnableJoystickInput( int nJoystick, bool bEnable );
	virtual void		    EnableJoystickDiagonalPOV( int nJoystick, bool bEnable );
	virtual void		    SampleDevices( void );
	virtual void		    SetRumble( float fLeftMotor, float fRightMotor, int userId );
	virtual void		    StopRumble( void );
	virtual void		    ResetInputState( void );
	virtual void		    SetPrimaryUserId( int userId );
	virtual const char	   *ButtonCodeToString( ButtonCode_t code ) const;
	virtual const char	   *AnalogCodeToString( AnalogCode_t code ) const;
	virtual ButtonCode_t	    StringToButtonCode( const char *pString ) const;
	virtual AnalogCode_t	    StringToAnalogCode( const char *pString ) const;
	virtual ButtonCode_t	    VirtualKeyToButtonCode( int nVirtualKey ) const;
	virtual int		    ButtonCodeToVirtualKey( ButtonCode_t code ) const;
	virtual ButtonCode_t	    ScanCodeToButtonCode( int lParam ) const;
	void			    CopyInputState( InputState_t *pDest, const InputState_t &src, bool bCopyEvents );
	virtual void		    SleepUntilInput( int nMaxSleepTimeMS );
	virtual int		    GetPollCount( ) const;
	virtual void		    SetCursorPosition( int x, int y );

	bool	     GetRawMouseAccumulators( int &accumX, int &accumY );
	void	     UpdateMouseButtonState( int nButtonMask, ButtonCode_t dblClickCode = BUTTON_CODE_INVALID );
	void	     PostButtonReleasedEvent( InputEventType_t nType, int nTick, ButtonCode_t scanCode, ButtonCode_t virtualCode );
	void	     UpdateMousePositionState( InputState_t &state, short x, short y );
	virtual bool GetTouchAccumulators( int fingerId, float &dx, float &dy );

	virtual void SetConsoleTextMode( bool bConsoleTextMode );

	// Windows proc
	LRESULT WindowProc( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam );

	// Release all buttons
	void ReleaseAllButtons( int nFirstButton = 0, int nLastButton = BUTTON_CODE_LAST - 1 );

	void PollInputState_Windows( );

	void PollInputState_Platform( );
	void ClearInputState( );

	int ComputeSampleTick( );

	LRESULT ChainWindowMessage( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam );

	void PostEvent( int nType, int nTick, int nData = 0, int nData2 = 0, int nData3 = 0 );
	void PostButtonPressedEvent( InputEventType_t nType, int nTick, ButtonCode_t scanCode, ButtonCode_t virtualCode );

	int ButtonMaskFromMouseWParam( WPARAM wParam, ButtonCode_t code = BUTTON_CODE_INVALID, bool bDown = false ) const;

	enum
	{
		INPUT_STATE_QUEUED = 0,
		INPUT_STATE_CURRENT,

		INPUT_STATE_COUNT,
	};

	InputState_t m_InputState[ INPUT_STATE_COUNT ];

	WNDPROC m_ChainedWndProc;
	HWND	m_hAttachedHWnd;
	bool	m_bEnabled;
	bool	m_bPumpEnabled;
	bool	m_bIsPolling;
	// Current action set
	GameActionSet_t m_currentActionSet[ STEAM_CONTROLLER_MAX_COUNT ];

	DWORD m_StartupTimeTick;
	int   m_nLastPollTick;
	int   m_nLastSampleTick;
	int   m_nPollCount;

	// Mouse wheel hack
	UINT m_uiMouseWheel;

	// Joystick info
	CUtlFlags< unsigned short > m_JoysticksEnabled;
	int			    m_nJoystickCount;
	bool			    m_bJoystickInitialized;
	bool			    m_bTouchInitialized;
	bool			    m_bXController;
	// JoystickInfo_t		    m_pJoystickInfo[ MAX_JOYSTICKS ];

	float  m_pRadialMenuStickVal[ STEAM_CONTROLLER_MAX_COUNT ][ 2 ];
	uint32 m_unNumConnected;
	float  m_flLastSteamControllerInput;
	int    m_nJoystickBaseline;
	int    m_nControllerType[ MAX_JOYSTICKS + STEAM_CONTROLLER_MAX_COUNT ];
	// raw mouse input
	bool m_bRawInputSupported;
	int  m_mouseRawAccumX;
	int  m_mouseRawAccumY;

	CSysModule *m_pRawInputDLL;
};

#endif	  // INPUTSYSTEM_H
