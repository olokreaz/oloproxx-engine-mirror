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
// Created by olokr on 17.02.2025.
//

#include "appframework/ilaunchermgr.h"
#include "filesystem_engine.h"
#include "host.h"
#include "minidump.h"
#include "steam/steamtypes.h"
#include "tier0/icommandline.h"
#include "tier1/KeyValues.h"

#include <filesystem.h>
#include <stdexcept>
#include <windows.h>

#include <engine_launcher_api.h>
#include <tier1/fmtstr.h>
#include <tier1/interface.h>
#include <tier3/tier3.h>
#define USE_BREAKPAD_HANDLER
#include <steam/steam_api.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "cdll_engine_int.h"
#include "common.h"
#include "eiface.h"
#include "etwprof.h"
#include "iengine.h"
#include "igame.h"
#include "ivideomode.h"
#include "render.h"
#include "sys_dll.h"
#include "systeminformation.h"
#include "tier0/memdbgon.h"
#include "vcrmode.h"

#include <appframework/IAppSystemGroup.h>
#include <inputsystem/iinputsystem.h>
#include <materialsystem/imaterialsystem.h>
#include <tracy/Tracy.hpp>

ILauncherMgr *g_pLauncherMgr = NULL;

static void MoveConsoleWindowToFront( )
{
#ifdef _WIN32
	// Move the window to the front.
	HINSTANCE hInst = LoadLibrary( "kernel32.dll" );
	if ( hInst ) {
		typedef HWND ( *GetConsoleWindowFn )( );
		GetConsoleWindowFn fn = ( GetConsoleWindowFn )GetProcAddress( hInst, "GetConsoleWindow" );
		if ( fn ) {
			HWND hwnd = fn( );
			ShowWindow( hwnd, SW_SHOW );
			UpdateWindow( hwnd );
			SetWindowPos( hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW );
		}
		FreeLibrary( hInst );
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: exports an interface that can be used by the launcher to run the engine
//			this is the exported function when compiled as a blob
//-----------------------------------------------------------------------------
void EXPORT F( IEngineAPI **api )
{
	CreateInterfaceFn factory = Sys_GetFactoryThis( );    // This silly construction is necessary to prevent the LTCG compiler from crashing.
	*api			  = ( IEngineAPI * )( factory( VENGINE_LAUNCHER_API_VERSION, NULL ) );
}

extern CreateInterfaceFn g_ClientFactory;
extern CreateInterfaceFn g_ServerFactory;

//-----------------------------------------------------------------------------
// Purpose: Attempt to initialize appid/steam.inf/minidump information. May only return partial information if called
//          before Filesystem is ready.
//
//          The desire is to be able to call this ASAP to init basic minidump and AppID info, then re-call later on when
//          the filesystem is setup, so full version # information and such can be propagated to the minidump system.
//          (Currently, SDK mods will generally only have partial information prior to filesystem init)
//-----------------------------------------------------------------------------
// steam.inf keys.
#define VERSION_KEY "PatchVersion="
#define PRODUCT_KEY "ProductName="
#define SERVER_VERSION_KEY "ServerVersion="
#define APPID_KEY "AppID="
#define SERVER_APPID_KEY "ServerAppID="

static SteamInfVersionInfo_t g_SteamInfIDVersionInfo;

const SteamInfVersionInfo_t &GetSteamInfIDVersionInfo( )
{
	Assert( g_SteamInfIDVersionInfo.AppID != k_uAppIdInvalid );
	return g_SteamInfIDVersionInfo;
}

int build_number( void ) { return GetSteamInfIDVersionInfo( ).ServerVersion; }

enum eSteamInfoInit
{
	eSteamInfo_Uninitialized,
	eSteamInfo_Partial,
	eSteamInfo_Initialized
};

const char *GetModDirFromPath( const char *pszPath )
{
	char *pszSlash = Q_strrchr( pszPath, '\\' );
	if ( pszSlash ) return pszSlash + 1;
	else if ( ( pszSlash = Q_strrchr( pszPath, '/' ) ) != NULL ) return pszSlash + 1;

	// Must just be a mod directory already.
	return pszPath;
}

//
// static eSteamInfoInit Sys_TryInitSteamInfo( void *pvAPI, SteamInfVersionInfo_t &VerInfo, const char *pchMod, const char *pchBaseDir, bool bDedicated )
// {
// 	static eSteamInfoInit initState = eSteamInfo_Uninitialized;
//
// 	eSteamInfoInit previousInitState = initState;
//
// 	//
// 	//
// 	// Initialize with some defaults.
// 	VerInfo.ClientVersion = 0;
// 	VerInfo.ServerVersion = 0;
// 	V_strcpy_safe( VerInfo.szVersionString, "oloproxx" );
// 	V_strcpy_safe( VerInfo.szProductString, "1.0.0.0" );
// 	VerInfo.AppID	    = k_uAppIdInvalid;
// 	VerInfo.ServerAppID = k_uAppIdInvalid;
//
// 	// Filesystem may or may not be up
// 	CUtlBuffer infBuf;
// 	bool	   bFoundInf = false;
// 	if ( g_pFileSystem ) {
// 		FileHandle_t fh;
// 		fh	  = g_pFileSystem->Open( "steam.inf", "rb", "GAME" );
// 		bFoundInf = fh && g_pFileSystem->ReadToBuffer( fh, infBuf );
// 	}
//
// 	if ( !bFoundInf ) {
// 		// We may try to load the steam.inf BEFORE we turn on the filesystem, so use raw filesystem API's here.
// 		char szFullPath[ MAX_PATH ]	   = { 0 };
// 		char szModSteamInfPath[ MAX_PATH ] = { 0 };
// 		V_ComposeFileName( pchMod, "steam.inf", szModSteamInfPath, sizeof( szModSteamInfPath ) );
// 		V_MakeAbsolutePath( szFullPath, sizeof( szFullPath ), szModSteamInfPath, pchBaseDir );
//
// 		// Try opening steam.inf
// 		FILE *fp = fopen( szFullPath, "rb" );
// 		if ( fp ) {
// 			// Read steam.inf data.
// 			fseek( fp, 0, SEEK_END );
// 			size_t bufsize = ftell( fp );
// 			fseek( fp, 0, SEEK_SET );
//
// 			infBuf.EnsureCapacity( bufsize + 1 );
//
// 			size_t iBytesRead			   = fread( infBuf.Base( ), 1, bufsize, fp );
// 			( ( char * )infBuf.Base( ) )[ iBytesRead ] = 0;
// 			infBuf.SeekPut( CUtlBuffer::SEEK_CURRENT, iBytesRead + 1 );
// 			fclose( fp );
//
// 			bFoundInf = ( iBytesRead == bufsize );
// 		}
// 	}
//
// 	if ( !bDedicated ) {
// 		// Opening steam.inf failed - try to open gameinfo.txt and read in just SteamAppId from that.
// 		// (gameinfo.txt lacks the dedicated server steamid, so we'll just have to live until filesystem init to setup
// 		// breakpad there when we hit this case)
// 		char szModGameinfoPath[ MAX_PATH ] = { 0 };
// 		char szFullPath[ MAX_PATH ]	   = { 0 };
// 		V_ComposeFileName( pchMod, "gameinfo.txt", szModGameinfoPath, sizeof( szModGameinfoPath ) );
// 		V_MakeAbsolutePath( szFullPath, sizeof( szFullPath ), szModGameinfoPath, pchBaseDir );
//
// 		// Try opening gameinfo.txt
// 		FILE *fp = fopen( szFullPath, "rb" );
// 		if ( fp ) {
// 			fseek( fp, 0, SEEK_END );
// 			size_t bufsize = ftell( fp );
// 			fseek( fp, 0, SEEK_SET );
//
// 			char *buffer = ( char * )_alloca( bufsize + 1 );
//
// 			size_t iBytesRead    = fread( buffer, 1, bufsize, fp );
// 			buffer[ iBytesRead ] = 0;
// 			fclose( fp );
//
// 			KeyValuesAD pkvGameInfo( "gameinfo" );
// 			if ( pkvGameInfo->LoadFromBuffer( "gameinfo.txt", buffer ) ) VerInfo.AppID = ( AppId_t )pkvGameInfo->GetInt( "FileSystem/SteamAppId", k_uAppIdInvalid );
// 		}
//
// 		initState = eSteamInfo_Partial;
// 	}
//
// 	// In partial state the ServerAppID might be unknown, but if we found the full steam.inf and it's not set, it shares AppID.
// 	if ( initState == eSteamInfo_Initialized && VerInfo.ServerAppID == k_uAppIdInvalid ) VerInfo.ServerAppID = VerInfo.AppID;
//
// #if !defined( _X360 )
// 	if ( VerInfo.AppID ) {
// 		// steamclient.dll doesn't know about steam.inf files in mod folder,
// 		// it accepts a steam_appid.txt in the root directory if the game is
// 		// not started through Steam. So we create one there containing the
// 		// current AppID
// 		FILE *fh = fopen( "steam_appid.txt", "wb" );
// 		if ( fh ) {
// 			CFmtStrN< 128 > strAppID( "%u\n", VerInfo.AppID );
//
// 			fwrite( strAppID.Get( ), strAppID.Length( ) + 1, 1, fh );
// 			fclose( fh );
// 		}
// 	}
// #endif	  // !_X360
//
// 	  //
// 	// Update minidump info if we have more information than before
// 	//
//
// #ifndef NO_STEAM
// 	// If -nobreakpad was specified or we found metamod or sourcemod, don't register breakpad.
// 	bool	bUseBreakpad  = !CommandLine( )->FindParm( "-nobreakpad" ) && ( !bDedicated );
// 	AppId_t BreakpadAppId = bDedicated ? VerInfo.ServerAppID : VerInfo.AppID;
// 	Assert( BreakpadAppId != k_uAppIdInvalid || initState < eSteamInfo_Initialized );
// 	if ( BreakpadAppId != k_uAppIdInvalid && initState > previousInitState && bUseBreakpad ) {
// 		void		      *pvMiniDumpContext      = NULL;
// 		PFNPreMinidumpCallback pfnPreMinidumpCallback = NULL;
// 		bool		       bFullMemoryDump	      = !bDedicated && IsWindows( ) && CommandLine( )->FindParm( "-full_memory_dumps" );
//
// 	#if defined( POSIX )
// 		// On Windows we're relying on the try/except to build the minidump comment. On Linux, we don't have that
// 		//	so we need to register the minidumpcallback handler here.
// 		pvMiniDumpContext      = pvAPI;
// 		pfnPreMinidumpCallback = PosixPreMinidumpCallback;
// 	#endif
//
// 		CFmtStrN< 128 > pchVersion( "%d", build_number( ) );
// 		Msg( "Using Breakpad minidump system. Version: %s AppID: %u\n", pchVersion.Get( ), BreakpadAppId );
//
// 		// We can filter various crash dumps differently in the Socorro backend code:
// 		//    Steam/min/web/crash_reporter/socorro/scripts/config/collectorconfig.py
// 		SteamAPI_SetBreakpadAppID( BreakpadAppId );
// 		SteamAPI_UseBreakpadCrashHandler( pchVersion, __DATE__, __TIME__, bFullMemoryDump, pvMiniDumpContext, pfnPreMinidumpCallback );
//
// 		// Tell errorText class if this is dedicated server.
// 	}
// #endif	  // NO_STEAM
//
// 	MinidumpUserStreamInfoSetHeader( "%sLaunching \"%s\"\n", ( bDedicated ? "DedicatedServerAPI " : "" ), CommandLine( )->GetCmdLine( ) );
//
// 	return initState;
// }

#if defined( POSIX )

static sigjmp_buf g_mark;
static void	  posix_signal_handler( int i ) { siglongjmp( g_mark, -1 ); }

	#define DO_TRY	 if ( sigsetjmp( g_mark, 1 ) == 0 )
	#define DO_CATCH else

#else

	#define DO_TRY	 try
	#define DO_CATCH catch ( ... )

#endif	  // POSIX
extern "C" void __cdecl FailSafe( unsigned int uStructuredExceptionCode, struct _EXCEPTION_POINTERS *pExceptionInfo );
template< int _SIZE > class CErrorText
{
public:
	CErrorText( ) : m_bIsDedicatedServer( false ) {}
	~CErrorText( ) {}

	void Steam_SetMiniDumpComment( )
	{
#if !defined( NO_STEAM )
		SteamAPI_SetMiniDumpComment( m_errorText );
#endif
	}

	void CommentCat( const char *str ) { V_strcat_safe( m_errorText, str ); }

	void CommentPrintf( const char *fmt, ... )
	{
		va_list args;
		va_start( args, fmt );

		size_t len = strlen( m_errorText );
		vsnprintf( m_errorText + len, sizeof( m_errorText ) - len - 1, fmt, args );
		m_errorText[ sizeof( m_errorText ) - 1 ] = 0;

		va_end( args );
	}

	void BuildComment( char const *pchSysErrorText, bool bRealCrash )
	{
		// Try and detect whether this
		// bool bSourceModLoaded = false;
		// if ( m_bIsDedicatedServer ) {
		// 	// bSourceModLoaded = IsSourceModLoaded( );
		// 	if ( bSourceModLoaded ) {
		// 		AppId_t AppId = GetSteamInfIDVersionInfo( ).ServerAppID;
		// 		// Bump up the number and report the crash. This should be something
		// 		//  like 232251 (instead of 232250). 232251 is for the TF2 Windows client,
		// 		//  but we actually report those crashes under ID 440, so this should be ok.
		// 		SteamAPI_SetBreakpadAppID( AppId + 1 );
		// 	}
		// }

#ifdef IS_WINDOWS_PC
	// This warning only applies if you want to catch structured exceptions (crashes)
	// using C++ exceptions. We do not want to do that so we can build with C++ exceptions
	// completely disabled, and just suppress this warning.
	// warning C4535: calling _set_se_translator() requires /EHa
	#pragma warning( suppress : 4535 )
		_se_translator_function curfilter = _set_se_translator( &FailSafe );
#elif defined( POSIX )
		// Only need to worry about this function crashing when we're dealing with a real crash.
		sig_t curfilter = bRealCrash ? signal( SIGSEGV, posix_signal_handler ) : 0;
#endif

		DO_TRY
		{
			Q_memset( m_errorText, 0x00, sizeof( m_errorText ) );

			if ( pchSysErrorText ) {
				CommentCat( "Sys_Error( " );
				CommentCat( pchSysErrorText );

				// Trim trailing \n.
				int len = V_strlen( m_errorText );
				if ( len > 0 && m_errorText[ len - 1 ] == '\n' ) m_errorText[ len - 1 ] = 0;

				CommentCat( " )\n" );
			} else {
				CommentCat( "Crash\n" );
			}
			CommentPrintf( "Uptime( %f )\n", Plat_FloatTime( ) );
			// CommentPrintf( "SourceMod:%d,DS:%d,Crash:%d\n\n", bSourceModLoaded, m_bIsDedicatedServer, bRealCrash );

			// Add g_minidumpinfo from CL_SetSteamCrashComment().
			// CommentCat( g_minidumpinfo );

			// Latch in case extended stuff below crashes
			Steam_SetMiniDumpComment( );

			// Add Memory Status
			BuildCommentMemStatus( );

			// Spew out paged pool stuff, etc.
			PAGED_POOL_INFO_t ppi_info;
			if ( Plat_GetPagedPoolInfo( &ppi_info ) != SYSCALL_UNSUPPORTED )
				// CommentPrintf( "\nPaged Pool\nprev PP PAGES: used: %lu, free %lu\nfinal PP PAGES: used: %lu, free %lu\n", g_pagedpoolinfo.numPagesUsed, g_pagedpoolinfo.numPagesFree, ppi_info.numPagesUsed, ppi_info.numPagesFree );

				// CommentPrintf( "memallocfail? = %u\nActive: %s\nSpawnCount %d MapLoad Count %d\nError count %d, end demo %d, abort count %d\n",
				// 	       MemAlloc_MemoryAllocFailed( ),
				// 	       ( game && game->IsActiveApp( ) ) ? "active" : "inactive",
				// 	       gHostSpawnCount,
				// 	       g_nMapLoadCount,
				// 	       g_HostErrorCount,
				// 	       g_HostEndDemo,
				// 	       g_HostServerAbortCount );

				// Latch in case extended stuff below crashes
				Steam_SetMiniDumpComment( );

			// Add user comment strings. 4096 is just a large sanity number we should
			//  never ever reach (currently our minidump supports 32 of these.)
			for ( int i = 0; i < 4096; i++ ) {
				// const char *pUserStreamInfo = MinidumpUserStreamInfoGet( i );
				// if ( !pUserStreamInfo ) break;
				//
				// if ( pUserStreamInfo[ 0 ] ) CommentPrintf( "%s", pUserStreamInfo );
			}

			bool bExtendedSpew = /*sys_minidumpexpandedspew.GetBool( );*/ false;
			if ( bExtendedSpew ) {
				BuildCommentExtended( );
				Steam_SetMiniDumpComment( );

#if defined( LINUX )
				if ( bRealCrash ) {
					// bRealCrash is set when we're actually making a comment for a dump or error.
					AddFileToComment( "/proc/meminfo" );
					AddFileToComment( "/proc/self/status" );
					Steam_SetMiniDumpComment( );

					// Useful, but really big, so disable for now.
					//$ AddFileToComment( "/proc/self/maps" );
				}
#endif
			}
		}
		DO_CATCH
		{
			// Oh oh
		}

#ifdef IS_WINDOWS_PC
		_set_se_translator( curfilter );
#elif defined( POSIX )
		if ( bRealCrash ) signal( SIGSEGV, curfilter );
#endif
	}

	void BuildCommentMemStatus( )
	{
#ifdef _WIN32
		const double MbDiv = 1024.0 * 1024.0;

		MEMORYSTATUSEX memStat;
		ZeroMemory( &memStat, sizeof( MEMORYSTATUSEX ) );
		memStat.dwLength = sizeof( MEMORYSTATUSEX );

		if ( GlobalMemoryStatusEx( &memStat ) ) {
			CommentPrintf( "\nMemory\nmemusage( %d %% )\ntotalPhysical Mb(%.2f)\nfreePhysical Mb(%.2f)\ntotalPaging Mb(%.2f)\nfreePaging Mb(%.2f)\ntotalVirtualMem Mb(%.2f)\nfreeVirtualMem Mb(%.2f)\nextendedVirtualFree Mb(%.2f)\n",
				       memStat.dwMemoryLoad,
				       ( double )memStat.ullTotalPhys / MbDiv,
				       ( double )memStat.ullAvailPhys / MbDiv,
				       ( double )memStat.ullTotalPageFile / MbDiv,
				       ( double )memStat.ullAvailPageFile / MbDiv,
				       ( double )memStat.ullTotalVirtual / MbDiv,
				       ( double )memStat.ullAvailVirtual / MbDiv,
				       ( double )memStat.ullAvailExtendedVirtual / MbDiv );
		}

		HINSTANCE hInst = LoadLibrary( "Psapi.dll" );
		if ( hInst ) {
			// typedef BOOL( WINAPI * GetProcessMemoryInfoFn )( HANDLE, PPROCESS_MEMORY_COUNTERS, DWORD );
			// GetProcessMemoryInfoFn fn = ( GetProcessMemoryInfoFn )GetProcAddress( hInst, "GetProcessMemoryInfo" );
			// if ( fn ) {
			// 	PROCESS_MEMORY_COUNTERS counters;
			//
			// 	ZeroMemory( &counters, sizeof( PROCESS_MEMORY_COUNTERS ) );
			// 	counters.cb = sizeof( PROCESS_MEMORY_COUNTERS );
			//
			// 	if ( fn( GetCurrentProcess( ), &counters, sizeof( PROCESS_MEMORY_COUNTERS ) ) ) {
			// 		CommentPrintf( "\nProcess Memory\nWorkingSetSize Mb(%.2f)\nQuotaPagedPoolUsage Mb(%.2f)\nQuotaNonPagedPoolUsage: Mb(%.2f)\nPagefileUsage: Mb(%.2f)\n",
			// 			       ( double )counters.WorkingSetSize / MbDiv,
			// 			       ( double )counters.QuotaPagedPoolUsage / MbDiv,
			// 			       ( double )counters.QuotaNonPagedPoolUsage / MbDiv,
			// 			       ( double )counters.PagefileUsage / MbDiv );
			// 	}
			// }

			FreeLibrary( hInst );
		}

#elif defined( OSX ) || defined( PLATFORM_BSD )

		static const struct
		{
			int	    ctl;
			const char *name;
		} s_ctl_names[] = {
	#define _XTAG( _x ) { _x, #_x }
			_XTAG( HW_PHYSMEM ),
			_XTAG( HW_USERMEM ),
	#ifdef PLATFORM_BSD
			_XTAG( HW_PHYSMEM ),
			_XTAG( HW_NCPU ),
	#else
			_XTAG( HW_MEMSIZE ),
			_XTAG( HW_AVAILCPU ),
	#endif
	#undef _XTAG
		};

		for ( size_t i = 0; i < Q_ARRAYSIZE( s_ctl_names ); i++ ) {
			uint64_t val   = 0;
			size_t	 len   = sizeof( val );
			int	 mib[] = { CTL_HW, s_ctl_names[ i ].ctl };

			if ( sysctl( mib, Q_ARRAYSIZE( mib ), &val, &len, NULL, 0 ) == 0 ) CommentPrintf( " %s: %d\n", s_ctl_names[ i ].name, val );
		}

#endif
	}

	void BuildCommentExtended( )
	{
		try {
			CommentCat( "\nConVars (non-default)\n\n" );
			CommentPrintf( "%s %s %s\n", "var", "value", "default" );

			for ( const ConCommandBase *var = g_pCVar->GetCommands( ); var; var = var->GetNext( ) ) {
				if ( var->IsCommand( ) ) continue;

				ConVar *pCvar = ( ConVar * )var;
				if ( pCvar->IsFlagSet( FCVAR_SERVER_CANNOT_QUERY | FCVAR_PROTECTED ) ) continue;

				if ( !( pCvar->IsFlagSet( FCVAR_NEVER_AS_STRING ) ) ) {
					char var1[ MAX_OSPATH ];
					char var2[ MAX_OSPATH ];

					Q_strncpy( var1, Host_CleanupConVarStringValue( pCvar->GetString( ) ), sizeof( var1 ) );
					Q_strncpy( var2, Host_CleanupConVarStringValue( pCvar->GetDefault( ) ), sizeof( var2 ) );

					if ( !Q_stricmp( var1, var2 ) ) continue;
				} else {
					if ( pCvar->GetFloat( ) == Q_atof( pCvar->GetDefault( ) ) ) continue;
				}

				if ( !( pCvar->IsFlagSet( FCVAR_NEVER_AS_STRING ) ) ) CommentPrintf( "%s '%s' '%s'\n", pCvar->GetName( ), Host_CleanupConVarStringValue( pCvar->GetString( ) ), pCvar->GetDefault( ) );
				else CommentPrintf( "%s '%f' '%f'\n", pCvar->GetName( ), pCvar->GetFloat( ), Q_atof( pCvar->GetDefault( ) ) );
			}

			CommentCat( "\nConsole History (reversed)\n\n" );

			// Get console
			int len = V_strlen( m_errorText );
			if ( len < sizeof( m_errorText ) ) {
				// GetSpew( m_errorText + len, sizeof( m_errorText ) - len - 1 );
				m_errorText[ sizeof( m_errorText ) - 1 ] = 0;
			}
		} catch ( ... ) {
			CommentCat( "Exception thrown building console/convar history.\n" );
		}
	}

#if defined( LINUX )

	void AddFileToComment( const char *filename )
	{
		CommentPrintf( "\n%s:\n", filename );

		int nStart  = Q_strlen( m_errorText );
		int nMaxLen = sizeof( m_errorText ) - nStart - 1;

		if ( nMaxLen > 0 ) {
			FILE *fh = fopen( filename, "r" );

			if ( fh ) {
				size_t ret = fread( m_errorText + nStart, 1, nMaxLen, fh );
				fclose( fh );

				// Replace tab characters with spaces.
				for ( size_t i = 0; i < ret; i++ )
					if ( m_errorText[ nStart + i ] == '\t' ) m_errorText[ nStart + i ] = ' ';
			}

			// Entire buffer should have been zeroed out, but just super sure...
			m_errorText[ sizeof( m_errorText ) - 1 ] = 0;
		}
	}

#endif	  // LINUX

public:
	char m_errorText[ _SIZE ];
	bool m_bIsDedicatedServer;
};

static CErrorText< 95000 > errorText;

class CModAppSystemGroup : public CAppSystemGroup
{
	typedef CAppSystemGroup BaseClass;

public:
	// constructor
	CModAppSystemGroup( bool bServerOnly, CAppSystemGroup *pParentAppSystem = NULL ) : BaseClass( pParentAppSystem ), m_bServerOnly( bServerOnly ) {}

	CreateInterfaceFn GetFactory( ) { return CAppSystemGroup::GetFactory( ); }

	// Methods of IApplication
	virtual bool Create( );
	virtual bool PreInit( );
	virtual int  Main( );
	virtual void PostShutdown( );
	virtual void Destroy( );

private:
	bool IsServerOnly( ) const { return m_bServerOnly; }
	bool ModuleAlreadyInList( CUtlVector< AppSystemInfo_t > &list, const char *moduleName, const char *interfaceName );

	bool AddLegacySystems( );
	bool m_bServerOnly;
};

static eSteamInfoInit Sys_TryInitSteamInfo( void *pvAPI, SteamInfVersionInfo_t &VerInfo, const char *pchMod, const char *pchBaseDir, bool bDedicated )
{
	static eSteamInfoInit initState = eSteamInfo_Uninitialized;

	eSteamInfoInit previousInitState = initState;

	// Initialize with some defaults.
	VerInfo.ClientVersion = 0;
	VerInfo.ServerVersion = 0;
	V_strcpy_safe( VerInfo.szVersionString, "oloproxx" );
	V_strcpy_safe( VerInfo.szProductString, "1.0.0.0" );
	VerInfo.AppID	    = k_uAppIdInvalid;
	VerInfo.ServerAppID = k_uAppIdInvalid;

	// Filesystem may or may not be up
	CUtlBuffer infBuf;
	bool	   bFoundInf = false;
	if ( g_pFileSystem ) {
		FileHandle_t fh;
		fh	  = g_pFileSystem->Open( "steam.inf", "rb", "GAME" );
		bFoundInf = fh && g_pFileSystem->ReadToBuffer( fh, infBuf );
	}

	if ( !bFoundInf ) {
		// We may try to load the steam.inf BEFORE we turn on the filesystem, so use raw filesystem API's here.
		char szFullPath[ MAX_PATH ]	   = { 0 };
		char szModSteamInfPath[ MAX_PATH ] = { 0 };
		V_ComposeFileName( pchMod, "steam.inf", szModSteamInfPath, sizeof( szModSteamInfPath ) );
		V_MakeAbsolutePath( szFullPath, sizeof( szFullPath ), szModSteamInfPath, pchBaseDir );

		// Try opening steam.inf
		FILE *fp = fopen( szFullPath, "rb" );
		if ( fp ) {
			// Read steam.inf data.
			fseek( fp, 0, SEEK_END );
			size_t bufsize = ftell( fp );
			fseek( fp, 0, SEEK_SET );

			infBuf.EnsureCapacity( bufsize + 1 );

			size_t iBytesRead			   = fread( infBuf.Base( ), 1, bufsize, fp );
			( ( char * )infBuf.Base( ) )[ iBytesRead ] = 0;
			infBuf.SeekPut( CUtlBuffer::SEEK_CURRENT, iBytesRead + 1 );
			fclose( fp );

			bFoundInf = ( iBytesRead == bufsize );
		}
	}

	if ( bFoundInf ) {
		const char *pbuf = ( const char * )infBuf.Base( );
		while ( 1 ) {
			pbuf = COM_Parse( pbuf );
			if ( !pbuf || !com_token[ 0 ] ) break;

			if ( !Q_strnicmp( com_token, VERSION_KEY, Q_strlen( VERSION_KEY ) ) ) {
				V_strcpy_safe( VerInfo.szVersionString, com_token + Q_strlen( VERSION_KEY ) );
				VerInfo.ClientVersion = atoi( VerInfo.szVersionString );
			} else if ( !Q_strnicmp( com_token, PRODUCT_KEY, Q_strlen( PRODUCT_KEY ) ) ) {
				V_strcpy_safe( VerInfo.szProductString, com_token + Q_strlen( PRODUCT_KEY ) );
			} else if ( !Q_strnicmp( com_token, SERVER_VERSION_KEY, Q_strlen( SERVER_VERSION_KEY ) ) ) {
				VerInfo.ServerVersion = atoi( com_token + Q_strlen( SERVER_VERSION_KEY ) );
			} else if ( !Q_strnicmp( com_token, APPID_KEY, Q_strlen( APPID_KEY ) ) ) {
				VerInfo.AppID = atoi( com_token + Q_strlen( APPID_KEY ) );
			} else if ( !Q_strnicmp( com_token, SERVER_APPID_KEY, Q_strlen( SERVER_APPID_KEY ) ) ) {
				VerInfo.ServerAppID = atoi( com_token + Q_strlen( SERVER_APPID_KEY ) );
			}
		}

		// If we found a steam.inf we're as good as we're going to get, but don't tell callers we're fully initialized
		// if it doesn't at least have an AppID
		initState = ( VerInfo.AppID != k_uAppIdInvalid ) ? eSteamInfo_Initialized : eSteamInfo_Partial;
	} else if ( !bDedicated ) {
		// Opening steam.inf failed - try to open gameinfo.txt and read in just SteamAppId from that.
		// (gameinfo.txt lacks the dedicated server steamid, so we'll just have to live until filesystem init to setup
		// breakpad there when we hit this case)
		char szModGameinfoPath[ MAX_PATH ] = { 0 };
		char szFullPath[ MAX_PATH ]	   = { 0 };
		V_ComposeFileName( pchMod, "gameinfo.txt", szModGameinfoPath, sizeof( szModGameinfoPath ) );
		V_MakeAbsolutePath( szFullPath, sizeof( szFullPath ), szModGameinfoPath, pchBaseDir );

		// Try opening gameinfo.txt
		FILE *fp = fopen( szFullPath, "rb" );
		if ( fp ) {
			fseek( fp, 0, SEEK_END );
			size_t bufsize = ftell( fp );
			fseek( fp, 0, SEEK_SET );

			char *buffer = ( char * )_alloca( bufsize + 1 );

			size_t iBytesRead    = fread( buffer, 1, bufsize, fp );
			buffer[ iBytesRead ] = 0;
			fclose( fp );

			KeyValuesAD pkvGameInfo( "gameinfo" );
			if ( pkvGameInfo->LoadFromBuffer( "gameinfo.txt", buffer ) ) VerInfo.AppID = ( AppId_t )pkvGameInfo->GetInt( "FileSystem/SteamAppId", k_uAppIdInvalid );
		}

		initState = eSteamInfo_Partial;
	}

	// In partial state the ServerAppID might be unknown, but if we found the full steam.inf and it's not set, it shares AppID.
	if ( initState == eSteamInfo_Initialized && VerInfo.ServerAppID == k_uAppIdInvalid ) VerInfo.ServerAppID = VerInfo.AppID;

#if !defined( _X360 )
	if ( VerInfo.AppID ) {
		// steamclient.dll doesn't know about steam.inf files in mod folder,
		// it accepts a steam_appid.txt in the root directory if the game is
		// not started through Steam. So we create one there containing the
		// current AppID
		FILE *fh = fopen( "steam_appid.txt", "wb" );
		if ( fh ) {
			CFmtStrN< 128 > strAppID( "%u\n", VerInfo.AppID );

			fwrite( strAppID.Get( ), strAppID.Length( ) + 1, 1, fh );
			fclose( fh );
		}
	}
#endif	  // !_X360

	  //
	// Update minidump info if we have more information than before
	//

#ifndef NO_STEAM
	// If -nobreakpad was specified or we found metamod or sourcemod, don't register breakpad.
	bool	bUseBreakpad  = true;
	AppId_t BreakpadAppId = bDedicated ? VerInfo.ServerAppID : VerInfo.AppID;
	Assert( BreakpadAppId != k_uAppIdInvalid || initState < eSteamInfo_Initialized );
	if ( BreakpadAppId != k_uAppIdInvalid && initState > previousInitState && bUseBreakpad ) {
		void		      *pvMiniDumpContext      = NULL;
		PFNPreMinidumpCallback pfnPreMinidumpCallback = NULL;
		bool		       bFullMemoryDump	      = !bDedicated && IsWindows( ) && CommandLine( )->FindParm( "-full_memory_dumps" );

	#if defined( POSIX )
		// On Windows we're relying on the try/except to build the minidump comment. On Linux, we don't have that
		//	so we need to register the minidumpcallback handler here.
		pvMiniDumpContext      = pvAPI;
		pfnPreMinidumpCallback = PosixPreMinidumpCallback;
	#endif

		CFmtStrN< 128 > pchVersion( "%d", build_number( ) );
		Msg( "Using Breakpad minidump system. Version: %s AppID: %u\n", pchVersion.Get( ), BreakpadAppId );

		// We can filter various crash dumps differently in the Socorro backend code:
		//    Steam/min/web/crash_reporter/socorro/scripts/config/collectorconfig.py
		SteamAPI_SetBreakpadAppID( BreakpadAppId );
		SteamAPI_UseBreakpadCrashHandler( pchVersion, __DATE__, __TIME__, bFullMemoryDump, pvMiniDumpContext, pfnPreMinidumpCallback );

		// Tell errorText class if this is dedicated server.
		errorText.m_bIsDedicatedServer = bDedicated;
	}
#endif	  // NO_STEAM

	MinidumpUserStreamInfoSetHeader( "%sLaunching \"%s\"\n", ( bDedicated ? "DedicatedServerAPI " : "" ), CommandLine( )->GetCmdLine( ) );

	return initState;
}

void ClearIOStates( void )
{
#ifndef SWDS
	if ( g_ClientDLL ) g_ClientDLL->IN_ClearStates( );
#endif
}

extern "C" void __cdecl FailSafe( unsigned int uStructuredExceptionCode, struct _EXCEPTION_POINTERS *pExceptionInfo );
extern "C" void __cdecl WriteSteamMiniDumpWithComment( unsigned int uStructuredExceptionCode, struct _EXCEPTION_POINTERS *pExceptionInfo, const char *pszFilenameSuffix )
{
	SteamAPI_WriteMiniDump( uStructuredExceptionCode, pExceptionInfo, build_number( ) );
}

//-----------------------------------------------------------------------------
//
// Main engine interface exposed to launcher
//
//-----------------------------------------------------------------------------
class CEngineAPI : public CTier3AppSystem< IEngineAPI >
{
	typedef CTier3AppSystem< IEngineAPI > BaseClass;

public:
	virtual bool		Connect( CreateInterfaceFn factory );
	virtual void		Disconnect( );
	virtual void	       *QueryInterface( const char *pInterfaceName );
	virtual InitReturnVal_t Init( );
	virtual void		Shutdown( );

	// This function must be called before init
	virtual void SetStartupInfo( StartupInfo_t &info );

	virtual int Run( );

	// Sets the engine to run in a particular editor window
	virtual void SetEngineWindow( void *hWnd );

	// Posts a console command
	virtual void PostConsoleCommand( const char *pConsoleCommand );

	// Are we running the simulation?
	virtual bool IsRunningSimulation( ) const;

	// Start/stop running the simulation
	virtual void ActivateSimulation( bool bActive );

	// Reset the map we're on
	virtual void SetMap( const char *pMapName );

	bool MainLoop( );

	int RunListenServer( );

	uint32 GetEngineVersion( );

private:
	// Hooks a particular mod up to the registry
	void SetRegistryMod( const char *pModName );

	// One-time setup, based on the initially selected mod
	// FIXME: This should move into the launcher!
	bool OnStartup( void *pInstance, const char *pStartupModName );
	void OnShutdown( );

	// Initialization, shutdown of a mod.
	bool GameInit( const char *pModName, const char *pGameDir );
	void ModShutdown( );

	// Initializes, shuts down the registry
	bool InitRegistry( const char *pModName );
	void ShutdownRegistry( );

	// Handles there being an error setting up the video mode
	InitReturnVal_t HandleSetModeError( );

	// Purpose: Message pump when running stand-alone
	void PumpMessages( );

	// Purpose: Message pump when running with the editor
	void PumpMessagesEditMode( bool &bIdle, long &lIdleCount );

	// Activate/deactivates edit mode shaders
	void ActivateEditModeShaders( bool bActive );

private:
	bool	      m_bRunningSimulation;
	StartupInfo_t m_StartupInfo;
};

static CEngineAPI s_EngineAPI;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CEngineAPI, IEngineAPI, VENGINE_LAUNCHER_API_VERSION, s_EngineAPI );

void *CEngineAPI::QueryInterface( const char *pInterfaceName )
{
	// Loading the engine DLL mounts *all* engine interfaces
	CreateInterfaceFn factory = Sys_GetFactoryThis( );    // This silly construction is necessary
	return factory( pInterfaceName, NULL );		      // to prevent the LTCG compiler from crashing.
}

//-----------------------------------------------------------------------------
// Sets startup info
//-----------------------------------------------------------------------------
void CEngineAPI::SetStartupInfo( StartupInfo_t &info )
{
	// Setup and write out steam_appid.txt before we launch
	bool	       bDedicated = false;    // Dedicated comes through CDedicatedServerAPI
	eSteamInfoInit steamInfo  = Sys_TryInitSteamInfo( this, g_SteamInfIDVersionInfo, info.m_pInitialMod, info.m_pBaseDirectory, bDedicated );

					      // Copy off all the startup info
	m_StartupInfo = info;

	if ( steamInfo != eSteamInfo_Initialized ) {
		// Try again with filesystem available. This is commonly needed for SDK mods which need the filesystem to find
		// their steam.inf, due to mounting SDK search paths.
		steamInfo = Sys_TryInitSteamInfo( this, g_SteamInfIDVersionInfo, info.m_pInitialMod, info.m_pBaseDirectory, bDedicated );
		Assert( steamInfo == eSteamInfo_Initialized );
		if ( steamInfo != eSteamInfo_Initialized ) Warning( "Failed to find steam.inf or equivalent steam info. May not have proper information to connect to Steam.\n" );
	}

	CONST_IF( IsPC( ) ) { g_pFileSystem->EnableWhitelistFileTracking( false, false, false ); }
}

//-----------------------------------------------------------------------------
// Connect, disconnect
//-----------------------------------------------------------------------------
bool CEngineAPI::Connect( CreateInterfaceFn factory )
{
	// Store off the app system factory...
	// g_AppSystemFactory = factory;

	if ( !BaseClass::Connect( factory ) ) return false;

	g_pFileSystem = g_pFullFileSystem;
	if ( !g_pFileSystem ) return false;

	g_pFileSystem->SetWarningFunc( Warning );

	g_pLauncherMgr = ( ILauncherMgr * )factory( GLFWMGR_INTERFACE_VERSION, NULL );

	return true;
}

void CEngineAPI::Disconnect( )
{
	g_pFileSystem = NULL;
	BaseClass::Disconnect( );
	// g_AppSystemFactory = NULL;
}

InitReturnVal_t CEngineAPI::Init( )
{

	if ( CommandLine( )->FindParm( "-sv_benchmark" ) != 0 ) Plat_SetBenchmarkMode( true );

	InitReturnVal_t nRetVal = BaseClass::Init( );
	if ( nRetVal != INIT_OK ) return nRetVal;

	m_bRunningSimulation = false;

	VideoMode_Create( );

	SetupFPUControlWord( );
	// One-time setup
	// FIXME: OnStartup + OnShutdown should be removed + moved into the launcher
	// or the launcher code should be merged into the engine into the code in OnStartup/OnShutdown
	if ( !OnStartup( m_StartupInfo.m_pInstance, m_StartupInfo.m_pInitialMod ) ) return HandleSetModeError( );

	return INIT_OK;
}
void CEngineAPI::Shutdown( )
{
	VideoMode_Destroy( );
	BaseClass::Shutdown( );
	;
}

void CEngineAPI::SetEngineWindow( void *hWnd )
{
	//

	game->InputDetachFromGameWindow( );

	//
}

static void StaticRunListenServer( void *arg )
{
	TracyMessageL( "s_EngineAPI.RunListenServer; IsDebugSession()" );
	*( int * )arg = s_EngineAPI.RunListenServer( );
}

int CEngineAPI::Run( )
{
	TracyMessageL( "EngineAPI::Run" );
	SetMiniDumpFunction( &WriteSteamMiniDumpWithComment );

	bool noMinidumps = CommandLine( )->FindParm( "-nominidumps" );
	if ( !noMinidumps ) MinidumpSetUnhandledExceptionFunction( WriteSteamMiniDumpWithComment );

	if ( !Plat_IsInDebugSession( ) && !noMinidumps ) {
		int nRetVal = RUN_OK;
		CatchAndWriteMiniDumpForVoidPtrFn( StaticRunListenServer, &nRetVal, true );
		return nRetVal;
	} else {
		return RunListenServer( );
	}
}

void CEngineAPI::PostConsoleCommand( const char *pConsoleCommand ) { throw std::logic_error( "Not implemented" ); }

bool CEngineAPI::IsRunningSimulation( ) const { return ( eng->GetState( ) == IEngine::DLL_ACTIVE ); }

void CEngineAPI::ActivateSimulation( bool bActive )
{
	if ( ( eng->GetState( ) != IEngine::DLL_ACTIVE ) && ( eng->GetState( ) != IEngine::DLL_PAUSED ) ) return;

	bool bCurrentlyActive = ( eng->GetState( ) != IEngine::DLL_PAUSED );
	if ( bActive == bCurrentlyActive ) return;

	// FIXME: Should attachment/detachment be part of the state machine in IEngine?
	if ( !bActive ) {
		eng->SetNextState( IEngine::DLL_PAUSED );

		// Detach input from the previous editor window
		game->InputDetachFromGameWindow( );
	} else {
		eng->SetNextState( IEngine::DLL_ACTIVE );

		// Start accepting input from the new window
		// FIXME: What if the attachment fails?
		game->InputAttachToGameWindow( );
	}
}

void CEngineAPI::SetMap( const char *pMapName )
{
	//
}

bool CEngineAPI::MainLoop( )
{
	bool bIdle	= true;
	long lIdleCount = 0;

	// Main message pump
	while ( true ) {
		// Pump messages unless someone wants to quit
		if ( eng->GetQuitting( ) != IEngine::QUIT_NOTQUITTING ) {
			// We have to explicitly stop the profiler since otherwise symbol
			// resolution doesn't work correctly.
			// StopGProfiler( );
			if ( eng->GetQuitting( ) != IEngine::QUIT_TODESKTOP ) return true;
			return false;
		}

		// Pump the message loop
		if ( !InEditMode( ) ) PumpMessages( );
		else PumpMessagesEditMode( bIdle, lIdleCount );

		// Run engine frame + hammer frame
		if ( !InEditMode( ) ) {
			VCRSyncToken( "Frame" );

			// Deactivate edit mode shaders
			// ActivateEditModeShaders( false );

			eng->Frame( );

			// // Reactivate edit mode shaders (in Edit mode only...)
			// ActivateEditModeShaders( true );
		}

		// if (InEditMode()) {
		// 	g_pHammer->RunFrame();
		// }
	}

	return false;
}

int CEngineAPI::RunListenServer( )
{
	//
	// NOTE: Systems set up here should depend on the mod
	// Systems which are mod-independent should be set up in the launcher or Init()
	//

	// Innocent until proven guilty
	int nRunResult = RUN_OK;

	// Happens every time we start up and shut down a mod
	if ( GameInit( m_StartupInfo.m_pInitialMod, m_StartupInfo.m_pInitialGame ) ) {
		CModAppSystemGroup modAppSystemGroup( false, m_StartupInfo.m_pParentAppSystemGroup );

		// Store off the app system factory...
		g_AppSystemFactory = modAppSystemGroup.GetFactory( );

		nRunResult = modAppSystemGroup.Run( );

		g_AppSystemFactory = NULL;

		// Shuts down the mod
		ModShutdown( );

		// Disconnects from the editor window
		videomode->SetGameWindow( NULL );
	}

	// Closes down things that were set up in OnStartup
	// FIXME: OnStartup + OnShutdown should be removed + moved into the launcher
	// or the launcher code should be merged into the engine into the code in OnStartup/OnShutdown
	OnShutdown( );

	return nRunResult;
}

void CEngineAPI::SetRegistryMod( const char *pModName )
{
	//
}

bool CEngineAPI::OnStartup( void *pInstance, const char *pStartupModName )
{
// This fixes a bug on certain machines where the input will
// stop coming in for about 1 second when someone hits a key.
// (true means to disable priority boost)
#ifdef WIN32
	if ( IsPC( ) ) SetThreadPriorityBoost( GetCurrentThread( ), true );
#endif

	// FIXME: Turn videomode + game into IAppSystems?

	// Try to create the window
	COM_TimestampedLog( "game->Init" );

	// This has to happen before CreateGameWindow to set up the instance
	// for use by the code that creates the window
	if ( !game->Init( pInstance ) ) goto onStartupError;

	// Try to create the window
	COM_TimestampedLog( "videomode->Init" );

	// This needs to be after Shader_Init and registry->Init
	// This way mods can have different default video settings
	if ( !videomode->Init( ) ) goto onStartupShutdownGame;

	// We need to access the registry to get various settings (specifically,
	// InitMaterialSystemConfig requires it).
	if ( !InitRegistry( pStartupModName ) ) goto onStartupShutdownVideoMode;

	// materials->ModInit();

	// Setup the material system config record, CreateGameWindow depends on it
	// (when we're running stand-alone)
	// InitMaterialSystemConfig( InEditMode() );

	ShutdownRegistry( );
	return true;

// Various error conditions
onStartupShutdownVideoMode:
	videomode->Shutdown( );

onStartupShutdownGame:
	game->Shutdown( );

onStartupError:
	return false;
}

void CEngineAPI::OnShutdown( )
{
	if ( videomode ) videomode->Shutdown( );

	// Shut down the game
	game->Shutdown( );

	materials->ModShutdown( );
}

bool CEngineAPI::GameInit( const char *pModName, const char *pGameDir )
{

	host_parms.mod	= COM_StringCopy( GetModDirFromPath( pModName ) );
	host_parms.game = COM_StringCopy( pGameDir );

	const auto factory = Sys_GetFactory( "config.dll" );
	g_EngineRenderer->PreInit( factory );

	bool bWindowed = true;

	int width;
	int height;
	int refreshrate;
	game->GetDesktopInfo( width, height, refreshrate );

	if ( !videomode || !videomode->CreateGameWindow( width / 2, height / 2, bWindowed ) ) return false;

	return true;
}

void CEngineAPI::ModShutdown( )
{
	COM_StringFree( host_parms.mod );
	COM_StringFree( host_parms.game );

	// Stop accepting input from the window
	game->InputDetachFromGameWindow( );

	ShutdownRegistry( );
}

bool CEngineAPI::InitRegistry( const char *pModName )
{
	//
	// if ( IsPC( ) ) {
	// 	char szRegSubPath[ MAX_PATH ];
	// 	Q_snprintf( szRegSubPath, sizeof( szRegSubPath ), "%s\\%s", "Source", pModName );
	// 	return registry->Init( szRegSubPath );
	// }
	// return true;
	//
	return true;
}

void CEngineAPI::ShutdownRegistry( )
{
	// if ( IsPC() )
	// {
	// 	registry->Shutdown( );
	// }
}

void CEngineAPI::PumpMessages( )
{
	// This message pumping happens in SDL if SDL is enabled.
	MSG msg;
	while ( PeekMessage( &msg, NULL, 0, 0, PM_REMOVE ) ) {
		TranslateMessage( &msg );
		DispatchMessage( &msg );
	}

	// Get input from attached devices
	g_pInputSystem->PollInputState( );

	CONST_IF( IsX360( ) )
	{
		// handle Xbox system messages
		XBX_ProcessEvents( );
	}

	// NOTE: Under some implementations of Win9x,
	// dispatching messages can cause the FPU control word to change
	CONST_IF( IsPC( ) ) SetupFPUControlWord( );

	game->DispatchAllStoredGameMessages( );

	CONST_IF( IsPC( ) )
	{
		static bool s_bFirstRun = true;
		if ( s_bFirstRun ) {
			s_bFirstRun = false;

			MoveConsoleWindowToFront( );
		}
	}
}

void CEngineAPI::PumpMessagesEditMode( bool &bIdle, long &lIdleCount ) { throw std::logic_error( "Not implemented" ); }

void CEngineAPI::ActivateEditModeShaders( bool bActive ) { throw std::logic_error( "Not implemented" ); }

uint32 CEngineAPI::GetEngineVersion( ) { return CONF_VERSION_ENGINE; }

InitReturnVal_t CEngineAPI::HandleSetModeError( )
{
	// show an error, see if the user wants to restart
	if ( CommandLine( )->FindParm( "-safe" ) ) {
		Sys_MessageBox( "Failed to set video mode.\n\nThis game has a minimum requirement of DirectX 7.0 compatible hardware.\n", "Video mode error", false );
		return INIT_FAILED;
	}

	if ( CommandLine( )->FindParm( "-autoconfig" ) ) {
		if ( Sys_MessageBox( "Failed to set video mode - falling back to safe mode settings.\n\nGame will now restart with the new video settings.", "Video - safe mode fallback", true ) ) {
			CommandLine( )->AppendParm( "-safe", NULL );
			return ( InitReturnVal_t )INIT_RESTART;
		}
		return INIT_FAILED;
	}

	if ( Sys_MessageBox( "Failed to set video mode - resetting to defaults.\n\nGame will now restart with the new video settings.", "Video mode warning", true ) ) {
		CommandLine( )->AppendParm( "-autoconfig", NULL );
		return ( InitReturnVal_t )INIT_RESTART;
	}

	return INIT_FAILED;
}

bool CModAppSystemGroup::AddLegacySystems( )
{
	// g_bUsingLegacyAppSystems = true;

	AppSystemInfo_t appSystems[] = {
		// {"soundemittersystem", SOUNDEMITTERSYSTEM_INTERFACE_VERSION},
		{ "", "" }  // Required to terminate the list
	};

	if ( !AddSystems( appSystems ) ) return false;

#if !defined( DEDICATED )
	//	if ( CommandLine()->FindParm( "-tools" ) )
	{
		AppModule_t toolFrameworkModule = LoadModule( "engine" DLL_EXT_STRING );

		// if ( !AddSystem( toolFrameworkModule, VTOOLFRAMEWORK_INTERFACE_VERSION ) ) return false;
	}
#endif

	return true;
}

//-----------------------------------------------------------------------------
// Instantiate all main libraries
//-----------------------------------------------------------------------------
bool CModAppSystemGroup::Create( )
{
#ifndef SWDS
	if ( !IsServerOnly( ) ) {
		if ( !ClientDLL_Load( ) ) return false;
	}
#endif

	if ( !ServerDLL_Load( IsServerOnly( ) ) ) return false;

	IClientDLLSharedAppSystems *clientSharedSystems = 0;

	if ( !IsServerOnly( ) ) {
		clientSharedSystems = ( IClientDLLSharedAppSystems * )g_ClientFactory( CLIENT_DLL_SHARED_APPSYSTEMS, NULL );
		if ( !clientSharedSystems )
			return AddLegacySystems( );
	}

	IServerDLLSharedAppSystems *serverSharedSystems = ( IServerDLLSharedAppSystems * )g_ServerFactory( SERVER_DLL_SHARED_APPSYSTEMS, NULL );
	if ( !serverSharedSystems ) {
		Assert( !"Expected both game and client .dlls to have or not have shared app systems interfaces!!!" );
		return AddLegacySystems( );
	}

	// Load game and client .dlls and build list then
	CUtlVector< AppSystemInfo_t > systems;

	int i;
	int serverCount = serverSharedSystems->Count( );
	for ( i = 0; i < serverCount; ++i ) {
		const char *dllName	  = serverSharedSystems->GetDllName( i );
		const char *interfaceName = serverSharedSystems->GetInterfaceName( i );

		AppSystemInfo_t info;
		info.m_pModuleName    = dllName;
		info.m_pInterfaceName = interfaceName;

		systems.AddToTail( info );
	}

	if ( !IsServerOnly( ) ) {
		int clientCount = clientSharedSystems->Count( );
		for ( i = 0; i < clientCount; ++i ) {
			const char *dllName	  = clientSharedSystems->GetDllName( i );
			const char *interfaceName = clientSharedSystems->GetInterfaceName( i );

			if ( ModuleAlreadyInList( systems, dllName, interfaceName ) ) continue;

			AppSystemInfo_t info;
			info.m_pModuleName    = dllName;
			info.m_pInterfaceName = interfaceName;

			systems.AddToTail( info );
		}
	}

	AppSystemInfo_t info;
	info.m_pModuleName    = "";
	info.m_pInterfaceName = "";
	systems.AddToTail( info );

	if ( !AddSystems( systems.Base( ) ) ) return false;

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Fixme, we might need to verify if the interface names differ for the client versus the server
// Input  : list -
//			*moduleName -
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CModAppSystemGroup::ModuleAlreadyInList( CUtlVector< AppSystemInfo_t > &list, const char *moduleName, const char *interfaceName )
{
	for ( int i = 0; i < list.Count( ); ++i ) {
		if ( !Q_stricmp( list[ i ].m_pModuleName, moduleName ) ) {
			if ( Q_stricmp( list[ i ].m_pInterfaceName, interfaceName ) ) Error( "Game and client .dlls requesting different versions '%s' vs. '%s' from '%s'\n", list[ i ].m_pInterfaceName, interfaceName, moduleName );
			return true;
		}
	}

	return false;
}

bool CModAppSystemGroup::PreInit( ) { return true; }

void SV_ShutdownGameDLL( );
int  CModAppSystemGroup::Main( )
{
	int nRunResult = RUN_OK;

	eng->SetQuitting( IEngine::QUIT_NOTQUITTING );

	TracyMessageL( "eng->Load" );
	COM_TimestampedLog( "eng->Load" );

	char pRootDir[ MAX_PATH ];
	V_GetCurrentDirectory( pRootDir, sizeof( pRootDir ) );
	host_parms.basedir = pRootDir;

	// Start up the game engine
	static const char engineLoadMessage[] = "Calling CEngine::Load";
	// int64		  nStartTime	      = ETWBegin( engineLoadMessage );
	TracyMessageL( "Calling CEngine::Load" );
	if ( eng->Load( false, host_parms.basedir ) ) {
#if !defined( SWDS )
		// ETWEnd( engineLoadMessage, nStartTime );
		// toolframework->ServerInit( g_ServerFactory );

		if ( s_EngineAPI.MainLoop( ) ) nRunResult = RUN_RESTART;

		// unload systems
		eng->Unload( );

		// toolframework->ServerShutdown( );
#endif
		SV_ShutdownGameDLL( );
	}

	return nRunResult;
}

void CModAppSystemGroup::PostShutdown( ) {}

void CModAppSystemGroup::Destroy( )
{
	// unload game and client .dlls
	ServerDLL_Unload( );
#ifndef SWDS
	if ( !IsServerOnly( ) ) ClientDLL_Unload( );
#endif
}
