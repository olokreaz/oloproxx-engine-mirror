cmake_minimum_required( VERSION 3.22 )
project( tier0 )


if ( NOT DEFINED TIER0_LIB_TYPE )
	if ( DEFINED TIIER0_SHARED )
		set( TIER0_LIB_TYPE "shared" )
	else ()
		set( TIER0_LIB_TYPE "static" )
	endif ()
endif ()


#[[ ============== FIXED_CONTAINERS ============== ]]
find_package( fixed_string CONFIG REQUIRED )
find_package( alpaca REQUIRED CONFIG )

#[[ ============== PARSER/FORMATER ============== ]]
find_package( ctre CONFIG REQUIRED )
find_package( fmt CONFIG REQUIRED )


find_path( FASTIO_INCLUDE_DIRS "fast_io.h" )
find_path( REBIND_INCLUDE_DIRS "rebind/core.hpp" )
find_path( CONSTEXPR_INCLUDE_DIRS "cx_algorithm.h" )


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
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/tier0
               INCLUDE
               PUBLIC
               PRIVATE ${FASTIO_INCLUDE_DIRS}
               PUBLIC ${REBIND_INCLUDE_DIRS} ${CONSTEXPR_INCLUDE_DIRS}
               LIBS ws2_32
               PUBLIC
               DEFINES
               PUBLIC
               )

target_sources( tier0 PRIVATE
                ./source/InterlockedCompareExchange128.masm
                .//source/assert_dialog.rc
                )
