cmake_minimum_required( VERSION 3.22 )
project( vtf )


set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/tier0
                     vtf
                     s3tc_decode
                     )

create_target( TARGET_NAME vtf
               TARGET_TYPE "lib"
               NAME vtf
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/vtf ${PUBLIC_DIR}/tier0 ${PUBLIC_DIR}/tier1 ${PUBLIC_DIR}/common
               INCLUDE
               LIBS tier0 tier1
               )


