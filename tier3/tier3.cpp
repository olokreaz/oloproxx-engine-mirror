//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: A higher level link library for general use in the game and tools.
//
//===========================================================================//

#include "tier0/dbg.h"
#include "tier3/tier3.h"

#include "scirpt/scriptmgr.h"

//-----------------------------------------------------------------------------
// These tier3 libraries must be set by any users of this library.
// They can be set by calling ConnectTier3Libraries.
// It is hoped that setting this, and using this library will be the common mechanism for
// allowing link libraries to access tier3 library interfaces
//-----------------------------------------------------------------------------
namespace tier3::scripts
{
	IScriptMgr* mgr;
}
tier3::scripts::IScriptMgr* g_pScriptMgr;

//-----------------------------------------------------------------------------
// Call this to connect to all tier 3 libraries.
// It's up to the caller to check the globals it cares about to see if ones are missing
//-----------------------------------------------------------------------------
void ConnectTier3Libraries( CreateInterfaceFn *pFactoryList, int nFactoryCount )
{
	// Don't connect twice..
	/* Assert( !g_pInterface ); */
	Assert(!g_pScriptMgr);
	for ( int i = 0; i < nFactoryCount; ++i ) {
		/*
			if ( !g_pInterface ) g_pInterface = ( IInterface * )pFactoryList[ i ]( INTERFACE_INTERFACE_VERSION, NULL );
		*/
		if (!g_pScriptMgr) tier3::scripts::mgr = g_pScriptMgr = (tier3::scripts::IScriptMgr*)pFactoryList[i](SCRIPTMGR_INTERFACE_VERSION, NULL);
	}
}

void DisconnectTier3Libraries( )
{
	/*
		g_pInterface = NULL;
	*/
	g_pScriptMgr = tier3::scripts::mgr = NULL;
}
