cmake_minimum_required( VERSION 3.22 )
project( launcher )


set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/
                     launcher
                     reslistgenerator
                     )


create_target( TARGET_NAME launcher
               TARGET_TYPE dll
               NAME launcher
               VERSION 1 0 0
               INSTALL_DIR bin
               
               SOURCE ${SOURCE}
               INSTALL_DIR bin
               INCLUDE_PRIVATE ${PUBLIC_DIR}/tier0 ${BASE_DIR}/common
               LIBS
               PRIVATE steam_works
               PRIVATE ws2_32
               PRIVATE tier0 tier1 tier2 tier3
               PRIVATE appframework filesystem_stdio
               DEPENDS engine inputsystem
               )

