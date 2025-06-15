cmake_minimum_required( VERSION 3.22 )
project( oloproxx-engine )

set( CMAKE_CXX_STANDARD 26 )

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

add_subdirectory( appframework )

add_subdirectory( tier0 )
add_subdirectory( tier1 )
add_subdirectory( tier2 )
add_subdirectory( tier3 )

add_subdirectory( mathlib )
add_subdirectory( vstdlib )
add_subdirectory( vpklib )

add_subdirectory( filesystem )
add_subdirectory( inputsystem )
add_subdirectory( materialsystem )
add_subdirectory( vulkansystem )

add_subdirectory( engine )
add_subdirectory( unicode )

add_subdirectory( game/client )
add_subdirectory( game/server )

#add_subdirectory( bitmap )

add_subdirectory( launcher )

