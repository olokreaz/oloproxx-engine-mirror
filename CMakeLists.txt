cmake_minimum_required( VERSION 3.22 )
project( oloproxx-engine )

set( CMAKE_CXX_STANDARD 23 )

add_subdirectory( oloproxx-libs/all )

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
add_subdirectory( vtf )

add_subdirectory( bitmap )

add_subdirectory( filesystem )
add_subdirectory( inputsystem )
add_subdirectory( materialsystem )
add_subdirectory( vulkanshader )

add_subdirectory( engine )
add_subdirectory( unicode )

add_subdirectory( game/client )
add_subdirectory( game/server )

add_subdirectory( compiler )

add_subdirectory( launcher )

install_file(
	INSTALL_DIR game
	FILES
	${CMAKE_SOURCE_DIR}/steam.inf
	${CMAKE_SOURCE_DIR}/gameinfo.txt
	)