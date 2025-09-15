#include <direct.h>
#include <windows.h>

#include <cassert>
#include <cstdio>

#include <fmt/core.h>

typedef int ( *LauncherMain_t )( HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow );

// hinting the nvidia driver to use the dedicated graphics card in an optimus configuration
// for more info, see: http://developer.download.nvidia.com/devzone/devcenter/gamegraphics/files/OptimusRenderingPolicies.pdf
extern "C"
{
	_declspec( dllexport ) DWORD NvOptimusEnablement = 0x00000001;
}

// same thing for AMD GPUs using v13.35 or newer drivers
extern "C"
{
	__declspec( dllexport ) int AmdPowerXpressRequestHighPerformance = 1;
}

static char *GetBaseDir( const char *pszBuffer )
{
	static char basedir[ MAX_PATH ];
	char	    szBuffer[ MAX_PATH ];
	size_t	    j;
	char	   *pBuffer = NULL;

	strcpy( szBuffer, pszBuffer );

	pBuffer = strrchr( szBuffer, '\\' );
	if ( pBuffer )
		*( pBuffer + 1 ) = '\0';

	strcpy( basedir, szBuffer );

	j = strlen( basedir );
	if ( j > 0 )
	{
		if ( ( basedir[ j - 1 ] == '\\' ) || ( basedir[ j - 1 ] == '/' ) )
			basedir[ j - 1 ] = 0;
	}

	return basedir;
}

int APIENTRY WinMain( _In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nShowCmd )
{
	auto pPath = getenv( "PATH" );

	char moduleName[ MAX_PATH ];
	char szBuffer[ 4096 ];

	if ( !GetModuleFileName( hInstance, moduleName, MAX_PATH ) )
	{
		MessageBox( 0, "Failed calling GetModuleFileName", "Launcher Error", MB_OK );
		return 0;
	}

	char *pRootDir = GetBaseDir( moduleName );

	auto buffer = fmt::format( "PATH={};{}", pRootDir, pPath );



	GetEnvironmentVariable( "PATH", szBuffer, sizeof szBuffer );

	SetEnvironmentVariable( "PATH", szBuffer );

	// _putenv( szBuffer );
	// _putenv( buffer.c_str() );


	// memset( szBuffer, 0, sizeof szBuffer );

	buffer = fmt::format( "{}\\bin\\launcher.dll", pRootDir );

	HINSTANCE hLauncher = LoadLibraryEx( buffer.c_str(  ), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH );
	if ( !hLauncher )
	{
		char *pszError;
		int err;
		FormatMessage( FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, err = GetLastError( ), MAKELANGID( LANG_NEUTRAL, SUBLANG_DEFAULT ), ( LPTSTR )&pszError, 0, NULL );

		// char szBuf[ 1024 ];
		// _snprintf( szBuf, sizeof( szBuf ), "Failed to load the launcher DLL(%d):\n\n%s\n%s", err, pszError, buffer.c_str() );
		// szBuf[ sizeof( szBuf ) - 1 ] = '\0';
		auto errMsg = fmt::format( "Failed to load the launcher DLL({}):\n\n{}\n{}", err, pszError, buffer.c_str() );
		MessageBox( 0, errMsg.c_str(  ), "Launcher Error", MB_OK );

		LocalFree( pszError );
		return 0;
	}

	LauncherMain_t main = ( LauncherMain_t )GetProcAddress( hLauncher, "LauncherMain" );
	int retVal = main( hInstance, hPrevInstance, lpCmdLine, nShowCmd );
	return retVal;
}
