cmake_minimum_required( VERSION 3.22 )
project( bitmap )


find_package( Stb REQUIRED )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source
                     ${PUBLIC_DIR}/bitmap
                     ###########################
                     float_bm4
                     ImageByteSwap
                     colorconversion
                     float_bm
                     float_bm2
                     float_bm3
                     float_bm_bilateral_filter
                     float_cube
                     imageformat
                     psd
                     resample
                     tgaloader
                     tgawriter
                     bitmap
                     colorconversion
                     )

create_target( TARGET_NAME bitmap
               TARGET_TYPE "lib"
               NAME bitmap
               VERSION 1 0 0
               SOURCE ${SOURCE} ./source/imageformat.cpp
               INSTALL_DIR bin
               INCLUDE_PUBLIC ${PUBLIC_DIR}/
               INCLUDE_PRIVATE
               #[[          ]] ${Stb_INCLUDE_DIR}
               #[[          ]] ${PUBLIC_DIR}/tier0
               #[[          ]] ${PUBLIC_DIR}/tier1
               #[[          ]] ${BASE_DIR}/common
               LIBS
               tier0 tier1 tier2 tier3
               mathlib vstdlib
               appframework
               PRIVATE
               )