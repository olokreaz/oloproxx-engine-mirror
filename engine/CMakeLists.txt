cmake_minimum_required( VERSION 3.22 )
project( engine )


find_package( CURL REQUIRED )
find_package( ZLIB REQUIRED )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source
                     ${PUBLIC_DIR}/engine
                     ###########################
                     #                     sys_dll
                     #                     sys_dll2
                     #                     sys_engine
                     #                     sys_mainwind
                     #                     igame iengine
                     #                     filesystem_engine
                     
                     cdll_engine_int
                     vmodes
                     sys_mainwind
                     sys_getmodes
                     sys_engine
                     sys_dll2
                     sys_dll
                     sys
                     #                     sv_main
                     #                     modes
                     keys
                     ivideomode
                     igame
                     iengine
                     host
                     filesystem_engine
                     common
                     cl_steamauth
                     cl_main
                     cdll_engine_int
                     
                     client_pch
                     
                     host_state
                     host_cmd
                     
                     bugreporter
                     
                     #                     sv_steamauth
                     )

create_target( TARGET_NAME engine
               TARGET_TYPE "dll"
               NAME engine
               VERSION 1 0 0
               SOURCE ${SOURCE}
               ${PUBLIC_DIR}/tier0/memoverride.cpp
               ${BASE_DIR}/common/steamid.cpp
               ${BASE_DIR}/common/SteamAppStartup.cpp
               ${BASE_DIR}/common/SourceAppInfo.cpp
               ${PUBLIC_DIR}/crtmemdebug.cpp
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/engine ${PUBLIC_DIR}/tier0 ${PUBLIC_DIR}/tier1 ${BASE_DIR}/common
               LIBS tier0 tier1 tier2 tier3 steam_api ws2_32 user32 mathlib vstdlib appframework
               PRIVATE CURL::libcurl ZLIB::ZLIB
               DEPENDS vulkansystem materialsystem
               )