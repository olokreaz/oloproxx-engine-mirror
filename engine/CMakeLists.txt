cmake_minimum_required( VERSION 3.22 )
project( engine )


find_package( CURL REQUIRED )
find_package( ZLIB REQUIRED )

find_package( Vulkan REQUIRED )
find_package(cryptopp CONFIG REQUIRED)

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source
                     ${PUBLIC_DIR}/engine
                     ###########################
                     sys_mainwind
                     sys_getmodes
                     sys_engine
                     sys_dll2
                     sys_dll
                     sys
                     cvar
                     
                     keys
                     vmodes
                     
                     host_state
                     host_cmd
                     host
                     
                     ivideomode
                     igame
                     iengine
                     
                     filesystem_engine
                     
                     common
                     randomstream
                     toolframework
                     enginethreads
                     bugreporter
                     modelloader
                     cmd
                     
                     NetworkStringTableItem
                     networkstringtable
                     LocalNetworkBackdoor
                     
                     GameEventManager
                     
                     # Client sources
                     cl_steamauth
                     cl_main
                     cdll_engine_int
                     client_pch
                     
                     # Client Render Sources
                     v_main
                     
                     
                     # Server sources
                     server_pch
                     sv_main
                     cl_rcon
                     sv_plugin
                     sv_rcon
                     sv_client
                     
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
               ${BASE_DIR}/common/netmessages.cpp
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE
               #[[          ]] ${PUBLIC_DIR}/engine
               #[[          ]] ${PUBLIC_DIR}/tier0
               #[[          ]] ${PUBLIC_DIR}/tier1
               #[[          ]] ${BASE_DIR}/common
               LIBS tier0 tier1 tier2 tier3 steam_api ws2_32 user32 mathlib vstdlib appframework
               PRIVATE cryptopp::cryptopp
               PRIVATE CURL::libcurl ZLIB::ZLIB Vulkan::Vulkan
               DEPENDS vulkansystem materialsystem unicode client server config
               )