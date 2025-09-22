//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: A higher level link library for general use in the game and tools.
//
//===========================================================================//

#include "tier3/tier3.h"
#include "tier0/dbg.h"

#include "scirpt/scriptmgr.h"

//-----------------------------------------------------------------------------
// These tier3 libraries must be set by any users of this library.
// They can be set by calling ConnectTier3Libraries.
// It is hoped that setting this, and using this library will be the common mechanism for
// allowing link libraries to access tier3 library interfaces
//-----------------------------------------------------------------------------
IScriptMgr* g_pScriptMgr;

//-----------------------------------------------------------------------------
// Call this to connect to all tier 3 libraries.
// It's up to the caller to check the globals it cares about to see if ones are missing
//-----------------------------------------------------------------------------
void ConnectTier3Libraries( CreateInterfaceFn* pFactoryList, int nFactoryCount )
{
	// Don't connect twice..
	/* Assert( !g_pInterface ); */
	do
	{
		if ( !( !g_pScriptMgr ) )
		{
			_SpewInfo( SPEW_ASSERT, "tier3.cpp", 28 );
			SpewRetval_t retAssert = _SpewMessage( "%s", static_cast< const char* >( "Assertion Failed: ""!g_pScriptMgr" ) );
			CallAssertFailedNotifyFunc( "tier3.cpp", 28,"Assertion Failed: ""!g_pScriptMgr" );
			( ( void )0 );
			if ( retAssert == SPEW_DEBUGGER )
			{
				if ( !ShouldUseNewAssertDialog( )
				     || DoNewAssertDialog( "tier3.cpp", 28,
							   "Assertion Failed: "
							   "!g_pScriptMgr" ) )
				{
					__debugbreak( );
				}
				if ( false )
					_ExitOnFatalAssert( "tier3.cpp", 28 );
			}
		}
	}
	while ( 0 );
	for ( int i = 0; i < nFactoryCount; ++i )
	{
		/*
			if ( !g_pInterface ) g_pInterface = ( IInterface * )pFactoryList[ i ]( INTERFACE_INTERFACE_VERSION, NULL );
		*/
		if ( !g_pScriptMgr )
			g_pScriptMgr = ( IScriptMgr* )pFactoryList[ i ]( SCRIPTMGR_INTERFACE_VERSION, NULL );
	}
}

void DisconnectTier3Libraries( )
{
	/*
		g_pInterface = NULL;
	*/
	g_pScriptMgr = NULL;
}
