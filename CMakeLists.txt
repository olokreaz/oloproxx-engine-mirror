cmake_minimum_required( VERSION 3.22 )
project( oloproxx-engine )

include( cmake/engine/package.cmake )
include( cmake/engine/source.cmake )

add_subdirectory( oloproxx-libs/all )

#[[ ============== FIXED_CONTAINERS ============== ]]
find_package( fixed_string CONFIG REQUIRED )
find_package( fixed_containers CONFIG REQUIRED )

find_package( alpaca REQUIRED CONFIG )

#[[ ============== PARSER/FORMATER ============== ]]
find_package( ctre CONFIG REQUIRED )
find_package( fmt CONFIG REQUIRED )

#find_package( Threads REQUIRED )

#[[ ============== BOOST ============== ]]
find_package( boost_log CONFIG REQUIRED )
find_package( boost_thread CONFIG REQUIRED )
find_package( boost_fiber CONFIG REQUIRED )
find_package( boost_asio CONFIG REQUIRED )
#find_package( boost_filesystem CONFIG REQUIRED )

#[[ ============== IO ============== ]]
find_package( llfio CONFIG REQUIRED )

if ( OX_LLFIO_LIB_SHARED )
	set( LLFIO_LIB llfio::dl )
else ()
	set( LLFIO_LIB llfio::hl )
endif ()

#[[ ++++ Kernel ++++ ]]

create_target( TARGET_NAME engine-kernel
               TARGET_TYPE lib
               NAME engine-kernel
               VERSION 1 0 0
               SOURCE ${SOURCE_ENGINE_KERNEL}
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine
               TESTS filesystem
               LIBS alpaca::alpaca fixed_string::fixed_string ctre::ctre ${LLFIO_LIB}
               PRIVATE steam_works
               PUBLIC fixed_containers::fixed_containers fmt::fmt-header-only
               PUBLIC Boost::log Boost::filesystem Boost::thread Boost::asio Boost::fiber
               )

create_target( TARGET_NAME engine-serialization
               TARGET_TYPE lib
               NAME engine-serialization
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/serialization
               LIBS
               PRIVATE engine-kernel
               PRIVATE alpaca::alpaca fixed_containers::fixed_containers fmt::fmt-header-only Boost::asio
               )

#[[ ++++ GAME NETWORKING ++++ ]]

find_package( GameNetworkingSockets CONFIG REQUIRED )
# GameNetworkingSockets::shared GameNetworkingSockets::static GameNetworkingSockets::GameNetworkingSockets GameNetworkingSockets::GameNetworkingSockets_s )

if ( OX_GAME_NETWORKING_LIB_SHARED )
	set( GAME_NETWORKING_LIB
	     GameNetworkingSockets::shared
	     GameNetworkingSockets::GameNetworkingSockets
	     )
else ()
	set( GAME_NETWORKING_LIB
	     GameNetworkingSockets::static
	     GameNetworkingSockets::GameNetworkingSockets_s
	     )
endif ()

create_target( TARGET_NAME engine-network
               TARGET_TYPE dll
               NAME engine-network
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/network
               LIBS
               PRIVATE engine-serialization engine-kernel Boost::asio
               PRIVATE steam_works ${GAME_NETWORKING_LIB}
               )

create_target( TARGET_NAME engine-render
               TARGET_TYPE lib
               NAME engine-render
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/render
               LIBS engine-kernel
               )

create_target( TARGET_NAME engine-audio
               TARGET_TYPE lib
               NAME engine-audio
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/audio
               LIBS engine-kernel
               )

create_target( TARGET_NAME engine-input
               TARGET_TYPE lib
               NAME engine-input
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/input
               )

create_target( TARGET_NAME engine-physics
               TARGET_TYPE lib
               NAME engine-physics
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/physics
               )

create_target( TARGET_NAME engine-script
               TARGET_TYPE lib
               NAME engine-script # JIT machine
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/script
               )

create_target( TARGET_NAME engine-console
               TARGET_TYPE lib
               NAME engine-console
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/console
               )

create_target( TARGET_NAME engine-ai
               TARGET_TYPE lib
               NAME engine-ai
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/ai
               )
