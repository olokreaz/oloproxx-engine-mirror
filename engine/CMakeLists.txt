cmake_minimum_required( VERSION 3.22 )
project( engine )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source
                     ${PUBLIC_DIR}/engine
                     ###########################
                     sys_dll
                     )

create_target( TARGET_NAME engine
               TARGET_TYPE "dll"
               NAME engine
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/
               LIBS
               )


