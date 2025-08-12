cmake_minimum_required( VERSION 3.22 )
project( shaderlib )


set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/shaderlib
                     shaderlib_cvar
                     ShaderDLL
                     BaseShader
                     )

create_target( TARGET_NAME shaderlib
               TARGET_TYPE "lib"
               NAME shaderlib
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INSTALL_DIR bin
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/shaderlib ${PUBLIC_DIR}/tier0 ${PUBLIC_DIR}/tier1 ${PUBLIC_DIR}/common ../source
               INCLUDE
               LIBS tier0
               DEFINES FAST_MATERIALVAR_ACCESS
               )


