cmake_minimum_required( VERSION 3.22 )
project( appframework )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/appframework
                     AppSystemGroup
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
