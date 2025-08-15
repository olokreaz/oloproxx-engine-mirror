cmake_minimum_required( VERSION 3.22 )
project( engine )


find_package( CURL REQUIRED )

find_package( ZLIB REQUIRED )
find_package(BZip2 REQUIRED)

find_package( Vulkan REQUIRED )
find_package( cryptopp CONFIG REQUIRED)

set_src_and_include( BASE_SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source
                     ${PUBLIC_DIR}/engine
                     ###########################
                     cvar
                     keys
                     vmodes
                     enginesingleuserfilter
                     vengineserver_impl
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
                     precache
                     console
                     checksum_engine
                     bitbuf_errorhandler
                     DownloadListGenerator
                     MapReslistGenerator
                     clockdriftmgr
                     downloadthread
                     pr_edict
                     GameEventManager
                     changeframelist
                     debugoverlay
                     )


set_src_and_include( HOST_SYS_SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/engine
                     ###########################
                     host_state
                     host_cmd
                     host_listmaps
                     host
                     sys_mainwind
                     sys_getmodes
                     sys_engine
                     sys_dll2
                     sys_dll
                     sys
                     )

set_src_and_include( NET_SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/engine
                     ###########################
                     packed_entity
                     net_chan
                     net_ws
                     net_ws_queued_packet_sender
                     download
                     dt
                     dt_localtransfer
                     dt_stack
                     dt_encode
                     dt_common_eng
                     dt_recv_decoder
                     dt_recv_eng
                     dt_send_eng
                     dt_instrumentation
                     dt_instrumentation_server
                     NetworkStringTableItem
                     networkstringtable
                     networkstringtableserver
                     networkstringtableclient
                     LocalNetworkBackdoor
                     socketcreator
                     servermsghandler
                     )

set_src_and_include( CLIENT_SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/engine
                     ###########################
                     client_pch
                     EngineSoundClient
                     cdll_engine_int
                     baseclient
                     baseclientstate
                     clientframe
                     cl_steamauth
                     cl_rcon
                     cl_main
                     cl_pred
                     cl_parse_event
                     cl_bounded_cvars
                     cl_localnetworkbackdoor
                     cl_ents_parse
                     )

set_src_and_include( SERVER_SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/engine
                     ###########################
                     server_pch
                     baseserver
                     sv_main
                     sv_plugin
                     sv_rcon
                     sv_client
                     sv_remoteaccess
                     sv_steamauth
                     sv_packedentities
                     sv_framesnapshot
                     sv_log
                     sv_filter
                     sv_precache
                     sv_ipratelimit
                     sv_ents_write
                     sv_redirect
                     )

set_src_and_include( GRAPHICS_SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source
                     ${PUBLIC_DIR}/engine
                     ###########################
                     gl_screen
                     gl_shader
                     gl_drawlights
                     gl_rmain
                     gl_draw
                     )

set_src_and_include( AUDIO_SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/audio
                     ${PUBLIC_DIR}/engine
                     ###########################
                     snd_dma
                     )

set_src_and_include( COMMON_SOURCE
                     ${BASE_DIR}/common/
                     ${BASE_DIR}/common/
                     ###########################
                     steamid
                     netmessages
                     SteamAppStartup
                     SourceAppInfo
                     )

set_src_and_include( PUBLIC_SOURCE
                     ${PUBLIC_DIR}/
                     ${PUBLIC_DIR}/
                     ###########################
                     crtmemdebug
                     XUnzip
                     XZip
                     disp_common
                     disp_powerinfo
                     dispcoll
                     dt_send
                     builddisp
                     tier0/memoverride
                     )




create_config( CONFIG_NAME engine
               VERSION 1 0 0
               CFG
               "ENGINE_NAME=\"oloproxx engine\""
               DEFINE
               "STAGING_ONLY"
               )

create_target( TARGET_NAME engine
               TARGET_TYPE dll
               NAME engine
#               VERSION 1 0 0
               SOURCE
               ${COMMON_SOURCE} ${PUBLIC_SOURCE}
               ${BASE_SOURCE} ${HOST_SYS_SOURCE} ${NET_SOURCE} ${AUDIO_SOURCE}
               ${CLIENT_SOURCE} ${GRAPHICS_SOURCE}
               ${SERVER_SOURCE}
#               ${PUBLIC_DIR}/tier0/memoverride.cpp
#               ${BASE_DIR}/common/steamid.cpp
#               ${BASE_DIR}/common/netmessages.cpp
#               ${BASE_DIR}/common/SteamAppStartup.cpp
#               ${BASE_DIR}/common/SourceAppInfo.cpp
#               ${PUBLIC_DIR}/crtmemdebug.cpp
#               ${PUBLIC_DIR}/XUnzip.cpp
#               ${PUBLIC_DIR}/XZip.cpp
#               ${PUBLIC_DIR}/disp_common.cpp
#               ${PUBLIC_DIR}/disp_powerinfo.cpp
#               ${PUBLIC_DIR}/dispcoll.cpp
#               ${PUBLIC_DIR}/dt_send.cpp
#               ${PUBLIC_DIR}/builddisp.cpp
               INSTALL_DIR bin
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE
               #[[          ]] ${PUBLIC_DIR}/engine
               #[[          ]] ${PUBLIC_DIR}/engine/audio
               #[[          ]] ${PUBLIC_DIR}/tier0
               #[[          ]] ${PUBLIC_DIR}/tier1
               #[[          ]] ${BASE_DIR}/common
               LIBS
               PRIVATE tier0 tier1 tier2 tier3 steam_api mathlib vstdlib appframework
               PRIVATE ws2_32 user32 WinInet
               PRIVATE cryptopp::cryptopp
               PRIVATE CURL::libcurl ZLIB::ZLIB BZip2::BZip2 Vulkan::Vulkan
               PUBLIC engine_config
               DEPENDS vulkanshader materialsystem unicode client server
               )

