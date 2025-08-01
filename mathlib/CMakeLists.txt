cmake_minimum_required( VERSION 3.22 )
project( mathlib )

find_package( glm CONFIG REQUIRED )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/mathlib
                     ###############################################
                     3dnow
                     almostequal
                     anorms
                     bumpvects
                     CMakeLists
                     color_conversion
                     halton
                     IceKey
                     imagequant
                     lightdesc
                     mathlib_base
                     noisedata
                     polyhedron
                     powsse
                     quantize
                     randsse
                     simdvectormatrix
                     sparse_convolution_noise
                     spherical
                     sse
                     sse
                     sseconst
                     ssenoise
                     vector
                     vmatrix
                     glm_pch
                     )

create_target( TARGET_NAME mathlib
               TARGET_TYPE "lib"
               NAME mathlib
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/mathlib ${PUBLIC_DIR}/tier0
               DEFINES PUBLIC GLM_FORCE_SWIZZLE
               LIBS tier0 tier1
               PUBLIC glm::glm-header-only
               )
