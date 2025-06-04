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
                     socketcreator
                     zone
                     cmodel
                     
                     net_chan
                     net_ws
                     net_ws_queued_packet_sender
                     
                     dt_localtransfer
                     
                     NetworkStringTableItem
                     networkstringtable
                     LocalNetworkBackdoor
                     clockdriftmgr
                     socketcreator
                     GameEventManager
                     changeframelist
                     servermsghandler
                     
                     # Client sources
                     cl_rcon
                     cl_steamauth
                     cl_main
                     cdll_engine_int
                     client_pch
                     cl_bounded_cvars
                     cl_localnetworkbackdoor
                     
                     baseclient
                     baseclientstate
                     clientframe
                     
                     # Client Render Sources
                     v_main
                     
                     gl_drawlights
                     
                     # Server sources
                     baseserver
                     server_pch
                     sv_main
                     sv_plugin
                     sv_rcon
                     sv_client
                     sv_remoteaccess
                     sv_steamauth
                     sv_packedentities
                     )

create_target( TARGET_NAME engine
               TARGET_TYPE "dll"
               NAME engine
               VERSION 1 0 0
               SOURCE ${SOURCE}
               ${BASE_DIR}/common/steamid.cpp
               ${BASE_DIR}/common/netmessages.cpp
               ${BASE_DIR}/common/SteamAppStartup.cpp
               ${BASE_DIR}/common/SourceAppInfo.cpp
               ${PUBLIC_DIR}/tier0/memoverride.cpp
               ${PUBLIC_DIR}/crtmemdebug.cpp
               ${PUBLIC_DIR}/XUnzip.cpp
               ${PUBLIC_DIR}/XZip.cpp
               ${PUBLIC_DIR}/disp_common.cpp
               ${PUBLIC_DIR}/disp_powerinfo.cpp
               ${PUBLIC_DIR}/dispcoll.cpp
#               ${PUBLIC_DIR}/dispcoll_common.cpp
               ${PUBLIC_DIR}/builddisp.cpp
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE
               #[[          ]] ${PUBLIC_DIR}/engine
               #[[          ]] ${PUBLIC_DIR}/engine/audio
               #[[          ]] ${PUBLIC_DIR}/tier0
               #[[          ]] ${PUBLIC_DIR}/tier1
               #[[          ]] ${BASE_DIR}/common
               LIBS tier0 tier1 tier2 tier3 steam_api ws2_32 user32 mathlib vstdlib appframework
               PRIVATE cryptopp::cryptopp
               PRIVATE CURL::libcurl ZLIB::ZLIB Vulkan::Vulkan
               DEPENDS vulkansystem materialsystem unicode client server config
               )