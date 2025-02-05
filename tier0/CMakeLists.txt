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
find_package( fixed_containers CONFIG REQUIRED )

find_package( alpaca REQUIRED CONFIG )

#[[ ============== PARSER/FORMATER ============== ]]
find_package( ctre CONFIG REQUIRED )
find_package( fmt CONFIG REQUIRED )

find_package( Threads REQUIRED )

#[[ ============== BOOST ============== ]]
find_package( boost_log CONFIG REQUIRED )
find_package( boost_log_setup CONFIG REQUIRED )
find_package( boost_thread CONFIG REQUIRED )
find_package( boost_fiber CONFIG REQUIRED )
find_package( boost_asio CONFIG REQUIRED )
find_package( boost_intrusive CONFIG REQUIRED )
find_package( boost_container CONFIG REQUIRED )
#find_package( boost_stacktrace CONFIG REQUIRED )
find_package( boost_filesystem CONFIG REQUIRED )

find_package( boost_process REQUIRED CONFIG )

find_path( GTL_INCLUDE_DIRS "gtl/adv_utils.hpp" )
find_path( PARALLEL_HASHMAP_INCLUDE_DIRS "parallel_hashmap/btree.h" )

#[[ ============== IO ============== ]]
find_package( llfio CONFIG REQUIRED )

if ( OX_LLFIO_LIB_SHARED )
	set( LLFIO_LIB llfio::dl )
else ()
	set( LLFIO_LIB llfio::hl )
endif ()

find_path( FASTIO_INCLUDE_DIRS "fast_io.h" )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/tier0
                     #[[######################]]
                     ############################################################################################################
                     # Common
                     ############################################################################################################
                     #                     commonmacros
                     #                     pch_tier0
                     #                     mem memalloc memdbgoff memdbgon
                     #                     validator valoobject
                     #                     dbg dbgflag assert_dialog minidump
                     #                     icommandline commandline
                     #                     basetypes dynfunction
                     #                     platform threadtools
                     #
                     #                     assert_dialog
                     #                     icommandline commandline
                     #                     cpu cpu_usage cpumonitoring
                     #                     mem mem_helpers mem_impl_type memdbg meminit memstd memvalidate
                     #                     minidump
                     #                     pch_tier0
                     #                     platform
                     #                     pme
                     #                     resource
                     #                     security
                     #                     stacktools
                     #                     systeminformation
                     #                     thread threadtools
                     #                     tier0_strtools
                     #                     tslist
                     #                     vcmode
                     #                     vprof
                     #                     win32consoleio
                     #
                     #
                     
                     #                     afxmem_override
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
                     # platform_posix
                     # pmc360
                     pme
                     # pme_posix
                     PMELib
                     progressbar
                     resource
                     security
                     # security_linux
                     stacktools
                     systeminformation
                     thread
                     threadtools
                     tier0_strtools
                     tslist
                     validator
                     valobject
                     # vcrmode_posix
                     # vcrmode_xbox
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
               PRIVATE ${FASTIO_INCLUDE_DIRS} ${PARALLEL_HASHMAP_INCLUDE_DIRS} ${GTL_INCLUDE_DIRS}
               LIBS ws2_32
               )

target_sources( tier0 PRIVATE
                ./source/InterlockedCompareExchange128.masm
                .//source/assert_dialog.rc
                )

# remove #define __cpp_lib_byte