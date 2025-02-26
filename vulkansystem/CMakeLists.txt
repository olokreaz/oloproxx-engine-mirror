cmake_minimum_required( VERSION 3.22 )
project( vulkansystem )

find_package( Vulkan REQUIRED )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/vulkansystem
                     
                     ivulkansystem
                     cvulkansystem
                     )


create_target( TARGET_NAME vulkansystem
               TARGET_TYPE dll
               NAME vulkansystem
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INCLUDE_PUBLIC
               #[[          ]] ${PUBLIC_DIR}/
               INCLUDE_PRIVATE
               #[[          ]] ${PUBLIC_DIR}/vulkansystem
               #[[          ]] ${PUBLIC_DIR}/tier0
               #[[          ]] ${PUBLIC_DIR}/tier1
               #[[          ]] ${PUBLIC_DIR}/tier2
               #[[          ]] ${BASE_DIR}/common
               LIBS
               PRIVATE tier0 tier1 tier2
               PRIVATE appframework
               PRIVATE Vulkan::Vulkan
               DEFINES VK_USE_PLATFORM_WIN32_KHR
               )
