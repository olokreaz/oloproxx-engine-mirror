cmake_minimum_required( VERSION 3.22 )
project( oloproxx-engine )

include( cmake/engine/package.cmake )
include( cmake/engine/source.cmake )

# alpaca::alpaca
find_package( alpaca REQUIRED CONFIG )
find_package( fixed_string CONFIG REQUIRED )
find_package( ctre CONFIG REQUIRED )
find_package( fixed_containers CONFIG REQUIRED )

create_target( TARGET_NAME engine-core
               TARGET_TYPE dll
               NAME engine-core
               VERSION 1 0 0
               SOURCE ${SOURCE_ENGINE_CORE}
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
               LIBS engine-core
               )

create_target( TARGET_NAME engine-audio
               TARGET_TYPE dll
               NAME engine-audio
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/render
               LIBS engine-core
               )

create_target( TARGET_NAME engine-input
               TARGET_TYPE dll
               NAME engine-input
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/render
               )

create_target( TARGET_NAME engine-physics
               TARGET_TYPE dll
               NAME engine-physics
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/render
               )

create_target( TARGET_NAME engine-network
               TARGET_TYPE dll
               NAME engine-network
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/render
               )

create_target( TARGET_NAME engine-script
               TARGET_TYPE dll
               NAME engine-script
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/render
               )

create_target( TARGET_NAME engine-console
               TARGET_TYPE dll
               NAME engine-console
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/render
               )

create_target( TARGET_NAME engine-ai
               TARGET_TYPE dll
               NAME engine-ai
               VERSION 1 0 0
               SOURCE source/stub.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/engine include/engine/render
               )


# D91C7B32C888BEF4FD67D8DF340814451B45B343
