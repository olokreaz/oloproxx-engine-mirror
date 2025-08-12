cmake_minimum_required( VERSION 3.22 )
project( client )

find_package( Vulkan REQUIRED )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/client
                     cdll_client_int
                     clientsteamcontext
                     )


create_target( TARGET_NAME client
               TARGET_TYPE dll
               NAME client
               VERSION 1 0 0
               SOURCE ${SOURCE}
               ${PUBLIC_DIR}/tier0/memoverride.cpp
               ${PUBLIC_DIR}/crtmemdebug.cpp
               INSTALL_DIR game/bin
               INCLUDE_PUBLIC
               #[[          ]] ${PUBLIC_DIR}/
               INCLUDE_PRIVATE
               #[[          ]] ${PUBLIC_DIR}/tier0
               #[[          ]] ${PUBLIC_DIR}/tier1
               #[[          ]] ${BASE_DIR}/common
               DEFINES VERSION_SAFE_STEAM_API_INTERFACES
               LIBS
               PRIVATE tier0 tier1 tier2 tier3 mathlib vstdlib
               PRIVATE steam_api
               PRIVATE appframework
               
               )
