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

#include "client_pch.h"
#include "cl_localnetworkbackdoor.h"
#include "LocalNetworkBackdoor.h"
#include "iclientnetworkable.h"
#include "basehandle.h"
#include "client_class.h"
#include "dt_localtransfer.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CLocalNetworkBackdoor s_LocalNetworkBackdoor;

void CL_SetupLocalNetworkBackDoor( bool bUseBackDoor )
{
	if ( bUseBackDoor )
	{
		if ( !g_pLocalNetworkBackdoor )
		{
			// start using local backdoor mode
			g_pLocalNetworkBackdoor = &s_LocalNetworkBackdoor;
			g_pLocalNetworkBackdoor->StartBackdoorMode();
		}
	}
	else
	{
		if ( g_pLocalNetworkBackdoor )
		{
			// stop using localbackdooor mode
			g_pLocalNetworkBackdoor->StopBackdoorMode();
			g_pLocalNetworkBackdoor = NULL;
			cl.ForceFullUpdate(); // clear baselines, request full packet update
		}
	}
}


