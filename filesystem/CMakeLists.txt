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
               ${PUBLIC_DIR}/kevvaluescompiler.cpp ${PUBLIC_DIR}/zip_utils.cpp #[[${PUBLIC_DIR}/tier0/memoverride.cpp]]
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${BASE_DIR}/common ${PUBLIC_DIR}/tier0 ${PUBLIC_DIR}/tier1
               DEFINES "SUPPORT_PACKED_STORE" "DONT_PROTECT_FILEIO_FUNCTIONS"
               LIBS tier0 vpklib tier1 tier2 vstdlib SHELL32
               )

target_compile_options( filesystem_stdio PRIVATE -Wl,--allow-duplicate-symbols )
