cmake_minimum_required( VERSION 3.22 )
project( appframework )


if ( NOT DEFINED VSTDLIB_LIB_TYPE )
	if ( DEFINED TIIER0_SHARED )
		set( VSTDLIB_LIB_TYPE "shared" )
	else ()
		set( VSTDLIB_LIB_TYPE "static" )
	endif ()
endif ()

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/appframework
                     AppSystemGroup
                     #                     glmdisplaydb_linuxwin
                     # glmrendererinfo_osx
                     #                     posixapp
                     #                     sdlmgr
                     #                     VguiMatSysApp
                     WinApp
                     )


create_target( TARGET_NAME appframework
               TARGET_TYPE "lib"
               NAME appframework
               VERSION 1 0 0
               SOURCE ${SOURCE} ${PUBLIC_DIR}/filesystem_init.cpp
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/appframework ${PUBLIC_DIR}/tier0 ${PUBLIC_DIR}/tier1
               INCLUDE
               LIBS tier0 tier1 vstdlib
               )
