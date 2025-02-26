//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: steam state machine that handles authenticating steam users
//
//=============================================================================//

#ifndef STEAMUAUTHSERVER_H
#define STEAMUAUTHSERVER_H
#ifdef _WIN32
	#pragma once
#endif

#include "baseclient.h"
#include "netadr.h"
#include "utlstring.h"
#include "utlvector.h"

#include "steam/steam_gameserver.h"

class CSteamGameServerAPIContext
{
public:
	CSteamGameServerAPIContext( );
	void Clear( );

	bool Init( );

	ISteamGameServer      *SteamGameServer( ) { return m_pSteamGameServer; }
	ISteamUtils	      *SteamGameServerUtils( ) { return m_pSteamGameServerUtils; }
	ISteamNetworking      *SteamGameServerNetworking( ) { return m_pSteamGameServerNetworking; }
	ISteamGameServerStats *SteamGameServerStats( ) { return m_pSteamGameServerStats; }
	ISteamHTTP	      *SteamHTTP( ) { return m_pSteamHTTP; }
	ISteamInventory	      *SteamInventory( ) { return m_pSteamInventory; }
	ISteamUGC	      *SteamUGC( ) { return m_pSteamUGC; }

private:
	ISteamGameServer      *m_pSteamGameServer;
	ISteamUtils	      *m_pSteamGameServerUtils;
	ISteamNetworking      *m_pSteamGameServerNetworking;
	ISteamGameServerStats *m_pSteamGameServerStats;
	ISteamHTTP	      *m_pSteamHTTP;
	ISteamInventory	      *m_pSteamInventory;
	ISteamUGC	      *m_pSteamUGC;
};

inline CSteamGameServerAPIContext::CSteamGameServerAPIContext( ) { Clear( ); }

inline void CSteamGameServerAPIContext::Clear( )
{
	m_pSteamGameServer	     = NULL;
	m_pSteamGameServerUtils	     = NULL;
	m_pSteamGameServerNetworking = NULL;
	m_pSteamGameServerStats	     = NULL;
	m_pSteamHTTP		     = NULL;
	m_pSteamInventory	     = NULL;
	m_pSteamUGC		     = NULL;
}

S_API ISteamClient *g_pSteamClientGameServer;
// This function must be inlined so the module using steam_api.dll gets the version names they want.
inline bool CSteamGameServerAPIContext::Init( )
{
	if ( !g_pSteamClientGameServer ) return false;

	HSteamUser hSteamUser = SteamGameServer_GetHSteamUser( );
	HSteamPipe hSteamPipe = SteamGameServer_GetHSteamPipe( );

	m_pSteamGameServer = g_pSteamClientGameServer->GetISteamGameServer( hSteamUser, hSteamPipe, STEAMGAMESERVER_INTERFACE_VERSION );
	if ( !m_pSteamGameServer ) return false;

	m_pSteamGameServerUtils = g_pSteamClientGameServer->GetISteamUtils( hSteamPipe, STEAMUTILS_INTERFACE_VERSION );
	if ( !m_pSteamGameServerUtils ) return false;

	m_pSteamGameServerNetworking = g_pSteamClientGameServer->GetISteamNetworking( hSteamUser, hSteamPipe, STEAMNETWORKING_INTERFACE_VERSION );
	if ( !m_pSteamGameServerNetworking ) return false;

	m_pSteamGameServerStats = g_pSteamClientGameServer->GetISteamGameServerStats( hSteamUser, hSteamPipe, STEAMGAMESERVERSTATS_INTERFACE_VERSION );
	if ( !m_pSteamGameServerStats ) return false;

	m_pSteamHTTP = g_pSteamClientGameServer->GetISteamHTTP( hSteamUser, hSteamPipe, STEAMHTTP_INTERFACE_VERSION );
	if ( !m_pSteamHTTP ) return false;

	m_pSteamInventory = g_pSteamClientGameServer->GetISteamInventory( hSteamUser, hSteamPipe, STEAMINVENTORY_INTERFACE_VERSION );
	if ( !m_pSteamInventory ) return false;

	m_pSteamUGC = g_pSteamClientGameServer->GetISteamUGC( hSteamUser, hSteamPipe, STEAMUGC_INTERFACE_VERSION );
	if ( !m_pSteamUGC ) return false;

	return true;
}

class CSteam3Server : public CSteamGameServerAPIContext
{
public:
	CSteam3Server( );
	~CSteam3Server( );
#if !defined( NO_STEAM )
	STEAM_GAMESERVER_CALLBACK( CSteam3Server, OnLogonSuccess, SteamServersConnected_t, m_CallbackLogonSuccess );
	STEAM_GAMESERVER_CALLBACK( CSteam3Server, OnLogonFailure, SteamServerConnectFailure_t, m_CallbackLogonFailure );
	STEAM_GAMESERVER_CALLBACK( CSteam3Server, OnLoggedOff, SteamServersDisconnected_t, m_CallbackLoggedOff );
	// game server callbacks
	STEAM_GAMESERVER_CALLBACK( CSteam3Server, OnGSPolicyResponse, GSPolicyResponse_t, m_CallbackGSPolicyResponse );

	STEAM_GAMESERVER_CALLBACK( CSteam3Server, OnValidateAuthTicketResponse, ValidateAuthTicketResponse_t, m_CallbackValidateAuthTicketResponse );
	STEAM_GAMESERVER_CALLBACK( CSteam3Server, OnComputeNewPlayerCompatibilityResponse, ComputeNewPlayerCompatibilityResult_t, m_CallbackPlayerCompatibilityResponse );

#endif

	// CSteam3 stuff
	enum EServerType
	{
		eServerTypeNormal,
		// Don't register a game port, use hltv system's port as query port
		eServerTypeTVRelay
	};
	void Activate( EServerType serverType );
	void NotifyOfLevelChange( );
	void NotifyOfServerNameChange( );
	void SendUpdatedServerDetails( );
	void Shutdown( );

	bool NotifyClientConnect( CBaseClient *client, uint32 unUserID, netadr_t &adr, const void *pvCookie, uint32 ucbCookie );
	bool NotifyLocalClientConnect( CBaseClient *client );	 // Used for local player on listen server and bots.
	void NotifyClientDisconnect( CBaseClient *client );

	void RunFrame( );

	bool		BSecure( ) { return SteamGameServer( ) && SteamGameServer( )->BSecure( ); }
	bool		BIsActive( ) { return SteamGameServer( ) && ( m_eServerMode >= eServerModeNoAuthentication ); }
	bool		BLanOnly( ) const { return m_eServerMode == eServerModeNoAuthentication; }
	bool		BWantsSecure( ) { return m_eServerMode == eServerModeAuthenticationAndSecure; }
	bool		BLoggedOn( ) { return SteamGameServer( ) && SteamGameServer( )->BLoggedOn( ); }
	bool		CompareUserID( const USERID_t &id1, const USERID_t &id2 );
	const CSteamID &GetGSSteamID( );

	uint16 GetQueryPort( ) const { return m_QueryPort; }

	// Fetch public IP.  Might return 0 if we don't know
	uint32 GetPublicIP( ) { return SteamGameServer( ) ? SteamGameServer( )->GetPublicIP( ).m_unIPv4 : 0; }

	bool IsMasterServerUpdaterSharingGameSocket( );

	/// Select Steam account name / password to use
	void SetAccount( const char *pszToken ) { m_sAccountToken = pszToken; }
	void UpdateGroupSteamID( bool bForce );

	/// What account name was selected?
	const char *GetAccountToken( ) const { return m_sAccountToken.String( ); }

private:
	bool	     CheckForDuplicateSteamID( const CBaseClient *client );
	CBaseClient *ClientFindFromSteamID( CSteamID &steamIDFind );
	void	     OnValidateAuthTicketResponseHelper( CBaseClient *cl, EAuthSessionResponse eAuthSessionResponse );
	EServerMode  GetCurrentServerMode( );

	EServerMode m_eServerMode;
	EServerType m_eServerType;

	bool	 m_bMasterServerUpdaterSharingGameSocket;
	bool	 m_bLogOnFinished;
	bool	 m_bLoggedOn;
	bool	 m_bLogOnResult;	 // if true, show logon result
	bool	 m_bHasActivePlayers;	 // player stats updates are only sent if active players are available
	CSteamID m_SteamIDGS;
	CSteamID m_steamIDLanOnly;
	bool	 m_bActive;
	bool	 m_bWantsSecure;
	bool	 m_bInitialized;
	bool	 m_bWantsPersistentAccountLogon;

					 // The port that we are listening for queries on.
	uint32 m_unIP;
	uint16 m_usPort;
	uint16 m_QueryPort;

	CUtlString m_sAccountToken;

	CSteamID m_SteamIDGroupForBlocking;
};

// singleton accessor
CSteam3Server &Steam3Server( );

#endif
