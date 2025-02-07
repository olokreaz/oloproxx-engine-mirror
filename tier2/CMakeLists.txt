cmake_minimum_required( VERSION 3.22 )
project( tier2 )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/
                     ${PUBLIC_DIR}/tier2
                     ###########################
                     #                     beamsegdraw
                     defaultfilesystem
                     #                     dmconnect
                     fileutils
                     keybindings
                     #                     camerautils
                     #                     meshutils
                     p4helpers
                     #                     renderutils
                     riff
                     #                     soundutils
                     tier2
                     util_init
                     utlstreambuffer
                     vconfig
                     keyvaluesmacros
                     )

create_target( TARGET_NAME tier2
               TARGET_TYPE "lib"
               NAME tier2
               VERSION 1 0 0
               SOURCE ${SOURCE}
               ${PUBLIC_DIR}/map_utils.cpp
               ${PUBLIC_DIR}/materialsystem/MaterialSystemUtil.cpp
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/tier2
               ${PUBLIC_DIR}/tier0
               ${PUBLIC_DIR}/tier1
               ${BASE_DIR}/common
               INCLUDE
               LIBS steam_works
               )


