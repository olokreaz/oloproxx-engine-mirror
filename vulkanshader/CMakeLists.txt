cmake_minimum_required( VERSION 3.22 )
project( vulkanshader )

find_package( Vulkan REQUIRED )
find_package( volk CONFIG REQUIRED )
find_package( unofficial-vulkan-memory-allocator-hpp CONFIG REQUIRED )
find_package( VulkanMemoryAllocator CONFIG REQUIRED )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/vulkansystem
                     ##################################################
                     winutils
                     hardwareconfig
                     
                     shaderapivk
                     shaderdevice
                     shaderdevicebase
                     )


create_target( TARGET_NAME vulkanshader
               TARGET_TYPE dll
               NAME shaderapivk
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INSTALL_DIR bin
               INCLUDE_PUBLIC
               #[[          ]] ${PUBLIC_DIR}/
               INCLUDE_PRIVATE
               #[[          ]] ${PUBLIC_DIR}/vulkansystem
               #[[          ]] ${PUBLIC_DIR}/tier0
               #[[          ]] ${PUBLIC_DIR}/tier1
               #[[          ]] ${PUBLIC_DIR}/tier2
               #[[          ]] ${BASE_DIR}/common
               #[[          ]] ${BASE_DIR}/materialsystem/source
               LIBS
               PRIVATE tier0 tier1 tier2
               PRIVATE appframework mathlib bitmap
               PRIVATE Vulkan::Vulkan volk::volk volk::volk_headers
               PRIVATE GPUOpen::VulkanMemoryAllocator unofficial::VulkanMemoryAllocator-Hpp::VulkanMemoryAllocator-Hpp
               PRIVATE engine_config
               DEFINES PRIVATE
               VK_USE_PLATFORM_WIN32_KHR
               )
