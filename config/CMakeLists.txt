cmake_minimum_required( VERSION 3.22 )
project( config )

find_package( Tracy CONFIG REQUIRED )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/
                     iconfig
                     client_config
                     general_config
                     server_config
                     )


create_target( TARGET_NAME config
               TARGET_TYPE dll
               NAME config
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INCLUDE_PUBLIC
               #[[          ]] ${PUBLIC_DIR}/
               INCLUDE_PRIVATE
               #[[          ]] ${PUBLIC_DIR}/config
               #[[          ]] ${PUBLIC_DIR}/tier0
               #[[          ]] ${PUBLIC_DIR}/tier1
               #[[          ]] ${PUBLIC_DIR}/tier2
               LIBS
               PRIVATE appframework
               PRIVATE tier0 tier1 tier2 tier3
               PRIVATE Tracy::TracyClient
               DEFINES
               )
