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
find_package( nameof CONFIG REQUIRED )

#[[ ============== IO ============== ]]
find_path( FASTIO_INCLUDE_DIRS "fast_io.h" )

# this is heuristically generated, and may not be correct
find_package( Tracy CONFIG REQUIRED )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/tier0
                     #[[######################]]
                     ############################################################################################################
                     # Common
                     annotations
                     basetypes
                     commonmacros
                     cpumonitoring
                     dbg
                     dbgflag
                     dynfunction
                     etwprof
                     EventMasks
                     EventModes
                     fasttimer
                     ia32detect
                     icommandline
                     IOCTLCodes
                     K8PerformanceCounters
                     l2cache
                     mem memalloc memdbgoff memdbgon memoverride memvirt minidump
                     P4PerformanceCounters
                     P5P6PerformanceCounters
                     platform
                     # pmc360
                     PMELib
                     pointeroverride
                     progressbar
                     protected_things
                     stacktools
                     systeminformation
                     testthread
                     threadtools
                     threadtools
                     tmapi_dummy
                     tslist
                     type_traits
                     validator
                     valobject
                     valve_minmax_off valve_off
                     valve_minmax_on valve_on
                     vcr_shared
                     vcrmode
                     vprof
                     vprof_telemetry
                     wchartypes
                     # xbox_codeline_defines
                     
                     ############################################################################################################
                     
                     assert_dialog
                     commandline
                     cpu
                     #                     cpu_posix
                     cpu_usage
                     cpumonitoring
                     dbg
                     dynfunction
                     etwprof
                     extendedtrace
                     ExtendedTrace
                     fasttimer
                     mem mem_helpers mem_impl_type memdbg meminit memstd memvalidate minidump
                     pch_tier0
                     platform
                     pme
                     PMELib
                     progressbar
                     resource
                     security
                     stacktools
                     systeminformation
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
               LIBS ws2_32
               PUBLIC Tracy::TracyClient nameof::nameof
               DEFINES
               PUBLIC TRACY_ENABLE TRACY_CALLSTACK
               )

target_sources( tier0 PRIVATE
                ./source/InterlockedCompareExchange128.masm
                .//source/assert_dialog.rc
                )
