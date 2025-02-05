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

#include "icvar.h"
#include "tier0/dbg.h"
#include "vstdlib/iprocessutils.h"

#include <tier1/tier1.h>

//-----------------------------------------------------------------------------
// These tier1 libraries must be set by any users of this library.
// They can be set by calling ConnectTier1Libraries or InitDefaultFileSystem.
// It is hoped that setting this, and using this library will be the common mechanism for
// allowing link libraries to access tier1 library interfaces
//-----------------------------------------------------------------------------
ICvar	      *cvar	       = 0;
ICvar	      *g_pCVar	       = 0;
IProcessUtils *g_pProcessUtils = 0;
static bool    s_bConnected    = false;

// for utlsortvector.h
#ifndef _WIN32
void *g_pUtlSortVectorQSortContext = NULL;
#endif

//-----------------------------------------------------------------------------
// Call this to connect to all tier 1 libraries.
// It's up to the caller to check the globals it cares about to see if ones are missing
//-----------------------------------------------------------------------------
void ConnectTier1Libraries( CreateInterfaceFn *pFactoryList, int nFactoryCount )
{
	// Don't connect twice..
	if ( s_bConnected ) return;

	s_bConnected = true;

	for ( int i = 0; i < nFactoryCount; ++i ) {
		if ( !g_pCVar ) cvar = g_pCVar = ( ICvar * )pFactoryList[ i ]( CVAR_INTERFACE_VERSION, NULL );
		if ( !g_pProcessUtils ) g_pProcessUtils = ( IProcessUtils * )pFactoryList[ i ]( PROCESS_UTILS_INTERFACE_VERSION, NULL );
	}
}

void DisconnectTier1Libraries( )
{
	if ( !s_bConnected ) return;

	g_pCVar = cvar	= 0;
	g_pProcessUtils = NULL;
	s_bConnected	= false;
}
