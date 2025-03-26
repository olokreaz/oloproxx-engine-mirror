//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//

#ifndef BASECLIENTSTATE_H
#define BASECLIENTSTATE_H
#ifdef _WIN32
	#pragma once
#endif

// #include <inetmsghandler.h>
#include "common.h"
#include <cdll_int.h>
#include <client_class.h>
#include <netadr.h>
#include <protocol.h>
// #include "clockdriftmgr.h"
#include "convar.h"

#include <stdexcept>
// #include "cl_bounded_cvars.h"

#include <tracy/Tracy.hpp>

// Only send this many requests before timing out.
#define CL_CONNECTION_RETRIES 4

// Mininum time gap (in seconds) before a subsequent connection request is sent.
#define CL_MIN_RESEND_TIME 1.5f
// Max time.  The cvar cl_resend is bounded by these.
#define CL_MAX_RESEND_TIME 20.0f

// In release, send commands at least this many times per second
#define MIN_CMD_RATE 10.0f
#define MAX_CMD_RATE 100.0f

extern ConVar cl_name;

// This represents a server's
class C_ServerClassInfo
{
public:
	C_ServerClassInfo( );
	~C_ServerClassInfo( );

public:
	ClientClass *m_pClientClass;
	char	    *m_ClassName;
	char	    *m_DatatableName;

	// This is an index into the network string table (cl.GetInstanceBaselineTable()).
	int m_InstanceBaselineIndex;	// INVALID_STRING_INDEX if not initialized yet.
};

#define EndGameAssertMsg( assertion, msg )                                                                                                                                                                                                               \
	if ( !( assertion ) ) Host_EndGame msg

class CNetworkStringTableContainer;
class PackedEntity;
class INetworkStringTable;
class CEntityReadInfo;

abstract_class CBaseClientState /*: public INetChannelHandler, public IConnectionlessPacketHandler, public IServerMessageHandler*/
{

public:
	CBaseClientState( );
	virtual ~CBaseClientState( );

public:				// IConnectionlessPacketHandler interface:
	virtual bool ProcessConnectionlessPacket( struct netpacket_s * packet );

public:				// INetMsgHandler interface:
	virtual void ConnectionStart( /*INetChannel *chan*/ );
	virtual void ConnectionClosing( const char *reason );
	virtual void ConnectionCrashed( const char *reason );

	virtual void PacketStart( int incoming_sequence, int outgoing_acknowledged ) {};
	virtual void PacketEnd( void ) {};

	virtual void FileReceived( const char *fileName, unsigned int transferID );
	virtual void FileRequested( const char *fileName, unsigned int transferID );
	virtual void FileDenied( const char *fileName, unsigned int transferID );
	virtual void FileSent( const char *fileName, unsigned int transferID );

public:	   // IServerMessageHandlers
	//
	// PROCESS_NET_MESSAGE( Tick );
	// PROCESS_NET_MESSAGE( StringCmd );
	// PROCESS_NET_MESSAGE( SetConVar );
	// PROCESS_NET_MESSAGE( SignonState );
	//
	// PROCESS_SVC_MESSAGE( Print );
	// PROCESS_SVC_MESSAGE( ServerInfo );
	// PROCESS_SVC_MESSAGE( SendTable );
	// PROCESS_SVC_MESSAGE( ClassInfo );
	// PROCESS_SVC_MESSAGE( SetPause );
	// PROCESS_SVC_MESSAGE( CreateStringTable );
	// PROCESS_SVC_MESSAGE( UpdateStringTable );
	// PROCESS_SVC_MESSAGE( SetView );
	// PROCESS_SVC_MESSAGE( PacketEntities );
	// PROCESS_SVC_MESSAGE( Menu );
	// PROCESS_SVC_MESSAGE( GameEventList );
	// PROCESS_SVC_MESSAGE( GetCvarValue );
	// PROCESS_SVC_MESSAGE( CmdKeyValues );
	// PROCESS_SVC_MESSAGE( SetPauseTimed );

	// Returns dem file protocol version, or, if not playing a demo, just returns PROTOCOL_VERSION
	virtual int GetDemoProtocolVersion( ) const;

public:
	inline bool	    IsActive( void ) const { return m_nSignonState == SIGNONSTATE_FULL; };
	inline bool	    IsConnected( void ) const { return m_nSignonState >= SIGNONSTATE_CONNECTED; };
	virtual void	    Clear( void );
	virtual void	    FullConnect( netadr_t & adr );			     // a connection was established
	virtual void	    Connect( const char *adr, const char *pszSourceTag );    // start a connection challenge
	virtual bool	    SetSignonState( int state, int count );
	virtual void	    Disconnect( const char *pszReason, bool bShowMainMenu );
	virtual void	    SendConnectPacket( int challengeNr, int authProtocol, uint64 unGSSteamID, bool bGSSecure );
	virtual const char *GetCDKeyHash( ) { return "123"; }
	virtual void	    RunFrame( void );
	virtual void	    CheckForResend( void );
	virtual void	    InstallStringTableCallback( char const *tableName ) {}
	virtual bool	    HookClientStringTable( char const *tableName ) { return false; }
	virtual bool	    LinkClasses( void );
	virtual int	    GetConnectionRetryNumber( ) const { return CL_CONNECTION_RETRIES; }
	virtual const char *GetClientName( )
	{
		/*return cl_name.GetString( );*/
		return "";
	}

	static ClientClass *FindClientClass( const char *pClassName );

	// CClockDriftMgr &GetClockDriftMgr( );

	int GetClientTickCount( ) const;
	// Get the client tick count.
	void SetClientTickCount( int tick );

	int  GetServerTickCount( ) const;
	void SetServerTickCount( int tick );

	void SetClientAndServerTickCount( int tick );

	INetworkStringTable *GetStringTable( const char *name ) const;

	PackedEntity *GetEntityBaseline( int iBaseline, int nEntityIndex );
	void	      SetEntityBaseline( int iBaseline, ClientClass *pClientClass, int index, char *packedData, int length );
	void	      CopyEntityBaseline( int iFrom, int iTo );
	void	      FreeEntityBaselines( );
	bool	      GetClassBaseline( int iClass, void const **pData, int *pDatalen );
	ClientClass  *GetClientClass( int i );

	void ForceFullUpdate( void );
	void SendStringCmd( const char *command );

	void ReadPacketEntities( CEntityReadInfo & u );

	virtual void ReadEnterPVS( CEntityReadInfo & u );
	virtual void ReadLeavePVS( CEntityReadInfo & u );
	virtual void ReadDeltaEnt( CEntityReadInfo & u );
	virtual void ReadPreserveEnt( CEntityReadInfo & u );
	virtual void ReadDeletions( CEntityReadInfo & u );

	bool IsClientConnectionViaMatchMaking( void );

	static bool ConnectMethodAllowsRedirects( void ) { return false; }

private:
	bool PrepareSteamConnectResponse( uint64 unGSSteamID, bool bGSSecure, const netadr_t &adr, bf_write &msg );

public:
	// Connection to server.
	int m_Socket;	 // network socket
	// INetChannel *m_NetChannel;	   // Our sequenced channel to the remote server.
	unsigned int m_nChallengeNr;	   // connection challenge number
	double	     m_flConnectTime;	   // If gap of connect_time to net_time > 3000, then resend connect packet
	int	     m_nRetryNumber;	   // number of retry connection attemps
	char	     m_szRetryAddress[ MAX_OSPATH ];
	CUtlString   m_sRetrySourceTag;	   // string that describes why we decided to connect to this server (empty for command line, "serverbrowser", "quickplay", etc)
	int	     m_retryChallenge;	   // challenge we sent to the server
	int	     m_nSignonState;	   // see SIGNONSTATE_* definitions
	double	     m_flNextCmdTime;	   // When can we send the next command packet?
	int	     m_nServerCount;	   // server identification for prespawns, must match the svs.spawncount which
					   // is incremented on server spawning.  This supercedes svs.spawn_issued, in that
					   // we can now spend a fair amount of time sitting connected to the server
					   // but downloading models, sounds, etc.  So much time that it is possible that the
					   // server might change levels again and, if so, we need to know that.
	uint64 m_ulGameServerSteamID;	   // Steam ID of the game server we are trying to connect to, or are connected to.  Zero if unknown
	int    m_nCurrentSequence;	   // this is the sequence number of the current incoming packet

	// CClockDriftMgr m_ClockDriftMgr;

	int   m_nDeltaTick;					//	last valid received snapshot (server) tick
	bool  m_bPaused;					// send over by server
	float m_flPausedExpireTime;
	int   m_nViewEntity;					// cl_entitites[cl.viewentity] == player point of view

	int m_nPlayerSlot;					// own player entity index-1. skips world. Add 1 to get cl_entitites index;

	char m_szLevelFileName[ 128 ];				// for display on solo scoreboard
	char m_szLevelBaseName[ 128 ];				// removes maps/ and .bsp extension

	int m_nMaxClients;					// max clients on server

	PackedEntity *m_pEntityBaselines[ 2 ][ MAX_EDICTS ];	// storing entity baselines

	// This stuff manages the receiving of data tables and instantiating of client versions
	// of server-side classes.
	C_ServerClassInfo *m_pServerClasses;
	int		   m_nServerClasses;
	int		   m_nServerClassBits;
	char		   m_szEncrytionKey[ STEAM_KEYSIZE ];
	unsigned int	   m_iEncryptionKeySize;

	CNetworkStringTableContainer *m_StringTableContainer;

	bool m_bRestrictServerCommands;	   // If true, then the server is only allowed to execute commands marked with FCVAR_SERVER_CAN_EXECUTE on the client.
	bool m_bRestrictClientCommands;	   // If true, then IVEngineClient::ClientCmd is only allowed to execute commands marked with FCVAR_CLIENTCMD_CAN_EXECUTE on the client.
};

inline CBaseClientState::CBaseClientState( )
{
	m_Socket	       = /*NS_CLIENT*/ 0;
	m_pServerClasses       = NULL;
	m_StringTableContainer = NULL;
	// m_NetChannel = NULL;
	m_nSignonState		  = SIGNONSTATE_NONE;
	m_nChallengeNr		  = 0;
	m_flConnectTime		  = 0;
	m_nRetryNumber		  = 0;
	m_szRetryAddress[ 0 ]	  = 0;
	m_ulGameServerSteamID	  = 0;
	m_retryChallenge	  = 0;
	m_bRestrictServerCommands = true;
	m_bRestrictClientCommands = true;
	m_nServerCount		  = 0;
	m_nCurrentSequence	  = 0;
	m_nDeltaTick		  = 0;
	m_bPaused		  = 0;
	m_flPausedExpireTime	  = -1.f;
	m_nViewEntity		  = 0;
	m_nPlayerSlot		  = 0;
	m_szLevelFileName[ 0 ]	  = 0;
	m_szLevelBaseName[ 0 ]	  = 0;
	m_nMaxClients		  = 0;
	Q_memset( m_pEntityBaselines, 0, sizeof( m_pEntityBaselines ) );
	m_nServerClasses      = 0;
	m_nServerClassBits    = 0;
	m_szEncrytionKey[ 0 ] = 0;
}
inline CBaseClientState::~CBaseClientState( )
{
	//
}

inline bool CBaseClientState::ProcessConnectionlessPacket( struct netpacket_s *packet ) { throw std::logic_error( "Not implemented" ); }
inline void CBaseClientState::ConnectionStart( ) { throw std::logic_error( "Not implemented" ); }
inline void CBaseClientState::ConnectionClosing( const char *reason ) { throw std::logic_error( "Not implemented" ); }
inline void CBaseClientState::ConnectionCrashed( const char *reason ) { throw std::logic_error( "Not implemented" ); }
inline void CBaseClientState::FileReceived( const char *fileName, unsigned int transferID ) { throw std::logic_error( "Not implemented" ); }
inline void CBaseClientState::FileRequested( const char *fileName, unsigned int transferID ) { throw std::logic_error( "Not implemented" ); }
inline void CBaseClientState::FileDenied( const char *fileName, unsigned int transferID ) { throw std::logic_error( "Not implemented" ); }
inline void CBaseClientState::FileSent( const char *fileName, unsigned int transferID ) { throw std::logic_error( "Not implemented" ); }
inline int  CBaseClientState::GetDemoProtocolVersion( ) const { throw std::logic_error( "Not implemented" ); }
inline void CBaseClientState::Clear( ) { throw std::logic_error( "Not implemented" ); }
inline void CBaseClientState::FullConnect( netadr_t &adr ) { throw std::logic_error( "Not implemented" ); }
inline void CBaseClientState::Connect( const char *adr, const char *pszSourceTag ) { throw std::logic_error( "Not implemented" ); }
inline bool CBaseClientState::SetSignonState( int state, int count ) { throw std::logic_error( "Not implemented" ); }
inline void CBaseClientState::Disconnect( const char *pszReason, bool bShowMainMenu ) { throw std::logic_error( "Not implemented" ); }
inline void CBaseClientState::SendConnectPacket( int challengeNr, int authProtocol, uint64 unGSSteamID, bool bGSSecure ) { throw std::logic_error( "Not implemented" ); }
inline void CBaseClientState::RunFrame( )
{
	ZoneScopedN( "CBaseClientState::RunFrame" );
	// tmZone( TELEMETRY_LEVEL0, TMZF_NONE, "%s", __FUNCTION__ );

	if ( ( m_nSignonState > SIGNONSTATE_NEW ) /*&& m_NetChannel && g_GameEventManager.HasClientListenersChanged()*/ ) {
		// assemble a list of all events we listening to and tell the server
		// CLC_ListenEvents msg;
		// g_GameEventManager.WriteListenEventList( &msg );
		// m_NetChannel->SendNetMsg( msg );
	}

	if ( m_nSignonState == SIGNONSTATE_CHALLENGE ) CheckForResend( );
}
inline void		    CBaseClientState::CheckForResend( ) { throw std::logic_error( "Not implemented" ); }
inline bool		    CBaseClientState::LinkClasses( ) { throw std::logic_error( "Not implemented" ); }
inline ClientClass	   *CBaseClientState::FindClientClass( const char *pClassName ) { throw std::logic_error( "Not implemented" ); }
inline void		    CBaseClientState::SetServerTickCount( int tick ) { throw std::logic_error( "Not implemented" ); }
inline void		    CBaseClientState::SetClientAndServerTickCount( int tick ) { throw std::logic_error( "Not implemented" ); }
inline INetworkStringTable *CBaseClientState::GetStringTable( const char *name ) const { throw std::logic_error( "Not implemented" ); }
inline PackedEntity	   *CBaseClientState::GetEntityBaseline( int iBaseline, int nEntityIndex ) { throw std::logic_error( "Not implemented" ); }
inline void		    CBaseClientState::SetEntityBaseline( int iBaseline, ClientClass *pClientClass, int index, char *packedData, int length ) { throw std::logic_error( "Not implemented" ); }
inline void		    CBaseClientState::CopyEntityBaseline( int iFrom, int iTo ) { throw std::logic_error( "Not implemented" ); }
inline void		    CBaseClientState::FreeEntityBaselines( ) { throw std::logic_error( "Not implemented" ); }
inline bool		    CBaseClientState::GetClassBaseline( int iClass, void const **pData, int *pDatalen ) { throw std::logic_error( "Not implemented" ); }
inline ClientClass	   *CBaseClientState::GetClientClass( int i ) { throw std::logic_error( "Not implemented" ); }
inline void		    CBaseClientState::SendStringCmd( const char *command ) { throw std::logic_error( "Not implemented" ); }
inline void		    CBaseClientState::ReadPacketEntities( CEntityReadInfo &u ) { throw std::logic_error( "Not implemented" ); }
inline void		    CBaseClientState::ReadEnterPVS( CEntityReadInfo &u ) { throw std::logic_error( "Not implemented" ); }
inline void		    CBaseClientState::ReadLeavePVS( CEntityReadInfo &u ) { throw std::logic_error( "Not implemented" ); }
inline void		    CBaseClientState::ReadDeltaEnt( CEntityReadInfo &u ) { throw std::logic_error( "Not implemented" ); }
inline void		    CBaseClientState::ReadPreserveEnt( CEntityReadInfo &u ) { throw std::logic_error( "Not implemented" ); }
inline void		    CBaseClientState::ReadDeletions( CEntityReadInfo &u ) { throw std::logic_error( "Not implemented" ); }
inline bool		    CBaseClientState::IsClientConnectionViaMatchMaking( ) { throw std::logic_error( "Not implemented" ); }
inline bool		    CBaseClientState::PrepareSteamConnectResponse( uint64 unGSSteamID, bool bGSSecure, const netadr_t &adr, bf_write &msg ) { throw std::logic_error( "Not implemented" ); }

inline int  CBaseClientState::GetClientTickCount( ) const { return 0; }
inline void CBaseClientState::SetClientTickCount( int tick ) { return; }
inline int  CBaseClientState::GetServerTickCount( ) const { return 0; }
inline void CBaseClientState::ForceFullUpdate( ) { throw std::logic_error( "Not implemented" ); }

// inline CClockDriftMgr &CBaseClientState::GetClockDriftMgr( ) { return m_ClockDriftMgr; }
//
// inline void CBaseClientState::SetClientTickCount( int tick ) { m_ClockDriftMgr.m_nClientTick = tick; }
//
// inline int CBaseClientState::GetClientTickCount( ) const { return m_ClockDriftMgr.m_nClientTick; }
//
// inline int CBaseClientState::GetServerTickCount( ) const { return m_ClockDriftMgr.m_nServerTick; }
//
// inline void CBaseClientState::SetServerTickCount( int tick ) { m_ClockDriftMgr.m_nServerTick = tick; }
//
// inline void CBaseClientState::SetClientAndServerTickCount( int tick ) { m_ClockDriftMgr.m_nServerTick = m_ClockDriftMgr.m_nClientTick = tick; }

#endif	  // BASECLIENTSTATE_H
