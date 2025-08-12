cmake_minimum_required( VERSION 3.22 )
project( launcher )

add_subdirectory( shaderlib )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/
                     
                     
                     colorspace
                     occlusionquerymgr
                     materialsystem_global
                     ctexturecompositor
                     cmatlightmaps
                     texturemanager
                     ctexture
                     
                     imagepacker
                     shadersystem
                     morph
                     CColorCorrection
                     CMaterialSubRect
                     cmatnullrendercontext
                     cmaterial_queuefriendly
                     cmaterial
                     cmaterialvar
                     cmatrendercontext
                     cmaterialdict
                     cmaterialsystem
                     cmatqueuedrendercontext
                     )


create_target( TARGET_NAME materialsystem
               TARGET_TYPE dll
               NAME materialsystem
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INSTALL_DIR bin
               INCLUDE_PUBLIC
               #[[          ]] ${PUBLIC_DIR}/
               INCLUDE_PRIVATE
               #[[          ]] ${PUBLIC_DIR}/tier0
               #[[          ]] ${PUBLIC_DIR}/tier1
               #[[          ]] ${BASE_DIR}/common
               #[[          ]] ${PUBLIC_DIR}/materialsystem
               LIBS
               PRIVATE tier0 tier1 tier2
               PRIVATE appframework bitmap vtf shaderlib
               DEPENDS vulkanshader
               )


