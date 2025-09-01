cmake_minimum_required( VERSION 3.22 )
project( tier0 )


#[[ ============== FIXED_CONTAINERS ============== ]]
# find_package( fixed_string CONFIG REQUIRED )
# find_package( alpaca REQUIRED CONFIG )

#[[ ============== PARSER/FORMATER ============== ]]
# find_package( ctre CONFIG REQUIRED )

find_path( FASTIO_INCLUDE_DIRS "fast_io.h" )
find_path( REBIND_INCLUDE_DIRS "rebind/core.hpp" )
find_path( CONSTEXPR_INCLUDE_DIRS "cx_algorithm.h" )

find_package(fmt CONFIG REQUIRED)
find_package(Tracy CONFIG REQUIRED)
# this is heuristically generated, and may not be correct

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/tier0
                     #[[######################]]
                     ############################################################################################################
                     # Common
                     pch_tier0
                     annotations
                     basetypes
                     commonmacros
                     dbg
                     dbgflag
                     dynfunction
                     vprof
                     etwprof
                     EventMasks
                     EventModes
                     fasttimer
                     ia32detect
                     icommandline
                     IOCTLCodes
                     K8PerformanceCounters
                     l2cache
                     P4PerformanceCounters
                     P5P6PerformanceCounters
                     platform
                     PMELib
                     pointeroverride
                     progressbar
                     protected_things
                     stacktools
                     systeminformation
                     testthread
                     tmapi_dummy
                     type_traits
                     valve_minmax_off valve_off
                     valve_minmax_on valve_on
                     vcr_shared
                     vcrmode
                     vprof_telemetry
                     wchartypes
                     assert_dialog
                     commandline
                     cpu
                     cpu_usage
                     cpumonitoring
                     extendedtrace
                     ExtendedTrace
                     mem memalloc memdbgoff memdbgon memoverride memvirt minidump mem_helpers mem_impl_type memdbg meminit memstd memvalidate
                     pme
                     resource
                     security
                     thread
                     threadtools
                     tier0_strtools
                     tslist
                     validator
                     valobject
                     win32consoleio
                     )

create_target( TARGET_NAME tier0
               TARGET_TYPE "dll"
               NAME tier0
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INSTALL_DIR bin
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               ${REBIND_INCLUDE_DIRS} ${CONSTEXPR_INCLUDE_DIRS}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/tier0
               ${FASTIO_INCLUDE_DIRS}
               LIBS ws2_32 engine_config
               PUBLIC fmt::fmt Tracy::TracyClient
               DEFINES
               PUBLIC VPROF_ENABLED TRACY_ENABLED
               )

target_sources( tier0 PRIVATE
                ./source/InterlockedCompareExchange128.masm
                .//source/assert_dialog.rc
                )

target_link_options( tier0 PUBLIC -Wl,/force:multiple )

add_library( tier0_memoverride INTERFACE )
# target_sources( tier0_memoverride INTERFACE ${PUBLIC_DIR}/tier0/memoverride.cpp )