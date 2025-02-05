cmake_minimum_required( VERSION 3.22 )
project( filesystem )


if ( NOT DEFINED VSTDLIB_LIB_TYPE )
	if ( DEFINED TIIER0_SHARED )
		set( VSTDLIB_LIB_TYPE "shared" )
	else ()
		set( VSTDLIB_LIB_TYPE "static" )
	endif ()
endif ()

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/
                     ${PUBLIC_DIR}/
                     basefilesystem
                     packfile
                     filetracker
                     filesystem_async
                     filesystem_stdio
                     QueuedLoader
                     )

create_target( TARGET_NAME filesystem_stdio
               TARGET_TYPE "dll"
               NAME filesystem_stdio
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/filesystem ${BASE_DIR}/common ${PUBLIC_DIR}/tier0 ${PUBLIC_DIR}/tier1
               INCLUDE
               TESTS
               LIBS
               PRIVATE tier0 tier1 tier2 vpaklib SHELL32 vstdlib
               )


target_sources( filesystem_stdio PRIVATE
                ${PUBLIC_DIR}/kevvaluescompiler.cpp
                ${PUBLIC_DIR}/zip_utils.cpp
                )