cmake_minimum_required( VERSION 3.22 )
project( server )

find_package( Vulkan REQUIRED )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/
                     gameinterface
                     )


create_target( TARGET_NAME server
               TARGET_TYPE dll
               NAME server
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INSTALL_DIR game/bin
               INCLUDE_PUBLIC
               #[[          ]] ${PUBLIC_DIR}/
               INCLUDE_PRIVATE
               #[[          ]] ${PUBLIC_DIR}/tier0
               #[[          ]] ${PUBLIC_DIR}/tier1
               #[[          ]] ${BASE_DIR}/common
               LIBS
               PRIVATE appframework
               PRIVATE tier0 tier1 tier2
               )
