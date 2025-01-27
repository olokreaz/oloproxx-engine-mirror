#include <kernel/core.hpp>
#include <kernel/iinterface.hpp>

#include <fast_io.h>

#include <cstdio>
#include <cstdlib>
#include <print>
#include <stdexcept>
#include <unordered_map>

#define __EXTERN_INTERFACE( name ) extern oloproxx::kernel::IInterface* g_pInterface_##name;
// #define __REG_INTERFACE( name )	   { name( ).interface_name( ), &name( ) }

__EXTERN_INTERFACE( logger )
__EXTERN_INTERFACE( filesystem )

std::unordered_map< std::string_view, oloproxx::kernel::IInterface* > g_AppInterfaceManager;

void __registrate_interface( oloproxx::kernel::IInterface* pInterface )
{
	if ( !pInterface ) fast_io::io::panicln( "WTF? Interface catched nullptr, it's not normal. In this case, I suggest removing your OS." );
	g_AppInterfaceManager[ pInterface->interface_name( ) ] = pInterface;
	// fast_io::io::println( "Interface registrated: ", pInterface->interface_name( ) );
}

namespace oloproxx::kernel {
	// Initialize the engine
	API_ENGINE_KERNEL void init( int ac, const char** av )
	{
		__registrate_interface( g_pInterface_filesystem );
		__registrate_interface( g_pInterface_logger );

		for ( auto& [ interface_id, pInterface ] : g_AppInterfaceManager ) pInterface->initialize( );
	}

	API_ENGINE_KERNEL void shutdown( ) {}

	API_ENGINE_KERNEL void exit( int code, bool force )
	{
		if ( !force ) shutdown( );
		::exit( code );
	}

	API_ENGINE_KERNEL void nuke( ) { abort( ); }
}    // namespace oloproxx::kernel
