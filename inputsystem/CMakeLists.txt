cmake_minimum_required( VERSION 3.22 )
project( inputsystem )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}
                     ${PUBLIC_DIR}/inputsystem
                     ###################################
                     inputsystem
                     #                     joystick_sdl
                     #                     touch_sdl
                     key_translation
                     steamcontroller
                     novint
                     )

create_target( TARGET_NAME inputsystem
               TARGET_TYPE "dll"
               NAME inputsystem
               VERSION 1 0 0
               SOURCE ${SOURCE} ${PUBLIC_DIR}/tier0/memoverride.cpp
               INSTALL_DIR bin
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/inputsystem #[[${PUBLIC_DIR}/tier0]]
               DEFINES VERSION_SAFE_STEAM_API_INTERFACES
               LIBS tier0 tier1 tier2 vstdlib steam_api USER32
               )
