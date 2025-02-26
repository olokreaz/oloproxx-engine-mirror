//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: steam state machine that handles authenticating steam users
//
//=============================================================================//

#ifndef CL_STEAMUAUTH_H
#define CL_STEAMUAUTH_H
#ifdef _WIN32
	#pragma once
#endif

#include "baseclient.h"
#include "netadr.h"
#include "utlvector.h"
#define VERSION_SAFE_STEAM_API_INTERFACES
#include "steam/steam_api.h"

class CSteamAPIContext
{
public:
	CSteamAPIContext( );
	void Clear( );

	bool Init( );

	ISteamUser		 *SteamUser( ) { return m_pSteamUser; }
	ISteamFriends		 *SteamFriends( ) { return m_pSteamFriends; }
	ISteamUtils		 *SteamUtils( ) { return m_pSteamUtils; }
	ISteamMatchmaking	 *SteamMatchmaking( ) { return m_pSteamMatchmaking; }
	ISteamUserStats		 *SteamUserStats( ) { return m_pSteamUserStats; }
	ISteamApps		 *SteamApps( ) { return m_pSteamApps; }
	ISteamMatchmakingServers *SteamMatchmakingServers( ) { return m_pSteamMatchmakingServers; }
	ISteamNetworking	 *SteamNetworking( ) { return m_pSteamNetworking; }
	ISteamRemoteStorage	 *SteamRemoteStorage( ) { return m_pSteamRemoteStorage; }
	ISteamScreenshots	 *SteamScreenshots( ) { return m_pSteamScreenshots; }
	ISteamHTTP		 *SteamHTTP( ) { return m_pSteamHTTP; }
	// ISteamUnifiedMessages	 *SteamUnifiedMessages( ) { return m_pSteamUnifiedMessages; }
	ISteamController *SteamController( ) { return m_pController; }
	ISteamUGC	 *SteamUGC( ) { return m_pSteamUGC; }
	// ISteamAppList		 *SteamAppList( ) { return m_pSteamAppList; }
	ISteamMusic	  *SteamMusic( ) { return m_pSteamMusic; }
	ISteamMusicRemote *SteamMusicRemote( ) { return m_pSteamMusicRemote; }
	ISteamHTMLSurface *SteamHTMLSurface( ) { return m_pSteamHTMLSurface; }
	ISteamInventory	  *SteamInventory( ) { return m_pSteamInventory; }
	ISteamVideo	  *SteamVideo( ) { return m_pSteamVideo; }
#ifdef _PS3
	ISteamPS3OverlayRender *SteamPS3OverlayRender( ) { return m_pSteamPS3OverlayRender; }
#endif

private:
	ISteamUser		 *m_pSteamUser;
	ISteamFriends		 *m_pSteamFriends;
	ISteamUtils		 *m_pSteamUtils;
	ISteamMatchmaking	 *m_pSteamMatchmaking;
	ISteamUserStats		 *m_pSteamUserStats;
	ISteamApps		 *m_pSteamApps;
	ISteamMatchmakingServers *m_pSteamMatchmakingServers;
	ISteamNetworking	 *m_pSteamNetworking;
	ISteamRemoteStorage	 *m_pSteamRemoteStorage;
	ISteamScreenshots	 *m_pSteamScreenshots;
	ISteamHTTP		 *m_pSteamHTTP;
	// ISteamUnifiedMessages	 *m_pSteamUnifiedMessages;
	ISteamController *m_pController;
	ISteamUGC	 *m_pSteamUGC;
	// ISteamAppList		 *m_pSteamAppList;
	ISteamMusic	  *m_pSteamMusic;
	ISteamMusicRemote *m_pSteamMusicRemote;
	ISteamHTMLSurface *m_pSteamHTMLSurface;
	ISteamInventory	  *m_pSteamInventory;
	ISteamVideo	  *m_pSteamVideo;
#ifdef _PS3
	ISteamPS3OverlayRender *m_pSteamPS3OverlayRender;
#endif
};

inline CSteamAPIContext::CSteamAPIContext( ) { Clear( ); }

inline void CSteamAPIContext::Clear( )
{
	m_pSteamUser		   = NULL;
	m_pSteamFriends		   = NULL;
	m_pSteamUtils		   = NULL;
	m_pSteamMatchmaking	   = NULL;
	m_pSteamUserStats	   = NULL;
	m_pSteamApps		   = NULL;
	m_pSteamMatchmakingServers = NULL;
	m_pSteamNetworking	   = NULL;
	m_pSteamRemoteStorage	   = NULL;
	m_pSteamHTTP		   = NULL;
	m_pSteamScreenshots	   = NULL;
	m_pSteamMusic		   = NULL;
	// m_pSteamUnifiedMessages	   = NULL;
	m_pController = NULL;
	m_pSteamUGC   = NULL;
	// m_pSteamAppList		   = NULL;
	m_pSteamMusic	    = NULL;
	m_pSteamMusicRemote = NULL;
	m_pSteamHTMLSurface = NULL;
	m_pSteamInventory   = NULL;
#ifdef _PS3
	m_pSteamPS3OverlayRender = NULL;
#endif
}

// This function must be inlined so the module using steam_api.dll gets the version names they want.
inline bool CSteamAPIContext::Init( )
{
	if ( !SteamClient( ) ) return false;

	HSteamUser hSteamUser = SteamAPI_GetHSteamUser( );
	HSteamPipe hSteamPipe = SteamAPI_GetHSteamPipe( );

	m_pSteamUser = SteamClient( )->GetISteamUser( hSteamUser, hSteamPipe, STEAMUSER_INTERFACE_VERSION );
	if ( !m_pSteamUser ) return false;

	m_pSteamFriends = SteamClient( )->GetISteamFriends( hSteamUser, hSteamPipe, STEAMFRIENDS_INTERFACE_VERSION );
	if ( !m_pSteamFriends ) return false;

	m_pSteamUtils = SteamClient( )->GetISteamUtils( hSteamPipe, STEAMUTILS_INTERFACE_VERSION );
	if ( !m_pSteamUtils ) return false;

	m_pSteamMatchmaking = SteamClient( )->GetISteamMatchmaking( hSteamUser, hSteamPipe, STEAMMATCHMAKING_INTERFACE_VERSION );
	if ( !m_pSteamMatchmaking ) return false;

	m_pSteamMatchmakingServers = SteamClient( )->GetISteamMatchmakingServers( hSteamUser, hSteamPipe, STEAMMATCHMAKINGSERVERS_INTERFACE_VERSION );
	if ( !m_pSteamMatchmakingServers ) return false;

	m_pSteamUserStats = SteamClient( )->GetISteamUserStats( hSteamUser, hSteamPipe, STEAMUSERSTATS_INTERFACE_VERSION );
	if ( !m_pSteamUserStats ) return false;

	m_pSteamApps = SteamClient( )->GetISteamApps( hSteamUser, hSteamPipe, STEAMAPPS_INTERFACE_VERSION );
	if ( !m_pSteamApps ) return false;

	m_pSteamNetworking = SteamClient( )->GetISteamNetworking( hSteamUser, hSteamPipe, STEAMNETWORKING_INTERFACE_VERSION );
	if ( !m_pSteamNetworking ) return false;

	m_pSteamRemoteStorage = SteamClient( )->GetISteamRemoteStorage( hSteamUser, hSteamPipe, STEAMREMOTESTORAGE_INTERFACE_VERSION );
	if ( !m_pSteamRemoteStorage ) return false;

	m_pSteamScreenshots = SteamClient( )->GetISteamScreenshots( hSteamUser, hSteamPipe, STEAMSCREENSHOTS_INTERFACE_VERSION );
	if ( !m_pSteamScreenshots ) return false;

	m_pSteamHTTP = SteamClient( )->GetISteamHTTP( hSteamUser, hSteamPipe, STEAMHTTP_INTERFACE_VERSION );
	if ( !m_pSteamHTTP ) return false;

	// m_pSteamUnifiedMessages = SteamClient()->GetISteamUnifiedMessages( hSteamUser, hSteamPipe, STEAMUNIFIEDMESSAGES_INTERFACE_VERSION );
	// if ( !m_pSteamUnifiedMessages )
	// 	return false;

	m_pController = SteamClient( )->GetISteamController( hSteamUser, hSteamPipe, STEAMCONTROLLER_INTERFACE_VERSION );
	if ( !m_pController ) return false;

	m_pSteamUGC = SteamClient( )->GetISteamUGC( hSteamUser, hSteamPipe, STEAMUGC_INTERFACE_VERSION );
	if ( !m_pSteamUGC ) return false;

	// m_pSteamAppList = SteamClient()->GetISteamAppList( hSteamUser, hSteamPipe, STEAMAPPLIST_INTERFACE_VERSION );
	// if ( !m_pSteamAppList )
	// 	return false;

	m_pSteamMusic = SteamClient( )->GetISteamMusic( hSteamUser, hSteamPipe, STEAMMUSIC_INTERFACE_VERSION );
	if ( !m_pSteamMusic ) return false;

	m_pSteamMusicRemote = SteamClient( )->GetISteamMusicRemote( hSteamUser, hSteamPipe, STEAMMUSICREMOTE_INTERFACE_VERSION );
	if ( !m_pSteamMusicRemote ) return false;

	m_pSteamHTMLSurface = SteamClient( )->GetISteamHTMLSurface( hSteamUser, hSteamPipe, STEAMHTMLSURFACE_INTERFACE_VERSION );
	if ( !m_pSteamHTMLSurface ) return false;

	m_pSteamInventory = SteamClient( )->GetISteamInventory( hSteamUser, hSteamPipe, STEAMINVENTORY_INTERFACE_VERSION );
	if ( !m_pSteamInventory ) return false;

	m_pSteamVideo = SteamClient( )->GetISteamVideo( hSteamUser, hSteamPipe, STEAMVIDEO_INTERFACE_VERSION );
	if ( !m_pSteamVideo ) return false;

#ifdef _PS3
	m_pSteamPS3OverlayRender = SteamClient( )->GetISteamPS3OverlayRender( );
#endif

	return true;
}

class CSteam3Client : public CSteamAPIContext
{
public:
	CSteam3Client( );
	~CSteam3Client( );

	void Activate( );
	void Shutdown( );

	void GetAuthSessionTicket( void *pTicket, int cbMaxTicket, uint32 *pcbTicket, uint32 unIP, uint16 usPort, uint64 unGSSteamID, bool bSecure );
	void CancelAuthTicket( );

	bool BGSSecure( ) { return m_bGSSecure; }
	void RunFrame( );
#if !defined( NO_STEAM )
	STEAM_CALLBACK( CSteam3Client, OnClientGameServerDeny, ClientGameServerDeny_t, m_CallbackClientGameServerDeny );
	STEAM_CALLBACK( CSteam3Client, OnGameServerChangeRequested, GameServerChangeRequested_t, m_CallbackGameServerChangeRequested );
	STEAM_CALLBACK( CSteam3Client, OnGameOverlayActivated, GameOverlayActivated_t, m_CallbackGameOverlayActivated );
	STEAM_CALLBACK( CSteam3Client, OnPersonaUpdated, PersonaStateChange_t, m_CallbackPersonaStateChanged );
	STEAM_CALLBACK( CSteam3Client, OnLowBattery, LowBatteryPower_t, m_CallbackLowBattery );
#endif

private:
	//
	// Cached data for active ticket, if any
	//
	HAuthTicket   m_hAuthTicket;
	uint32	      m_unIP;
	uint16	      m_usPort;
	bool	      m_bActive;
	bool	      m_bGSSecure;
	CSteamID      m_steamIDGS;
	uint32	      m_nTicketSize;
	unsigned char m_arbTicketData[ 1024 ];
};

// singleton accessor
CSteam3Client &Steam3Client( );

#endif	  // CL_STEAMUAUTH_H
