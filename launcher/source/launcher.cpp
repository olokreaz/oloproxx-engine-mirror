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
// Created by olokr on 06.02.2025.
//

#include "tier0/dbg.h"
#include "tier0/icommandline.h"
#include "tier0/vcrmode.h"
#include "tier3/tier3.h"

#include <appframework/appframework.h>

#include <direct.h>
#include <winlite.h>

#include <inputsystem/iinputsystem.h>
#include <stdexcept>

// #include "filesystem.h"
#include "ifilesystem.h"
#include "pmelib.h"
#include "reslistgenerator.h"
#include "tier1/tier1.h"
#include "tier2/tier2.h"

#include <engine_launcher_api.h>
// #include <appframework/ilaunchermgr.h>

#include <Windows.h>
#include <objbase.h>
#include <winsock2.h>

#define VERSION_SAFE_STEAM_API_INTERFACES
#include <filesystem/IQueuedLoader.h>
#include <steam/steam_api.h>
#include <vstdlib/iprocessutils.h>

#include "iconfig.h"

#include <engine_launcher_api.h>
#include <filesystem_init.h>

#include "vulkansystem/ivulkansystem.h"

#include <materialsystem/imaterialsystem.h>

#include <tracy/Tracy.hpp>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static IEngineAPI* g_pEngineAPI;

static char g_szBasedir[ MAX_PATH ];
static char g_szGamedir[ MAX_PATH ];

#ifdef _WIN32
	#pragma warning( disable : 4073 )
	#pragma init_seg( lib )
#endif

class CLeakDump
{
public:
	CLeakDump( ) {}
	~CLeakDump( ) { MemAlloc_DumpStats( ); }

} g_LeakDump;

class COloproxxAppSystemGroup : public CSteamAppSystemGroup
{
public:
	// Methods of IApplication
	virtual bool Create( );
	virtual bool PreInit( );
	virtual int  Main( );
	virtual void PostShutdown( );
	virtual void Destroy( );

private:
	const char* DetermineDefaultMod( );
	const char* DetermineDefaultGame( );
};

//-----------------------------------------------------------------------------
// Allow only one windowed source app to run at a time
//-----------------------------------------------------------------------------
#ifdef WIN32
HANDLE g_hMutex = NULL;
#elif defined( POSIX )
int  g_lockfd = -1;
char g_lockFilename[ MAX_PATH ];
#endif
bool g_MultiRun;
bool GrabSourceMutex( )
{
	if ( g_MultiRun )
		return true;

#ifdef WIN32
	if constexpr ( IsPC( ) )
	{
		// don't allow more than one instance to run
		g_hMutex = ::CreateMutex( NULL, FALSE, TEXT( "oloproxx_singleton_mutex" ) );

		unsigned int waitResult = ::WaitForSingleObject( g_hMutex, 0 );

		// Here, we have the mutex
		if ( waitResult == WAIT_OBJECT_0 || waitResult == WAIT_ABANDONED )
			return true;

		// couldn't get the mutex, we must be running another instance
		::CloseHandle( g_hMutex );

		return false;
	}
#elif defined( POSIX )

	// Under OSX use flock in /tmp/source_engine_<game>.lock, create the file if it doesn't exist
	const char* pchGameParam = CommandLine( )->ParmValue( "-game", DEFAULT_HL2_GAMEDIR );
	CRC32_t	    gameCRC;
	CRC32_Init( &gameCRC );
	CRC32_ProcessBuffer( &gameCRC, ( void* )pchGameParam, Q_strlen( pchGameParam ) );
	CRC32_Final( &gameCRC );

	#ifdef ANDROID
	return true;
	#elif defined( LINUX ) || defined( PLATFORM_BSD )
	/*
	 * Linux
	 */

	// Check TMPDIR environment variable for temp directory.
	char* tmpdir = getenv( "TMPDIR" );

	// If it's NULL, or it doesn't exist, or it isn't a directory, fallback to /tmp.
	struct stat buf;
	if ( !tmpdir || stat( tmpdir, &buf ) || !S_ISDIR( buf.st_mode ) )
		tmpdir = "/tmp";

	V_snprintf( g_lockFilename, sizeof( g_lockFilename ), "%s/source_engine_%u.lock", tmpdir, gameCRC );

	g_lockfd = open( g_lockFilename, O_WRONLY | O_CREAT, 0666 );
	if ( g_lockfd == -1 )
	{
		printf( "open(%s) failed\n", g_lockFilename );
		return false;
	}

	struct flock fl;
	fl.l_type   = F_WRLCK;
	fl.l_whence = SEEK_SET;
	fl.l_start  = 0;
	fl.l_len    = 1;

	if ( fcntl( g_lockfd, F_SETLK, &fl ) == -1 )
	{
		printf( "fcntl(%d) for %s failed\n", g_lockfd, g_lockFilename );
		return false;
	}

	return true;
	#else
	/*
	 * OSX
	 */
	V_snprintf( g_lockFilename, sizeof( g_lockFilename ), "/tmp/source_engine_%u.lock", gameCRC );

	g_lockfd = open( g_lockFilename, O_CREAT | O_WRONLY | O_EXLOCK | O_NONBLOCK | O_TRUNC, 0777 );
	if ( g_lockfd >= 0 )
	{
		// make sure we give full perms to the file, we only one instance per machine
		fchmod( g_lockfd, 0777 );

		// we leave the file open, under unix rules when we die we'll automatically close and remove the locks
		return true;
	}

	// We were unable to open the file, it should be because we are unable to retain a lock
	if ( errno != EWOULDBLOCK )
		fprintf( stderr, "unexpected error %d trying to exclusively lock %s\n", errno, g_lockFilename );

	return false;
	#endif	  // OSX

#endif		  // POSIX
	return true;
}

void ReleaseSourceMutex( )
{
	if ( g_MultiRun )
		return;

#ifdef WIN32
	if ( IsPC( ) && g_hMutex )
	{
		::ReleaseMutex( g_hMutex );
		::CloseHandle( g_hMutex );
		g_hMutex = NULL;
	}
#elif defined( POSIX )
	if ( g_lockfd != -1 )
	{
		close( g_lockfd );
		g_lockfd = -1;
		unlink( g_lockFilename );
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Return the game directory
// Output : char
//-----------------------------------------------------------------------------
char* GetGameDirectory( void ) { return g_szGamedir; }

void SetGameDirectory( const char* game ) { Q_strncpy( g_szGamedir, game, sizeof( g_szGamedir ) ); }

//-----------------------------------------------------------------------------
// Gets the executable name
//-----------------------------------------------------------------------------
bool GetExecutableName( char* out, int outSize )
{
#ifdef WIN32
	if ( !::GetModuleFileName( ( HINSTANCE )GetModuleHandle( NULL ), out, outSize ) )
		return false;
	return true;
#else
	return false;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Return the base directory
// Output : char
//-----------------------------------------------------------------------------
char* GetBaseDirectory( void )
{
#ifdef ANDROID
	return getenv( "VALVE_GAME_PATH" );
#else
	return g_szBasedir;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Determine the directory where this .exe is running from
//-----------------------------------------------------------------------------
void UTIL_ComputeBaseDir( )
{
	g_szBasedir[ 0 ] = 0;

	if ( IsX360( ) )
	{
		char const* pBaseDir = CommandLine( )->ParmValue( "-basedir" );
		if ( pBaseDir )
			strcpy( g_szBasedir, pBaseDir );
	}

	if ( !g_szBasedir[ 0 ] && GetExecutableName( g_szBasedir, sizeof( g_szBasedir ) ) )
	{
		char* pBuffer = strrchr( g_szBasedir, '\\' );
		if ( *pBuffer )
			*( pBuffer + 1 ) = '\0';

		int j = strlen( g_szBasedir );
		if ( j > 0 )
		{
			if ( ( g_szBasedir[ j - 1 ] == '\\' ) || ( g_szBasedir[ j - 1 ] == '/' ) )
				g_szBasedir[ j - 1 ] = 0;
		}
	}

	if constexpr ( IsPC( ) )
	{
		char const* pOverrideDir = CommandLine( )->CheckParm( "-basedir" );
		if ( pOverrideDir )
			strcpy( g_szBasedir, pOverrideDir );
	}

#ifdef WIN32
	Q_strlower( g_szBasedir );
#endif
	Q_FixSlashes( g_szBasedir );
}

BOOL WINAPI MyHandlerRoutine( DWORD dwCtrlType )
{
#if !defined( _X360 )
	TerminateProcess( GetCurrentProcess( ), 2 );
#endif
	return TRUE;
}

//-----------------------------------------------------------------------------
// Spew function!
//-----------------------------------------------------------------------------
SpewRetval_t LauncherDefaultSpewFunc( SpewType_t spewType, char const* pMsg )
{
#ifndef _CERT
	#ifdef WIN32
	OutputDebugStringA( pMsg );
	#else
	fprintf( stderr, "%s", pMsg );
	#endif

	switch ( spewType )
	{
		case SPEW_MESSAGE:
		case SPEW_LOG:	   return SPEW_CONTINUE;

		case SPEW_WARNING:
			if ( !stricmp( GetSpewOutputGroup( ), "init" ) )
			{
	#if defined( WIN32 ) || defined( USE_SDL )
				::MessageBox( NULL, pMsg, "Warning!", MB_OK | MB_SYSTEMMODAL | MB_ICONERROR );
	#endif
			}
			return SPEW_CONTINUE;

		case SPEW_ASSERT:
			if ( !ShouldUseNewAssertDialog( ) )
			{
	#if defined( WIN32 ) || defined( USE_SDL )
				::MessageBox( NULL, pMsg, "Assert!", MB_OK | MB_SYSTEMMODAL | MB_ICONERROR );
	#endif
			}
			return SPEW_DEBUGGER;

		case SPEW_ERROR:
		default:
	#if defined( WIN32 ) || defined( USE_SDL )
			::MessageBox( NULL, pMsg, "Error!", MB_OK | MB_SYSTEMMODAL | MB_ICONERROR );
	#endif
			_exit( 1 );
	}
#else
	if ( spewType != SPEW_ERROR )
		return SPEW_CONTINUE;
	_exit( 1 );
#endif
}

void TryToLoadSteamOverlayDLL( )
{
#if defined( WIN32 ) && !defined( _X360 )
	// First, check if the module is already loaded, perhaps because we were run from Steam directly
	HMODULE hMod = GetModuleHandle( "GameOverlayRenderer" DLL_EXT_STRING );
	if ( hMod )
		return;

	if ( 0 == GetEnvironmentVariableA( "SteamGameId", NULL, 0 ) )
	{
		// Initializing the Steam client API has the side effect of setting up the AppId
		// which is immediately queried in GameOverlayRenderer.dll's DllMain entry point
		if ( SteamAPI_InitSafe( ) )
		{
			const char* pchSteamInstallPath = SteamAPI_GetSteamInstallPath( );
			if ( pchSteamInstallPath )
			{
				char rgchSteamPath[ MAX_PATH ];
				V_ComposeFileName( pchSteamInstallPath, "GameOverlayRenderer" DLL_EXT_STRING, rgchSteamPath, Q_ARRAYSIZE( rgchSteamPath ) );
				// This could fail, but we can't fix it if it does so just ignore failures
				LoadLibrary( rgchSteamPath );
			}
			SteamAPI_Shutdown( );
		}
	}

#endif
}

DLL_EXPORT int LauncherMain( HINSTANCE* hInstance, HINSTANCE* hPrevInstance, char* lpCmdLine, int nCmdShow )
{
	TracyMessageL( "LauncherMain()" );

	CommandLine( )->CreateCmdLine( IsPC( ) ? VCRHook_GetCommandLine( ) : lpCmdLine );

	if ( CommandLine( )->FindParm( "--console" ) )
		SetupWin32ConsoleIO( );

	if ( Plat_IsInDebugSession( ) )
		Msg( "Laucnhed in debug.\n" );

	SetAppInstance( hInstance );

	SpewOutputFunc( LauncherDefaultSpewFunc );

	if ( !Plat_VerifyHardwareKey( ) )
		return -1;

	if ( !GrabSourceMutex( ) )
		Error( "Another instance of 'oloproxx' is already running. Shutting down..." );

	// Figure out the directory the executable is running from
	UTIL_ComputeBaseDir( );

	TryToLoadSteamOverlayDLL( );

	_chdir( GetBaseDirectory( ) );

	if constexpr ( IsPC( ) )
	{
		// initialize winsock
		WSAData wsaData;
		int	nError = ::WSAStartup( MAKEWORD( 2, 0 ), &wsaData );
		if ( nError )
			Msg( "Warning! Failed to start Winsock via WSAStartup = 0x%x.\n", nError );
	}

	COloproxxAppSystemGroup sourceSystems;
	CSteamApplication	steamApplication( &sourceSystems );
	auto			nRetVal = steamApplication.Run( );

	CONST_IF( IsPC( ) )
	{
		// shutdown winsock
		int nError = ::WSACleanup( );
		if ( nError )
			Warning( "Warning! Failed to complete WSACleanup = 0x%x.\n", nError );
	}
	return nRetVal;
}

bool COloproxxAppSystemGroup::Create( )
{
	IFileSystem* pFileSystem = ( IFileSystem* )FindSystem( FILESYSTEM_INTERFACE_VERSION );

	CoInitialize( NULL );

	double st = Plat_FloatTime( );

	AppSystemInfo_t appSystems[] = {
		{ "config" DLL_EXT_STRING,	   CLIENTCONFIG_INTERFACE_VERSION	  },
		    { "inputsystem" DLL_EXT_STRING,    INPUTSYSTEM_INTERFACE_VERSION	  },
		     { "materialsystem" DLL_EXT_STRING, MATERIAL_SYSTEM_INTERFACE_VERSION },
		{ "vulkansystem" DLL_EXT_STRING,	 VULKAN_SYSTEM_INTERFACE_VERSION	 },
		    { "engine" DLL_EXT_STRING,	       VENGINE_LAUNCHER_API_VERSION	    },
		     { "",				   ""				      }
	};

	if ( !AddSystems( appSystems ) )
		return false;

	// pull in our filesystem dll to pull the queued loader from it, we need to do it this way due to the
	// steam/stdio split for our steam filesystem
	char pFileSystemDLL[ MAX_PATH ];
	bool bSteam;
	if ( FileSystem_GetFileSystemDLLName( pFileSystemDLL, MAX_PATH, bSteam ) != FS_OK )
		return false;

	AppModule_t fileSystemModule = LoadModule( pFileSystemDLL );
	AddSystem( fileSystemModule, QUEUEDLOADER_INTERFACE_VERSION );

	if ( IsPC( ) && ( ( CommandLine( )->FindParm( "-tools" ) && !CommandLine( )->FindParm( "-nop4" ) ) || CommandLine( )->FindParm( "-p4" ) ) )
	{
#ifdef STAGING_ONLY
		AppModule_t p4libModule = LoadModule( "p4lib" DLL_EXT_STRING );
		IP4*	    p4		= ( IP4* )AddSystem( p4libModule, P4_INTERFACE_VERSION );

		// If we are running with -steam then that means the tools are being used by an SDK user. Don't exit in this case!
		if ( !p4 && !CommandLine( )->FindParm( "-steam" ) )
			return false;
#endif	  // STAGING_ONLY

		AppModule_t    vstdlibModule = LoadModule( "vstdlib" DLL_EXT_STRING );
		IProcessUtils* processUtils  = ( IProcessUtils* )AddSystem( vstdlibModule, PROCESS_UTILS_INTERFACE_VERSION );
		if ( !processUtils )
			return false;
	}

	double elapsed = Plat_FloatTime( ) - st;
	COM_TimestampedLog( "LoadAppSystems:  Took %.4f secs to load libraries and get factories.", ( float )elapsed );

	g_pEngineAPI = ( IEngineAPI* )FindSystem( VENGINE_LAUNCHER_API_VERSION );

	return true;
}

bool COloproxxAppSystemGroup::PreInit( )
{
	if ( !CommandLine( )->FindParm( "-nolog" ) )
		DebugLogger( )->Init( "engine.log" );
	else
		DebugLogger( )->Disable( );

	CreateInterfaceFn factory = GetFactory( );
	ConnectTier1Libraries( &factory, 1 );
	ConVar_Register( );
	ConnectTier2Libraries( &factory, 1 );
	ConnectTier3Libraries( &factory, 1 );

	if ( !g_pFullFileSystem )
		return false;

	CFSSteamSetupInfo steamInfo;
	steamInfo.m_bToolsMode	     = false;
	steamInfo.m_bSetSteamDLLPath = false;
	steamInfo.m_bSteam	     = g_pFullFileSystem->IsSteam( );
	// steamInfo.m_bNoGameInfo	     = true;
	steamInfo.m_bOnlyUseDirectoryName = true;
	steamInfo.m_pDirectoryName	  = DetermineDefaultGame( );

	if ( !steamInfo.m_pDirectoryName )
	{
		steamInfo.m_pDirectoryName = DetermineDefaultGame( );
		if ( !steamInfo.m_pDirectoryName )
			Error( "FileSystem_LoadFileSystemModule:  not found game directory\n" );
	}
	if ( FileSystem_SetupSteamEnvironment( steamInfo ) != FS_OK )
		return false;

	CFSMountContentInfo fsInfo;
	fsInfo.m_pFileSystem	= g_pFullFileSystem;
	fsInfo.m_bToolsMode	= false;
	fsInfo.m_pDirectoryName = steamInfo.m_GameInfoPath;
	if ( FileSystem_MountContent( fsInfo ) != FS_OK )
		return false;

	CFSSearchPathsInit searchPathsInit;
	searchPathsInit.m_pFileSystem	= g_pFullFileSystem;
	searchPathsInit.m_pDirectoryName = steamInfo.m_GameInfoPath;
	searchPathsInit.m_bMountHDContent = true;
	if (FileSystem_LoadSearchPaths( searchPathsInit ) != FS_OK )
		return false;

	if constexpr ( IsPC( ) || !IsX360( ) )
	{
		fsInfo.m_pFileSystem->AddSearchPath( "platform", "PLATFORM" );
	}
	else
	{
		// 360 needs absolute paths
		FileSystem_AddSearchPath_Platform( g_pFullFileSystem, steamInfo.m_GameInfoPath );
	}

	CONST_IF( IsPC( ) )
	{
		// This will get called multiple times due to being here, but only the first one will do anything
		reslistgenerator->Init( GetBaseDirectory( ), "game" );

		// This will also get called each time, but will actually fix up the command line as needed
		reslistgenerator->SetupCommandLine( );
	}

	StartupInfo_t info{ };
	info.m_pInstance	     = GetAppInstance( );
	info.m_pBaseDirectory	     = GetBaseDirectory( );
	info.m_pGameDir	     = DetermineDefaultGame( );
	info.m_pParentAppSystemGroup = this;
	info.m_bTextMode	     = false;

	g_pEngineAPI->SetStartupInfo( info );

	Msg( "PreInit OK\n" );

	return true;
}

int COloproxxAppSystemGroup::Main( ) { return g_pEngineAPI->Run( ); }

void COloproxxAppSystemGroup::PostShutdown( )
{
	reslistgenerator->Shutdown( );

	DisconnectTier3Libraries( );
	DisconnectTier2Libraries( );
	ConVar_Unregister( );
	DisconnectTier1Libraries( );
}

void COloproxxAppSystemGroup::Destroy( )
{
	g_pEngineAPI	  = NULL;
	g_pMaterialSystem = NULL;

	CoUninitialize( );
}

const char* COloproxxAppSystemGroup::DetermineDefaultMod( ) { return "game"; }

const char* COloproxxAppSystemGroup::DetermineDefaultGame( ) { return "game"; }

extern "C" BOOL APIENTRY DllMain( HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved )
{
	switch ( ul_reason_for_call )
	{
		// case DLL_PROCESS_ATTACH: Msg( "DLL_PROCESS_ATTACH\n" ); break;
		// case DLL_THREAD_ATTACH: Msg( "DLL_THREAD_ATTACH\n" ); break;
		// case DLL_THREAD_DETACH: Msg( "DLL_THREAD_DETACH\n" ); break;
		// case DLL_PROCESS_DETACH: Msg( "DLL_PROCESS_DETACH\n" ); break;
	}
	return TRUE;
}
