cmake_minimum_required( VERSION 3.22 )
project( oloproxx-engine )

include( cmake/config.cmake )

set( CMAKE_CXX_STANDARD 26 )
set( CMAKE_C_STANDARD 23 )

add_subdirectory( oloproxx-libs/all )

set( BASE_DIR ${CMAKE_CURRENT_SOURCE_DIR} )
set( PUBLIC_DIR ${BASE_DIR}/include )

add_subdirectory( tier0 )
add_subdirectory( tier1 )
add_subdirectory( tier2 )
add_subdirectory( tier3 )

add_subdirectory( appframework )

add_subdirectory( mathlib )
add_subdirectory( vstdlib )
add_subdirectory( vpklib )
add_subdirectory( vtf )

add_subdirectory( compiler )

add_subdirectory( bitmap )

add_subdirectory( filesystem )
add_subdirectory( inputsystem )
add_subdirectory( materialsystem )
add_subdirectory( shadervkapi )

add_subdirectory( engine )
add_subdirectory( unicode )

add_subdirectory( launcher )

add_subdirectory( game/client )
add_subdirectory( game/server )

add_subdirectory( launcher_main )

install_file(
	INSTALL_DIR game
	DIRECTORY ${GAME_SOURCE_DIR}/data/game
	FILES     ${GAME_SOURCE_DIR}/steam.inf ${GAME_SOURCE_DIR}/gameinfo.txt
	)
