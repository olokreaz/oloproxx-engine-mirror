#include <core/core.hpp>

#include <cstdio>
#include <cstdlib>

namespace oloproxx_engine::core {
	// Initialize the engine
	API_ENGINE_CORE void init( )
	{
		printf( "Getting ready to initialize the engine\n" );
	}

	API_ENGINE_CORE void shutdown( )
	{
		printf( "Shutting down the engine\n" );
	}

	API_ENGINE_CORE int& exit_code( )
	{
		static int code = 0;
		return code;
	}
	API_ENGINE_CORE void exit( bool force )
	{
		if ( !force ) shutdown( );
		::exit( exit_code( ) );
	}

}    // namespace oloproxx_engine::core
