#include <kernel/commandline.hpp>
#include <kernel/core.hpp>
#include <kernel/iinterface.hpp>
#include <kernel/reporter.hpp>

#include <fast_io.h>

#include <cstdio>
#include <cstdlib>
#include <print>
#include <stdexcept>
#include <unordered_map>

#define __EXTERN_INTERFACE( name ) extern IInterface* g_pInterface_##name;
#define __REG_INTERFACE( name )	   __registrate_interface( g_pInterface_##name )
// #define __REG_INTERFACE( name )	   { name( ).interface_name( ), &name( ) }

__EXTERN_INTERFACE( Logger )
__EXTERN_INTERFACE( FileSystem )
__EXTERN_INTERFACE( CommandLine )
__EXTERN_INTERFACE( Report )

std::unordered_map< std::string_view, IInterface* > g_AppInterfaceManager;

void __registrate_interface( IInterface* pInterface )
{
	if ( !pInterface ) fast_io::io::panicln( "WTF? Interface catched nullptr, it's not normal. In this case, I suggest removing your OS." );
	g_AppInterfaceManager[ pInterface->interface_name( ) ] = pInterface;
	// fast_io::io::println( "Interface registrated: ", pInterface->interface_name( ) );
}

API_ENGINE_KERNEL void oloproxx::kernel::init( const char* cmdline )
{
	__REG_INTERFACE( FileSystem );
	__REG_INTERFACE( CommandLine );
	__REG_INTERFACE( Report );
	__REG_INTERFACE( Logger );

	CommandLine( ).CreateCommandLine( cmdline );

	Report( ).Msg( "Start initialize engine\n" );

	for ( const auto& pInterface : g_AppInterfaceManager | std::views::values ) {
		Report( ).Msg( "Initialize interface: {}\n", pInterface->interface_name( ) );
		if ( pInterface->initialize( ) != eInterfaceStatusInitOk ) {
			Report( ).Error( "Error initialize interface: {}", pInterface->interface_name( ) );
			oloproxx::kernel::exit( 1 );
		}
	}

	Report( ).Msg( "Finish initialize engine\n" );
	std::atexit( &oloproxx::kernel::shutdown );
}

API_ENGINE_KERNEL void oloproxx::kernel::shutdown( )
{
	for ( const auto& pInterface : g_AppInterfaceManager | std::views::values ) {
		Report( ).Msg( "Shutdown interface: {}\n", pInterface->interface_name( ) );
		pInterface->shutdown( );
	}
}

API_ENGINE_KERNEL void oloproxx::kernel::exit( int code, bool force )
{
	if ( !force ) shutdown( );
	::exit( code );
}

API_ENGINE_KERNEL void oloproxx::kernel::nuke( ) {}

//
bool g_bQuiet = false;
