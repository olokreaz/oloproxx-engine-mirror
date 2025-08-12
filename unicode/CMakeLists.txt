cmake_minimum_required( VERSION 3.22 )
project( unicode )


set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/
                     
                     unicode
                     )


create_target( TARGET_NAME unicode
               TARGET_TYPE dll
               NAME unicode
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INSTALL_DIR bin
               INCLUDE_PUBLIC
               #[[          ]] ${PUBLIC_DIR}/
               #               INCLUDE_PRIVATE
               DEFINES UNICODE_EXPORTS
               LIBS appframework
               )
