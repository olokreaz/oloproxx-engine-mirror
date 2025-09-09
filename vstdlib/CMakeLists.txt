cmake_minimum_required( VERSION 3.22 )
project( vstdlib CXX ASM )


if ( NOT DEFINED VSTDLIB_LIB_TYPE )
	if ( DEFINED TIIER0_SHARED )
		set( VSTDLIB_LIB_TYPE "shared" )
	else ()
		set( VSTDLIB_LIB_TYPE "static" )
	endif ()
endif ()

enable_language( ASM )

set( CMAKE_ASM_COMPILER "clang" )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/vstdlib
                     coroutine
                     cvar
                     jobthread
                     KeyValuesSystem
                     processutils
                     random
                     vcover
                     # coroutine_win64 | |
                     # getstackptr64   | V
                     )


create_target( TARGET_NAME vstdlib
               TARGET_TYPE dll
               NAME vstdlib
               VERSION 1 0 0
               SOURCE ${SOURCE} #[[./source/coroutine_win64.cpp]] ./source/coroutine_win64.s ./source/getstackptr64.s
               INSTALL_DIR bin
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/vstdlib ${PUBLIC_DIR}/tier0 ${PUBLIC_DIR}/tier1
               DEFINES
               LIBS PRIVATE tier0 tier1
               )

set_source_files_properties(
	./coroutine_win64.s
	./getstackptr64.s
	PROPERTIES LANGUAGE ASM
	COMPILE_FLAGS ""
	COMPILE_DEFINITIONS ""
	)

target_link_options( vstdlib PRIVATE -Wl,--allow-duplicate-symbols )
#target_link_options( vstdlib PRIVATE -Wl,/force:multiple )