cmake_minimum_required( VERSION 3.22 )
project( launcher )


set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/
                     
                     cmaterialsystem
                     )


create_target( TARGET_NAME materialsystem
               TARGET_TYPE dll
               NAME materialsystem
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INCLUDE_PUBLIC
               #[[          ]] ${PUBLIC_DIR}/
               INCLUDE_PRIVATE
               #[[          ]] ${PUBLIC_DIR}/tier0
               #[[          ]] ${BASE_DIR}/common
               #[[          ]] ${PUBLIC_DIR}/materialsystem
               LIBS PRIVATE tier0 tier1 tier2 appframework
               DEPENDS vulkanbackend
               )


