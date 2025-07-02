cmake_minimum_required( VERSION 3.22 )
project( vulkansystem )

find_package( Vulkan REQUIRED )
find_package(volk CONFIG REQUIRED)
find_package(unofficial-vulkan-memory-allocator-hpp CONFIG REQUIRED)
find_package(VulkanMemoryAllocator CONFIG REQUIRED)

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/vulkansystem
                     ##################################################
                     winutils
                     hardwareconfig
                     
                     shaderdevice
                     shaderdevicebase
                     shaderdevicebase
                     
                     CVulkan
                     )


create_target( TARGET_NAME vulkanbackend
               TARGET_TYPE dll
               NAME vulkanbackend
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
               PRIVATE appframework mathlib
               PRIVATE Vulkan::Vulkan volk::volk volk::volk_headers GPUOpen::VulkanMemoryAllocator unofficial::VulkanMemoryAllocator-Hpp::VulkanMemoryAllocator-Hpp
               PRIVATE engine_config
               DEFINES
               VK_USE_PLATFORM_WIN32_KHR
               VULKAN_HPP_NO_EXCEPTIONS
               VULKAN_HPP_NO_SETTERS
               VULKAN_HPP_NO_SMART_HANDLE
               VULKAN_HPP_NO_SPACESHIP_OPERATOR
               VULKAN_HPP_DISPATCH_LOADER_DYNAMIC
               VULKAN_HPP_ENABLE_DYNAMIC_LOADER_TOOL
               )
