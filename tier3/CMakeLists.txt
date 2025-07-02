cmake_minimum_required( VERSION 3.22 )
project( tier3 )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/
                     ${PUBLIC_DIR}/tier3
                     ###########################
                     tier3
                     )

create_target( TARGET_NAME tier3
               TARGET_TYPE "lib"
               NAME tier3
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/tier3
               LIBS tier0 tier1
               )


