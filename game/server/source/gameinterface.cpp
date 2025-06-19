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
// Created by olokr on 02.03.2025.
//

#include "gameinterface.h"

#include "cdll_int.h"
#include "eiface.h"

#include <appframework/IAppSystemGroup.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CServerDLLSharedAppSystems : public IServerDLLSharedAppSystems
{
public:
	CServerDLLSharedAppSystems( )
	{
		// AddAppSystem( "soundemittersystem" DLL_EXT_STRING, SOUNDEMITTERSYSTEM_INTERFACE_VERSION );
		// AddAppSystem( "scenefilecache" DLL_EXT_STRING, SCENE_FILE_CACHE_INTERFACE_VERSION );
	}

	virtual int	    Count( ) { return m_Systems.Count( ); }
	virtual char const* GetDllName( int idx ) { return m_Systems[ idx ].m_pModuleName; }
	virtual char const* GetInterfaceName( int idx ) { return m_Systems[ idx ].m_pInterfaceName; }

private:
	void AddAppSystem( char const* moduleName, char const* interfaceName )
	{
		AppSystemInfo_t sys;
		sys.m_pModuleName    = moduleName;
		sys.m_pInterfaceName = interfaceName;
		m_Systems.AddToTail( sys );
	}

	CUtlVector< AppSystemInfo_t > m_Systems;
};

EXPOSE_SINGLE_INTERFACE( CServerDLLSharedAppSystems, IServerDLLSharedAppSystems, SERVER_DLL_SHARED_APPSYSTEMS );

CServerGameDLL g_ServerGameDLL;
// INTERFACEVERSION_SERVERGAMEDLL_VERSION_8 is compatible with the latest since we're only adding things to the end, so expose that as well.
// EXPOSE_SINGLE_INTERFACE_GLOBALVAR(CServerGameDLL, IServerGameDLL008, INTERFACEVERSION_SERVERGAMEDLL_VERSION_8, g_ServerGameDLL );
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CServerGameDLL, IServerGameDLL, INTERFACEVERSION_SERVERGAMEDLL, g_ServerGameDLL );

float					     CServerGameClients::ProcessUsercmds( edict_t* player, bf_read* buf, int numcmds, int totalcmds, int dropped_packets, bool ignore, bool paused ) { return 0.0f; }
bool					     CServerGameDLL::DLLInit( CreateInterfaceFn engineFactory, CreateInterfaceFn physicsFactory, CreateInterfaceFn fileSystemFactory, CGlobalVars* pGlobals ) { return true; }
void					     CServerGameDLL::DLLShutdown( ) {}
bool					     CServerGameDLL::ReplayInit( CreateInterfaceFn fnReplayFactory ) { return false; }
float					     CServerGameDLL::GetTickInterval( ) const { return 0.001; }
bool					     CServerGameDLL::GameInit( ) { return false; }
bool					     CServerGameDLL::LevelInit( const char* pMapName, char const* pMapEntities, char const* pOldLevel, char const* pLandmarkName, bool loadGame, bool background ) { return false; }
void					     CServerGameDLL::ServerActivate( edict_t* pEdictList, int edictCount, int clientMax ) {}
void					     CServerGameDLL::LevelShutdown( ) {}
void					     CServerGameDLL::GameFrame( bool simulating ) {}
void					     CServerGameDLL::GameShutdown( ) {}
void					     CServerGameDLL::PreClientUpdate( bool simulating ) {}
ServerClass*				     CServerGameDLL::GetAllServerClasses( ) { return nullptr; }
const char*				     CServerGameDLL::GetGameDescription( ) { return nullptr; }
void					     CServerGameDLL::CreateNetworkStringTables( ) {}
CSaveRestoreData*			     CServerGameDLL::SaveInit( int size ) { return nullptr; }
void					     CServerGameDLL::SaveWriteFields( CSaveRestoreData*, char const*, void*, datamap_t*, typedescription_t*, int ) {}
void					     CServerGameDLL::SaveReadFields( CSaveRestoreData*, char const*, void*, datamap_t*, typedescription_t*, int ) {}
void					     CServerGameDLL::SaveGlobalState( CSaveRestoreData* ) {}
void					     CServerGameDLL::RestoreGlobalState( CSaveRestoreData* ) {}
int					     CServerGameDLL::CreateEntityTransitionList( CSaveRestoreData*, int ) { return 0; }
void					     CServerGameDLL::BuildAdjacentMapList( ) {}
void					     CServerGameDLL::PreSave( CSaveRestoreData* ) {}
void					     CServerGameDLL::Save( CSaveRestoreData* ) {}
void					     CServerGameDLL::GetSaveComment( char* comment, int maxlength, float flMinutes, float flSeconds, bool bNoTime ) {}
void					     CServerGameDLL::WriteSaveHeaders( CSaveRestoreData* ) {}
void					     CServerGameDLL::ReadRestoreHeaders( CSaveRestoreData* ) {}
void					     CServerGameDLL::Restore( CSaveRestoreData*, bool ) {}
bool					     CServerGameDLL::IsRestoring( ) { return false; }
bool					     CServerGameDLL::GetUserMessageInfo( int msg_type, char* name, int maxnamelength, int& size ) { return false; }
CStandardSendProxies*			     CServerGameDLL::GetStandardSendProxies( ) { return nullptr; }
void					     CServerGameDLL::PostInit( ) {}
void					     CServerGameDLL::Think( bool finalTick ) {}
void					     CServerGameDLL::OnQueryCvarValueFinished( edict_t* pPlayerEntity, const char* pCvarName, const char* pCvarValue ) {}
void					     CServerGameDLL::PreSaveGameLoaded( char const* pSaveName, bool bInGame ) {}
bool					     CServerGameDLL::ShouldHideServer( ) { return false; }
void					     CServerGameDLL::InvalidateMdlCache( ) {}
void					     CServerGameDLL::SetServerHibernation( bool bHibernating ) {}
void					     CServerGameDLL::GameServerSteamAPIActivated( ) {}
void					     CServerGameDLL::GameServerSteamAPIShutdown( ) {}
IServerGCLobby*				     CServerGameDLL::GetServerGCLobby( ) { return nullptr; }
const char*				     CServerGameDLL::GetServerBrowserMapOverride( ) { return nullptr; }
const char*				     CServerGameDLL::GetServerBrowserGameData( ) { return nullptr; }
void					     CServerGameDLL::Status( void ( *print )( const char* fmt, ... ) ) {}
void					     CServerGameDLL::PrepareLevelResources( char* pszMapName, size_t nMapNameSize, char* pszMapFile, size_t nMapFileSize ) {}
IServerGameDLL::ePrepareLevelResourcesResult CServerGameDLL::AsyncPrepareLevelResources( char* pszMapName, size_t nMapNameSize, char* pszMapFile, size_t nMapFileSize, float* flProgress ) { return { }; }
IServerGameDLL::eCanProvideLevelResult	     CServerGameDLL::CanProvideLevel( char* pMapName, int nMapNameMax ) { return { }; }
bool					     CServerGameDLL::IsManualMapChangeOkay( const char** pszReason ) { return false; }
void					     CServerGameDLL::LevelInit_ParseAllEntities( const char* pMapEntities ) {}
void					     CServerGameDLL::LoadMessageOfTheDay( ) {}
void					     CServerGameDLL::LoadSpecificMOTDMsg( const ConVar& convar, const char* pszStringName ) {}

void CServerGameTags::GetTaggedConVarList( KeyValues* pCvarTagList ) {}

class CServerGameEnts : public IServerGameEnts
{
public:
	void		     CheckTransmit( const unsigned short* pEdictIndices, int nEdicts ) override {}
	virtual void	     SetDebugEdictBase( edict_t* base ) {}
	virtual void	     MarkEntitiesAsTouching( edict_t* e1, edict_t* e2 ) {}
	virtual void	     FreeContainingEntity( edict_t* ) {}
	virtual edict_t*     BaseEntityToEdict( CBaseEntity* pEnt ) { return nullptr; }
	virtual CBaseEntity* EdictToBaseEntity( edict_t* pEdict ) { return nullptr; }
	virtual void	     CheckTransmit( CCheckTransmitInfo* pInfo, const unsigned short* pEdictIndices, int nEdicts ) {}
};
EXPOSE_SINGLE_INTERFACE( CServerGameEnts, IServerGameEnts, INTERFACEVERSION_SERVERGAMEENTS );

void	      CServerGameClients::ClientDisconnect( edict_t* pEntity ) {}
void	      CServerGameClients::ClientPutInServer( edict_t* pEntity, const char* playername ) {}
void	      CServerGameClients::ClientCommand( edict_t* pEntity, const CCommand& args ) {}
void	      CServerGameClients::ClientSettingsChanged( edict_t* pEntity ) {}
void	      CServerGameClients::ClientSetupVisibility( edict_t* pViewEntity, edict_t* pClient, unsigned char* pvs, int pvssize ) {}
void	      CServerGameClients::PostClientMessagesSent_DEPRECIATED( ) {}
void	      CServerGameClients::SetCommandClient( int index ) {}
CPlayerState* CServerGameClients::GetPlayerState( edict_t* player ) { return nullptr; }
void	      CServerGameClients::ClientEarPosition( edict_t* pEntity, Vector* pEarOrigin ) {}
void	      CServerGameClients::GetPlayerLimits( int& minplayers, int& maxplayers, int& defaultMaxPlayers ) const {}
int	      CServerGameClients::GetReplayDelay( edict_t* player, int& entity ) { return 0; }
void	      CServerGameClients::GetBugReportInfo( char* buf, int buflen ) {}
void	      CServerGameClients::NetworkIDValidated( const char* pszUserName, const char* pszNetworkID ) {}
void	      CServerGameClients::ClientCommandKeyValues( edict_t* pEntity, KeyValues* pKeyValues ) {}
void	      CServerGameClients::ClientSpawned( edict_t* pPlayer ) {}
void CServerGameClients::ClientActive( edict_t* pEntity, bool bLoadGame ) {}
bool CServerGameClients::ClientConnect( edict_t* pEntity, char const* pszName, char const* pszAddress, char* reject, int maxrejectlen ) { return true; }


CServerGameClients g_ServerGameClients;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR(CServerGameClients, IServerGameClients, INTERFACEVERSION_SERVERGAMECLIENTS, g_ServerGameClients );

