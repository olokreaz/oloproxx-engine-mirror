cmake_minimum_required( VERSION 3.22 )
project( render )

find_package( glfw3 REQUIRED )


find_package( OpenImageIO CONFIG REQUIRED )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source
                     ${PUBLIC_DIR}/render
                     ###########################
                     rendermgr
                     windowmgr
                     )

create_target( TARGET_NAME render
               TARGET_TYPE "dll"
               NAME render
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/render
               LIBS glfw OpenImageIO::OpenImageIO
               DEFINES GLFW_EXPOSE_NATIVE_WIN32
               #[[*******]] PUBLIC GLFW_INCLUDE_NONE
               PRIVATE tier0 tier1
               )


