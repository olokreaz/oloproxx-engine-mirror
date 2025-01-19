#include <kernel/core.hpp>

#include <cstdio>
#include <cstdlib>
#include <stdexcept>

#include <print>

namespace oloproxx_engine::kernel {
	// Initialize the engine
	API_ENGINE_KERNEL void init( )
	{
	}

	API_ENGINE_KERNEL void shutdown( )
	{
		printf( "Shutting down the engine\n" );
	}

	API_ENGINE_KERNEL void exit( int code, bool force )
	{
		if ( !force ) shutdown( );
		::exit( code );
	}

	API_ENGINE_KERNEL void nuke( )
	{
		__builtin_trap( );
	}
}    // namespace oloproxx_engine::core
