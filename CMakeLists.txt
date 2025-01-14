cmake_minimum_required( VERSION 3.22 )
project( oloproxx-engine )

include( cmake/engine/package.cmake )
include( cmake/engine/source.cmake )

# alpaca::alpaca
find_package( alpaca REQUIRED CONFIG )
find_package( fixed_string CONFIG REQUIRED )
find_package( ctre CONFIG REQUIRED )
find_package( fixed_containers CONFIG REQUIRED )

create_target( TARGET_NAME engine-kernel
               TARGET_TYPE dll
               NAME engine-kernel
               VERSION 1 0 0
               SOURCE ${SOURCE_ENGINE_KERNEL}
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine
               LIBS alpaca::alpaca fixed_string::fixed_string ctre::ctre
               PUBLIC fixed_containers::fixed_containers
               )

create_target( TARGET_NAME engine-render
               TARGET_TYPE dll
               NAME engine-render
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/render
               LIBS engine-kernel
               )

create_target( TARGET_NAME engine-serialization
               TARGET_TYPE dll
               NAME engine-serialization
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/serialization
               LIBS engine-kernel
               )

create_target( TARGET_NAME engine-io
               TARGET_TYPE dll
               NAME engine-io
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/io
               LIBS engine-kernel
               )

create_target( TARGET_NAME engine-audio
               TARGET_TYPE dll
               NAME engine-audio
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/audio
               LIBS engine-kernel
               )

create_target( TARGET_NAME engine-input
               TARGET_TYPE dll
               NAME engine-input
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/input
               )

create_target( TARGET_NAME engine-physics
               TARGET_TYPE dll
               NAME engine-physics
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/physics
               )

create_target( TARGET_NAME engine-network
               TARGET_TYPE dll
               NAME engine-network
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/network
               )

create_target( TARGET_NAME engine-script
               TARGET_TYPE dll
               NAME engine-script # JIT machine
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/script
               )

create_target( TARGET_NAME engine-console
               TARGET_TYPE dll
               NAME engine-console
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/console
               )

create_target( TARGET_NAME engine-ai
               TARGET_TYPE dll
               NAME engine-ai
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/ai
               )

create_target( TARGET_NAME engine-main
               TARGET_TYPE dll
               NAME oloproxx_engine
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/render
               LIBS engine-kernel engine-render engine-audio engine-input engine-physics engine-network engine-script engine-console engine-ai
               )