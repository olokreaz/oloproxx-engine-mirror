cmake_minimum_required( VERSION 3.22 )
project( oloproxx-engine )

include( cmake/engine/package.cmake )
include( cmake/engine/source.cmake )

create_target( TARGET_NAME engine
               TARGET_TYPE dll
               NAME oloproxx_engine
               VERSION 1 0 0
               SOURCE source/core.cpp
               INCLUDE_PUBLIC include/
               INCLUDE_PRIVATE include/oloproxx-engine
               )


