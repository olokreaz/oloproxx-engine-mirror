cmake_minimum_required( VERSION 3.22 )
project( oloproxx-engine )

set( CMAKE_CXX_STANDARD 26 )

include( cmake/engine/package.cmake )
include( cmake/engine/source.cmake )

add_subdirectory( oloproxx-libs/all )

##[[ ============== FIXED_CONTAINERS ============== ]]
#find_package( fixed_string CONFIG REQUIRED )
#find_package( fixed_containers CONFIG REQUIRED )
#
#find_package( alpaca REQUIRED CONFIG )
#
##[[ ============== PARSER/FORMATER ============== ]]
#find_package( ctre CONFIG REQUIRED )
#find_package( fmt CONFIG REQUIRED )
#
#find_package( Threads REQUIRED )

##[[ ============== BOOST ============== ]]
#find_package( boost_log CONFIG REQUIRED )
#find_package( boost_log_setup CONFIG REQUIRED )
#find_package( boost_thread CONFIG REQUIRED )
#find_package( boost_fiber CONFIG REQUIRED )
#find_package( boost_asio CONFIG REQUIRED )
#find_package( boost_intrusive CONFIG REQUIRED )
#find_package( boost_container CONFIG REQUIRED )
##find_package( boost_stacktrace CONFIG REQUIRED )
#find_package( boost_filesystem CONFIG REQUIRED )
#

find_package( boost_process REQUIRED CONFIG )

find_path( GTL_INCLUDE_DIRS "gtl/adv_utils.hpp" )
find_path( PARALLEL_HASHMAP_INCLUDE_DIRS "parallel_hashmap/btree.h" )

set( BASE_DIR ${CMAKE_CURRENT_SOURCE_DIR} )
set( PUBLIC_DIR ${BASE_DIR}/include )

add_subdirectory( tier0 )
add_subdirectory( tier1 )
add_subdirectory( tier2 )
add_subdirectory( tier3 )
add_subdirectory( mathlib )
add_subdirectory( vstdlib )
add_subdirectory( vpklib )
add_subdirectory( filesystem )
add_subdirectory( appframework )

add_subdirectory( render )
add_subdirectory( engine )

add_subdirectory( game/client )
add_subdirectory( game/server )

add_subdirectory( unicode )
add_subdirectory( config )
#add_subdirectory( bitmap )

add_subdirectory( materialsystem )
add_subdirectory( vulkansystem )

add_subdirectory( inputsystem )

add_subdirectory( launcher )

#create_target( TARGET_NAME engine-serialization
#               TARGET_TYPE lib
#               NAME engine-serialization
#               VERSION 1 0 0
#               SOURCE source/stub.cpp
#               INCLUDE_PUBLIC include/
#               INCLUDE_PRIVATE include/engine include/engine/serialization
#               LIBS
#               PRIVATE engine-kernel
#               PRIVATE alpaca::alpaca fixed_containers::fixed_containers fmt::fmt-header-only Boost::asio
#               )
#
##[[ ++++ GAME NETWORKING ++++ ]]
#
#find_package( GameNetworkingSockets CONFIG REQUIRED )
#
#if ( OX_GAME_NETWORKING_LIB_SHARED )
#	set( GAME_NETWORKING_LIB
#	     GameNetworkingSockets::shared
#	     GameNetworkingSockets::GameNetworkingSockets
#	     )
#else ()
#	set( GAME_NETWORKING_LIB
#	     GameNetworkingSockets::static
#	     GameNetworkingSockets::GameNetworkingSockets_s
#	     )
#endif ()
#
#create_target( TARGET_NAME engine-network
#               TARGET_TYPE dll
#               NAME engine-network
#               VERSION 1 0 0
#               SOURCE source/stub.cpp
#               INCLUDE_PUBLIC include/
#               INCLUDE_PRIVATE include/engine include/engine/network
#               LIBS
#               PRIVATE engine-serialization engine-kernel Boost::asio
#               PRIVATE steam_works ${GAME_NETWORKING_LIB}
#               )
#
#create_target( TARGET_NAME engine-render
#               TARGET_TYPE lib
#               NAME engine-render
#               VERSION 1 0 0
#               SOURCE source/stub.cpp
#               INCLUDE_PUBLIC include/
#               INCLUDE_PRIVATE include/engine include/engine/render
#               LIBS engine-kernel
#               )
#
#create_target( TARGET_NAME engine-audio
#               TARGET_TYPE lib
#               NAME engine-audio
#               VERSION 1 0 0
#               SOURCE source/stub.cpp
#               INCLUDE_PUBLIC include/
#               INCLUDE_PRIVATE include/engine include/engine/audio
#               LIBS engine-kernel
#               )
#
#create_target( TARGET_NAME engine-input
#               TARGET_TYPE lib
#               NAME engine-input
#               VERSION 1 0 0
#               SOURCE source/stub.cpp
#               INCLUDE_PUBLIC include/
#               INCLUDE_PRIVATE include/engine include/engine/input
#               )
#
#create_target( TARGET_NAME engine-physics
#               TARGET_TYPE lib
#               NAME engine-physics
#               VERSION 1 0 0
#               SOURCE source/stub.cpp
#               INCLUDE_PUBLIC include/
#               INCLUDE_PRIVATE include/engine include/engine/physics
#               )
#
#create_target( TARGET_NAME engine-script
#               TARGET_TYPE lib
#               NAME engine-script # JIT machine
#               VERSION 1 0 0
#               SOURCE source/stub.cpp
#               INCLUDE_PUBLIC include/
#               INCLUDE_PRIVATE include/engine include/engine/script
#               )
#
#create_target( TARGET_NAME engine-console
#               TARGET_TYPE lib
#               NAME engine-console
#               VERSION 1 0 0
#               SOURCE source/stub.cpp
#               INCLUDE_PUBLIC include/
#               INCLUDE_PRIVATE include/engine include/engine/console
#               )
#
#create_target( TARGET_NAME engine-ai
#               TARGET_TYPE lib
#               NAME engine-ai
#               VERSION 1 0 0
#               SOURCE source/stub.cpp
#               INCLUDE_PUBLIC include/
#               INCLUDE_PRIVATE include/engine include/engine/ai
#               )

#[[
]]