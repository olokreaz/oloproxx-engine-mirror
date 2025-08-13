cmake_minimum_required( VERSION 3.22 )
project( launcher_main )


set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/
                     main
                     )

find_package(fmt CONFIG REQUIRED)

create_target( TARGET_NAME launcher_main
               TARGET_TYPE exec
               NAME ${LAUNCHER_NAME}
               SOURCE ${SOURCE}
               INSTALL_DIR ${CMAKE_INSTALL_PREFIX}
               LIBS fmt::fmt
               DEPENDS launcher
               )
