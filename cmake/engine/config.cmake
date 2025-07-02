#############################################
# all definitions
#############################################


if ( NOT OX_CONFIGURED )
	set( OX_CONFIGURED )

	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++2c")
	
	if ( NOT DEFINED ENGINE_SRC_DIR )
		message( FATAL_ERROR "\$\{ENGINE_SRC_DIR\} is a required" )
	endif ()
	
	
	set( BASE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/${ENGINE_SRC_DIR} )
	set( PUBLIC_DIR ${BASE_DIR}/include )
	
	
	if ( CMAKE_BUILD_TYPE STREQUAL "Debug" )
		set( OX_BUILD_DEBUG ON )
		set( OX_BUILD_RELEASE OFF )
		set( OX_BUILD_TYPE "DEBUG" )
	else ()
		set( OX_BUILD_DEBUG OFF )
		set( OX_BUILD_RELEASE ON )
		set( OX_BUILD_TYPE "RELEASE" )
	endif ()
	
	if ( CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows" )
		set( OX_PLATFORM_WINDOWS ON )
		set( OX_PLATFORM_LINUX OFF )
		set( OX_PLATFORM "WINDOWS" )
	elseif ( CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux" )
		set( OX_PLATFORM_WINDOWS OFF )
		set( OX_PLATFORM_LINUX ON )
		set( OX_PLATFORM "LINUX" )
	endif ()
	
	if ( NOT OX_DEV )
		set( OX_DEV OFF )
	endif ()
	
	set( CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++2c" )
	
	set( VCPKG_ROOT $ENV{VCPKG_ROOT} )
	
	include( oloproxx-engine/cmake/common.cmake )
	
	#	if ( DEFINED OX_TEST )
	# find_package( boost_unit_test_framework CONFIG REQUIRED )
	#	endif ()
	
	function ( create_target )
		# Обязательный параметр SOURCE
		set( options )
		
		set( one_value_args
		     TARGET_NAME
		     TARGET_TYPE
		     NAME
		     )
		
		set( multi_value_args
		     SOURCE
		     INCLUDE_DIRS
		     INCLUDE_PRIVATE
		     INCLUDE_INTERFACE
		     INCLUDE_PUBLIC
		     PROJECT_INCLUDE_DIR
		     DEFINES
		     VERSION # MAJOR MINOR PATCH
		     LIBS
		     TESTS
		     DEPENDS
		     )
		
		cmake_parse_arguments( ARG "${options}" "${one_value_args}" "${multi_value_args}" ${ARGN} )
		
		
		# Проверяем, что SOURCE передан
		if ( NOT ARG_SOURCE )
			message( FATAL_ERROR "SOURCE is a required argument for create_target." )
		endif ()
		
		if ( NOT ARG_TARGET_TYPE )
			message( FATAL_ERROR "TARGET_TYPE is a required argument for create_target." )
		endif ()
		
		if ( NOT ARG_TARGET_NAME )
			message( FATAL_ERROR "TARGET_NAME is a required argument for create_target." )
		endif ()
		
		set( __target ${ARG_TARGET_NAME} )
		
		string( TOUPPER ${ARG_TARGET_NAME} __target_name )
		string( REPLACE "-" "_" __target_name ${__target_name} )
		
		if ( ARG_TARGET_TYPE STREQUAL "exec" )
			add_executable( ${__target} ${ARG_SOURCE} )
			target_link_options( ${__target} PRIVATE
			                     -Xlinker /subsystem:windows
			                     )
		elseif ( ARG_TARGET_TYPE STREQUAL "lib" OR ARG_TARGET_TYPE STREQUAL "static" )
			add_library( ${__target} STATIC ${ARG_SOURCE} )
			target_compile_definitions( ${__target} PUBLIC "STATIC_${__target_name}=" )
		elseif ( ARG_TARGET_TYPE STREQUAL "dll" OR ARG_TARGET_TYPE STREQUAL "shared" )
			add_library( ${__target} SHARED ${ARG_SOURCE} )
			target_compile_definitions( ${__target}
			                            PRIVATE "${__target_name}_DLL_EXPORT"
			                            PRIVATE "${__target_name}_DLL"
			                            )
			
			message( STATUS "Adding ${__target_name} to ${CMAKE_BINARY_DIR}/bin" )
			
			set( BIN_DIR "${CMAKE_BINARY_DIR}/bin" )
			file( MAKE_DIRECTORY "${BIN_DIR}" )
			
			add_custom_command( TARGET ${__target} POST_BUILD
			                    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:${__target}>" "${BIN_DIR}"
			                    COMMENT "Copying ${__target} to ${BIN_DIR}" )
			
			set( BIN_DIR "${CMAKE_BINARY_DIR}/engine" )
			add_custom_command( TARGET ${__target} POST_BUILD
			                    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:${__target}>" "${BIN_DIR}"
			                    COMMENT "Copying ${__target} to ${BIN_DIR}" )
		
		else ()
			message( FATAL_ERROR "${__target_name} - Not allowed target type" )
		endif ()
		
		if ( ARG_TARGET_TYPE STREQUAL "exec" OR ARG_TARGET_TYPE STREQUAL "dll" )
			set( INSTALL_DIR "${CMAKE_BINARY_DIR}/engine" )
			add_custom_command(
				TARGET ${ARG_TARGET_NAME}  # Замените на имя вашего таргета
				POST_BUILD
				COMMAND pwsh -NoProfile -ExecutionPolicy Bypass
				-File "${VCPKG_ROOT}/scripts/buildsystems/msbuild/applocal.ps1"
				-targetBinary $<TARGET_FILE:${ARG_TARGET_NAME}>  # Генераторный путь к бинарнику
				-installedDir "${INSTALL_DIR}"              # Директория с DLL
				-OutVariable out
				COMMENT "Running applocal.ps1 for ${ARG_TARGET_NAME}"
				)
			set( INSTALL_DIR "${CMAKE_SOURCE_DIR}/oloproxx-engine/oloproxx-libs/all/bin" )
			add_custom_command(
				TARGET ${ARG_TARGET_NAME}  # Замените на имя вашего таргета
				POST_BUILD
				COMMAND pwsh -NoProfile -ExecutionPolicy Bypass
				-File "${VCPKG_ROOT}/scripts/buildsystems/msbuild/applocal.ps1"
				-targetBinary $<TARGET_FILE:${ARG_TARGET_NAME}>  # Генераторный путь к бинарнику
				-installedDir "${INSTALL_DIR}"              # Директория с DLL
				-OutVariable out
				COMMENT "Running applocal.ps1 for ${ARG_TARGET_NAME}"
				)
		endif ()
		
		# Добавляем include-директории, если указаны
		if ( ARG_INCLUDE_DIRS )
			target_include_directories( ${__target} ${ARG_INCLUDE_DIRS} )
		endif ()
		
		if ( ARG_INCLUDE_PRIVATE )
			target_include_directories( ${__target} PRIVATE ${ARG_INCLUDE_PRIVATE} )
		endif ()
		
		if ( ARG_INCLUDE_INTERFACE )
			target_include_directories( ${__target} INTERFACE ${ARG_INCLUDE_INTERFACE} )
		endif ()
		
		if ( ARG_INCLUDE_PUBLIC )
			target_include_directories( ${__target} PUBLIC ${ARG_INCLUDE_PUBLIC} )
		endif ()
		
		# Добавляем defines, если указаны
		if ( ARG_DEFINES )
			target_compile_definitions( ${__target} PRIVATE ${ARG_DEFINES} )
		endif ()
		
		# Линкуем библиотеки, если указаны
		if ( ARG_LIBS )
			target_link_libraries( ${__target} PRIVATE ${ARG_LIBS} )
		endif ()
		
		if ( ARG_DEPENDS )
			add_dependencies( ${__target} ${ARG_DEPENDS} )
		endif ()
		
		if ( ARG_VERSION )
			if ( ARG_NAME )
				string( TOUPPER ${ARG_NAME} __arg_target_name__ )
				string( REPLACE "-" "_" __arg_target_name__ ${__arg_target_name__} )
				target_version( ${__target} ${__arg_target_name__} ${ARG_VERSION} )
			else ()
				target_version( ${__target} ${__target_name} ${ARG_VERSION} )
			endif ()
		else ()
			target_version( ${__target} ${__target_name} 0 0 0 )
		endif ()
		
		if ( ARG_NAME )
			set_target_properties( ${__target} PROPERTIES OUTPUT_NAME ${ARG_NAME} )
		endif ()
		
		if ( OX_DEV )
			target_compile_definitions( ${__target} PRIVATE CONF_DEV= )
		endif ()
		
		target_compile_definitions( ${__target} PRIVATE
		                            "FASTCALL=__fastcall"
		                            "FORCEINLINE=__forceinline"
		                            #		                            VPROF_ENABLED
		                            )
		
		if ( OX_PLATFORM_WINDOWS )
			target_compile_definitions( ${__target} PRIVATE
			                            _WIN32
			                            WIN32
			                            WIN
			                            "_DLL_EXT=.dll"
			                            )
		endif ()
		
		target_compile_definitions( ${__target} PRIVATE
		                            "WAF_CFLAGS=\"${CMAKE_C_FLAGS}\""
		                            "WAF_LDFLAGS=\"${CMAKE_CXX_FLAGS}\""
		                            )
		
		target_compile_definitions( ${__target} PRIVATE
		                            # STD
		                            NOMINMAX
		                            _HAS_STD_BYTE=0
		                            # GLM
		                            GLM_FORCE_SWIZZLE # enable glm swizzle operators v.xyz
		                            )
		
		target_compile_options( ${__target} PRIVATE
		                        -fvectorize
		                        -fexceptions
		                        -Wno-deprecated-declarations
		                        -fchar8_t
		                        -fcxx-exceptions
		                        -fcoro-aligned-allocation
		                        -fdeclspec
		                        -fcolor-diagnostics
		                        #
		                        -march=native
		                        -msse2
		                        -m64
		                        # -mavx
		                        # -mavx2
		                        
		                        ########################################
		                        -fforce-enable-int128
		                        
		                        -fmerge-all-constants
		                        
		                        -fopenmp
		                        -ffast-math
		                        -fenable-matrix
		                        -fcxx-modules
		                        ########################################
		                        -Wno-date-time
		                        
		                        # -Xlinker /force
		                        -Xlinker /errorlimit:0
		                        )
		
		
		set_target_properties( ${__target} PROPERTIES
		                       MSVC_RUNTIME_LIBRARY MultiThreaded$<$<CONFIG:Debug>:Debug>
		                       )
		
		if ( DEFINED CONF_STAGING_ONLY )
			target_compile_definitions( ${__target} PRIVATE STAGING_ONLY )
		endif ()
		
		if ( ARG_TESTS )
			# Генерация main.cpp для Boost.Test
			set( tests_main "${CMAKE_CURRENT_BINARY_DIR}/tests/${ARG_TARGET_NAME}_test_main.cpp" )
			file( WRITE ${tests_main} "
#define BOOST_TEST_MODULE ${ARG_TARGET_NAME} tests
#include <boost/test/unit_test.hpp>
        " )
			message( STATUS "Generated Boost.Test main file: ${tests_main}" )
			
			# Обновляем путь к тестам
			set( test_files ${tests_main} )
			foreach ( test_file IN LISTS ARG_TESTS )
				list( APPEND test_files "${CMAKE_CURRENT_SOURCE_DIR}/tests//${test_file}.cpp" )
			endforeach ()
			
			message( "tests Find: ${test_files}" )
			
			# Добавляем новый тестовый таргет
			add_executable( ${ARG_TARGET_NAME}_test ${test_files} )
			target_link_libraries( ${ARG_TARGET_NAME}_test PRIVATE ${__target} Boost::unit_test_framework )
			set_target_properties( ${ARG_TARGET_NAME}_test PROPERTIES
			                       RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/tests/${ARG_TARGET_NAME}"
			                       )
			
			target_compile_options( ${ARG_TARGET_NAME}_test PRIVATE
			                        -fvectorize
			                        -fexceptions
			                        -std=c++2c
			                        -Wno-deprecated-declarations
			                        -fchar8_t
			                        -fcxx-exceptions
			                        -fcoroutines
			                        -fcoro-aligned-allocation
			                        -fdeclspec
			                        -fcxx-modules
			                        -fcolor-diagnostics
			                        -v
			                        
			                        ########################################
			                        -fforce-enable-int128
			                        
			                        -fmerge-all-constants
			                        
			                        -fopenmp
			                        
			                        -funroll-loops
			                        
			                        -std=c++2c
			                        
			                        ########################################
			                        
			                        
			                        )
		
		endif ()
	endfunction ()
	
	### create_config( CONFIG_NAME:str VERSION:[int,int,int] CFGS[] )
	function ( create_config )
		set( options )
		set( one_value_args CONFIG_NAME  )
		set( multi_value_args VERSION CFGS )
		cmake_parse_arguments( ARG "${options}" "${one_value_args}" "${multi_value_args}" ${ARGN} )
		
		if ( NOT DEFINED ARG_CONFIG_NAME )
			message( FATAL_ERROR "CONFIG_NAME is a required argument for create_config." )
		endif (  )
		
		add_library( ${ARG_CONFIG_NAME}_config INTERFACE )
		
		if ( DEFINED ARG_VERSION )
			string( TOUPPER ${ARG_CONFIG_NAME} __arg_target_name__ )
			string( REPLACE "-" "_" __arg_target_name__ ${__arg_target_name__})
			target_interface_version( ${ARG_CONFIG_NAME}_config ${__arg_target_name__} ${ARG_VERSION} )
		endif (  )
		
		if ( DEFINED ARG_CFGS )
			foreach ( cfg IN LISTS ARG_CFGS )
				target_compile_definitions( ${ARG_CONFIG_NAME}_config INTERFACE CFG_${cfg} )
			endforeach ()
		endif (  )
	endfunction (  )
	
	add_subdirectory( ${ENGINE_SRC_DIR}
	                  engine
	                  )
endif ()

