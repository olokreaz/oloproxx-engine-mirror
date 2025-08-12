cmake_minimum_required( VERSION 3.22 )
project( compiler )


set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/compiler
                     compiler
                     code_cpp
                     code_glsl
                     )

create_target( TARGET_NAME compiler
               TARGET_TYPE dll
               NAME compiler
               VERSION 1 0 0
               SOURCE ${SOURCE}
               # INSTALL_DIR bin
               INCLUDE_PUBLIC ${PUBLIC_DIR}/
               INCLUDE_PRIVATE
                        ${PUBLIC_DIR}/include/
                        ${PUBLIC_DIR}/tier0
                        ${PUBLIC_DIR}/tier1
                        ${PUBLIC_DIR}/tier2
               DEFINES
               LIBS
               PRIVATE tier0 tier1 tier2 appframework
               PRIVATE ${CLANG_ALL_LIB}
               )
