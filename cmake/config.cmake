#############################################
# all definitions
#############################################


if ( NOT OX_CONFIGURED )
	set( OX_CONFIGURED )
	
	if ( NOT DEFINED ENGINE_SRC_DIR )
		message( FATAL_ERROR "\$\{ENGINE_SRC_DIR\} is a required" )
	endif ()
	
	set( BASE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/${ENGINE_SRC_DIR} )
	set( PUBLIC_DIR ${BASE_DIR}/include )
	
	# попытаемся получить короткий хэш из ENGINE_SRC_DIR
	execute_process(
		COMMAND git rev-parse --short=8 HEAD
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${ENGINE_SRC_DIR}"
		RESULT_VARIABLE _git_rev_result
		OUTPUT_VARIABLE _git_rev_output
		ERROR_QUIET
		OUTPUT_STRIP_TRAILING_WHITESPACE
		)
	
	if ( _git_rev_result EQUAL 0 AND _git_rev_output )
		set( GIT_COMMIT_HASH "${_git_rev_output}" )
	else ()
		unset( GIT_COMMIT_HASH )
	endif ()
	
	message( STATUS "Generated git version ${GIT_COMMIT_HASH}" )
	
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
	
	if ( CMAKE_BUILD_TYPE STREQUAL "Debug" )
		set( IsDebug ON )
		set( IsRelease OFF )
	else ()
		set( IsDebug OFF )
		set( IsRelease ON )
	endif ()
	
	if ( CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows" )
		set( IsWindows ON )
		set( IsLinux OFF )
	elseif ( CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux" )
		set( IsWindows OFF )
		set( IsLinux ON )
	endif ()
	
	if ( NOT OX_DEV )
		set( OX_DEV OFF )
	endif ()
	
	set( VCPKG_ROOT $ENV{VCPKG_ROOT} )
	
	include( cmake/common.cmake )
	
	### create_target( TARGET_NAME TYPE SOURCE[] INCLUDE_DIRS[] DEPENDS[] )
	# language: cmake
	function ( create_target )
		
		set( options
		     MAIN_ENTRY
		     )
		set( one_value_args
		     TARGET_NAME
		     TARGET_TYPE
		     NAME
		     INSTALL_DIR
		     RUNTIME_TYPE
		     )
		set( multi_value_args
		     SOURCE
		     MODULES
		     INCLUDE_DIRS
		     INCLUDE_PRIVATE
		     INCLUDE_INTERFACE
		     INCLUDE_PUBLIC
		     PROJECT_INCLUDE_DIR
		     DEFINES
		     VERSION # MAJOR MINOR PATCH
		     LIBS
		     LINK
		     LINK_DIRS
		     UNLINK_DEFAULT
		     DEPENDS
		     )
		cmake_parse_arguments( ARG "${options}" "${one_value_args}" "${multi_value_args}" ${ARGN} )
		
		# Валидация основных аргументов
		if ( NOT ARG_SOURCE )
			message( FATAL_ERROR "create_target: SOURCE is a required argument." )
		endif ()
		if ( NOT ARG_TARGET_TYPE )
			message( FATAL_ERROR "create_target: TARGET_TYPE is a required argument." )
		endif ()
		if ( NOT ARG_TARGET_NAME )
			message( FATAL_ERROR "create_target: TARGET_NAME is a required argument." )
		endif ()
		
		# Нормализуем TARGET_TYPE: поддерживаем разные синонимы, но приводим к единичному набору
		string( TOLOWER "${ARG_TARGET_TYPE}" __tt_lower )
		if ( __tt_lower STREQUAL "exec" OR __tt_lower STREQUAL "executable" )
			set( __tt "EXECUTABLE" )
		elseif ( __tt_lower STREQUAL "lib" OR __tt_lower STREQUAL "static" )
			set( __tt "STATIC" )
		elseif ( __tt_lower STREQUAL "dll" OR __tt_lower STREQUAL "shared" )
			set( __tt "SHARED" )
		else ()
			message( FATAL_ERROR "create_target: Unsupported TARGET_TYPE='${ARG_TARGET_TYPE}'. Allowed: exec/executable, lib/static, dll/shared." )
		endif ()
		
		# Нормализация имени таргета/модификация для макросов
		set( __target ${ARG_TARGET_NAME} )
		string( TOUPPER ${ARG_TARGET_NAME} __target_name )
		string( REPLACE "-" "_" __target_name ${__target_name} )
		
		# Создаём таргет
		if ( __tt STREQUAL "EXECUTABLE" )
			add_executable( ${__target} ${ARG_SOURCE} )
			# Для Windows: subsystem only for windows GUI apps; оставим применение условным
			if ( WIN32 )
				if (NOT ARG_MAIN_ENTRY)
					target_link_options( ${__target} PRIVATE -Xlinker /subsystem:windows )
				endif()
			endif ()
		elseif ( __tt STREQUAL "STATIC" )
			add_library( ${__target} STATIC ${ARG_SOURCE} )
			target_compile_definitions( ${__target} PUBLIC "STATIC_${__target_name}=" )
		elseif ( __tt STREQUAL "SHARED" )
			add_library( ${__target} SHARED ${ARG_SOURCE} )
			target_compile_definitions( ${__target}
			                            PRIVATE "${__target_name}_DLL_EXPORT"
			                            PRIVATE "${__target_name}_DLL"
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
		
		if ( ARG_LINK )
			target_link_libraries( ${__target} PRIVATE ${ARG_LINK} )
		endif ()
		
		if ( ARG_LINK_DIRS )
			target_link_directories( ${__target} PRIVATE ${ARG_LINK_DIRD} )
		endif ()
		
		if ( ARG_UNLINK_DEFAULT )
			foreach ( __lib IN LISTS ARG_UNLINK_DEFAULT )
				target_link_options( ${__target} PRIVATE -Wl,/NODEFAULTLIB:${__lib} )
				message( STATUS "TARGET: ${__target} unlkead default: ${__lib}" )
			endforeach ()
		endif (  )
		
		if ( ARG_DEPENDS )
			add_dependencies( ${__target} ${ARG_DEPENDS} )
		endif ()
		
		if (ARG_MODULES)
			target_sources( ${__target} PUBLIC
			                FILE_SET cxx_modules TYPE CXX_MODULES
			                FILES ${ARG_MODULES} )
			# Для каждого файла из ARG_MODULES создаём пер-исходниковый макрос {NAME}_USE_MODULE,
			# где NAME = имя файла (с расширением), все '.' и '-' заменены на '_' и в UPPERCASE.
			foreach(_mod IN LISTS ARG_MODULES)
				get_filename_component(_fname "${_mod}" NAME)
				string(REGEX REPLACE "[.-]" "_" _san "${_fname}")
				string(TOUPPER "${_san}" _san_upper)
				set_property(SOURCE "${_mod}" APPEND PROPERTY COMPILE_DEFINITIONS "${_san_upper}_USE_MODULE")
			endforeach()
		endif (  )
		
		
		if ( ARG_VERSION )
			
			# Нормализуем ARG_VERSION:
			# - если передана строка "MAJOR.MINOR.PATCH" — используем её как есть
			# - если передан список "MAJOR;MINOR;PATCH" (например set(ARG_VER 1 0 0)) — конвертируем в "MAJOR.MINOR.PATCH"
			if ( ARG_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$" )
				set( __version_str "${ARG_VERSION}" )
				# и создадим версию в виде списка для target_version (MAJOR;MINOR;PATCH)
				string( REPLACE "." ";" __version_list "${__version_str}" )
			else ()
				# ARG_VERSION может быть списком (MAJOR;MINOR;PATCH)
				list( LENGTH ARG_VERSION __ver_len )
				if ( __ver_len EQUAL 3 )
					# сформируем строку вида "MAJOR.MINOR.PATCH"
					string( REPLACE ";" "." __version_str "${ARG_VERSION}" )
					# сохраним список для target_version
					set( __version_list ${ARG_VERSION} )
				else ()
					# на всякий случай — попробуем заменить ';' на '.' (если передали "1;0;0" в одной строке)
					string( REPLACE ";" "." __version_str "${ARG_VERSION}" )
					# попытаемся восстановить список
					string( REPLACE "." ";" __version_list "${__version_str}" )
				endif ()
			endif ()
			
			set_target_properties( ${__target} PROPERTIES VERSION ${__version_str} )
			# target_version ожидает параметры версии в виде списка/троек - передаём __version_list
			target_version( ${__target} ${__target_name} ${__version_list} )
		else ()
			set_target_properties( ${__target} PROPERTIES VERSION 1.0.0 )
			target_version( ${__target} ${__target_name} 1 0 0 )
		endif ()
		
		if ( ARG_NAME )
			set_target_properties( ${__target} PROPERTIES OUTPUT_NAME ${ARG_NAME} )
		endif ()
		
		target_compile_definitions( ${__target} PRIVATE
		                            "FASTCALL=__fastcall"
		                            "FORCEINLINE=__forceinline"
		                            #		                            VPROF_ENABLED
		                            )
		
		target_include_directories( ${__target} PRIVATE "${CMAKE_BINARY_DIR}/generated" )
		
		if ( OX_PLATFORM_WINDOWS )
			target_compile_definitions( ${__target} PRIVATE
			                            _WIN32
			                            WIN32
			                            WIN
			                            "_DLL_EXT=.dll"
			                            )
		endif ()
		
		if ( DEFINED GIT_COMMIT_HASH )
			target_compile_definitions( ${__target} PRIVATE "GIT_COMMIT_HASH=\"${GIT_COMMIT_HASH}\"" )
		endif ()
		
		target_compile_definitions( ${__target} PRIVATE
		                            # GLOBAL
		                            # UNICODE
		                            # _UNICODE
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
		                        -march=native
		                        -msse2
		                        -m64
		                        -fforce-enable-int128
		                        -fmerge-all-constants
		                        
		                        # -pthread
		                        -fopenmp
		                        -ffast-math
		                        -fenable-matrix
		                        -Wno-date-time
		                        )
		
		# MSVC runtime: применяем только если MSVC (на всякий случай)
		
		if ( ARG_RUNTIME_TYPE STREQUAL "static"  )
			set_target_properties( ${__target} PROPERTIES # static
			                       MSVC_RUNTIME_LIBRARY MultiThreaded$<$<CONFIG:Debug>:Debug>
			                       )
		elseif ( ARG_RUNTIME_TYPE STREQUAL "shared" OR NOT DEFINED ARG_RUNTIME_TYPE )
			set_target_properties( ${__target} PROPERTIES # shared
			                       MSVC_RUNTIME_LIBRARY MultiThreaded$<$<CONFIG:Debug>:Debug>DLL
			                       )
		else (  )
			message( FATAL_ERROR "create_target: Unsupported RUNTIME_TYPE='${ARG_RUNTIME_TYPE}'. Allowed: static/shared. Default: static." )
		endif ()
		
		set( INSTALL_DIR "${CMAKE_SOURCE_DIR}/oloproxx-libs/all/bin" )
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
		
		set( VCPKG_BIN_DIR "${_VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin" )
		set( VCPKG_DEBUG_BIN_DIR "${_VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/debug/bin" )
		
		# Установка таргета и зависимостей при указании ARG_INSTALL_DIR (для exe/dll/shared) оставлена как ранее,
		# но без автоматического копирования: install() используется для инсталляции.
		if ( ARG_INSTALL_DIR AND ( __tt STREQUAL "EXECUTABLE" OR __tt STREQUAL "SHARED" ))
			install(
				TARGETS ${__target}
				RUNTIME_DEPENDENCIES
				DIRECTORIES
				${CMAKE_BINARY_DIR}
				${CMAKE_CURRENT_BINARY_DIR}
				${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
				${CMAKE_INSTALL_PREFIX}/bin
				${CMAKE_SOURCE_DIR}/oloproxx-libs/all/bin
				$<$<CONFIG:Debug>:${_VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/debug/bin>
				$<$<NOT:$<CONFIG:Debug>>:${_VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin>
				PRE_EXCLUDE_REGEXES "api-ms-" "ext-ms-"
				POST_EXCLUDE_REGEXES ".*system32.*"
				DESTINATION ${ARG_INSTALL_DIR}
				RUNTIME
				DESTINATION ${ARG_INSTALL_DIR}
				LIBRARY
				DESTINATION ${ARG_INSTALL_DIR}
				# ARCHIVE DESTINATION ${ARG_INSTALL_DIR}
				)
			
			# Попытка установить runtime зависимости (если генератор и CMake поддерживает)
			install(
				FILES $<TARGET_RUNTIME_DLLS:${__target}>
				DESTINATION ${ARG_INSTALL_DIR}
				)
		endif ()
		
		if ( DEFINED CONF_STAGING_ONLY )
			target_compile_definitions( ${__target} PRIVATE STAGING_ONLY )
		endif ()
	endfunction ()
	
	
	# language: cmake
	# create_config( CONFIG_NAME:str VERSION:[int,int,int] CFGS[] DEFINE[] )
	# Создаёт интерфейсный target <CONFIG_NAME>_config и добавляет DEFINE'ы/CFG'и как INTERFACE-определения.
	function ( create_config )
		# Описание аргументов:
		#   CONFIG_NAME   - обязательный, имя конфигурации (строка)
		#   VERSION       - необязательный, либо список из 3 чисел (MAJOR;MINOR;PATCH), либо строка "MAJOR.MINOR.PATCH"
		#   CFG           - необязательный, список флагов конфигурации (будут добавлены как CFG_<name>)
		#   DEFINE        - необязательный, список произвольных define'ов (добавляются напрямую)
		set( options )
		set( one_value_args CONFIG_NAME )
		set( multi_value_args VERSION CFG DEFINE )
		cmake_parse_arguments( ARG "${options}" "${one_value_args}" "${multi_value_args}" ${ARGN} )
		
		if ( NOT DEFINED ARG_CONFIG_NAME OR ARG_CONFIG_NAME STREQUAL "" )
			message( FATAL_ERROR "create_config: CONFIG_NAME is a required argument." )
		endif ()
		
		# Нормализуем имя: upper + replace '-' -> '_'
		string( TOUPPER "${ARG_CONFIG_NAME}" __cfg_name_upper )
		string( REPLACE "-" "_" __cfg_name_upper "${__cfg_name_upper}" )
		
		set( target_name "${ARG_CONFIG_NAME}_config" )
		
		# Создаём интерфейсный таргет (без повторного создания, если существует)
		if ( NOT TARGET ${target_name} )
			add_library( ${target_name} INTERFACE )
		else ()
			message( STATUS "create_config: target ${target_name} already exists, reconfiguring." )
		endif ()
		
		#
		# VERSION: поддерживаем два формата:
		#  - список из трёх чисел (MAJOR;MINOR;PATCH)
		#  - строка "MAJOR.MINOR.PATCH"
		#
		if ( DEFINED ARG_VERSION )
			# Приводим к списку трёх элементов, если возможно
			set( __ver_list )
			if ( ARG_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$" )
				string( REPLACE "." ";" __ver_list "${ARG_VERSION}" )
			else ()
				# ARG_VERSION может быть списком (MAJOR;MINOR;PATCH)
				list( LENGTH ARG_VERSION __ver_len )
				if ( __ver_len EQUAL 3 )
					set( __ver_list ${ARG_VERSION} )
				else ()
					message( WARNING "create_config: VERSION has unexpected format. Expected 'MAJOR.MINOR.PATCH' or three integers. Skipping version." )
				endif ()
			endif ()
			
			if ( DEFINED __ver_list )
				# Защищённо передаём в target_interface_version
				target_interface_version( ${target_name} ${__cfg_name_upper} ${__ver_list} )
			endif ()
		endif ()
		
		#
		# CFG: создаём defines вида CFG_<name>
		#
		if ( DEFINED ARG_CFG )
			foreach ( _raw IN LISTS ARG_CFG )
				# Убираем пустые элементы и пробелы
				string( STRIP "${_raw}" _s )
				if ( _s STREQUAL "" )
					continue()
				endif ()
				# нормализуем (upper + заменяем '-' -> '_')
#				string( TOUPPER "${_s}" _s_upper )
				string( REPLACE "-" "_" _s "${_s}" )
				target_compile_definitions( ${target_name} INTERFACE "CFG_${_s}" )
			endforeach ()
		endif ()
		
		#
		# DEFINE: переданные defines добавляем как есть (но фильтруем пустые)
		#
		if ( DEFINED ARG_DEFINE )
			foreach ( _d IN LISTS ARG_DEFINE )
				string( STRIP "${_d}" _d_stripped )
				if ( _d_stripped STREQUAL "" )
					continue()
				endif ()
				target_compile_definitions( ${target_name} INTERFACE ${_d_stripped} )
			endforeach ()
		endif ()
		
		# Небольшой статус для отладки конфигурации
		message( VERBOSE "create_config: configured ${target_name} (original: ${ARG_CONFIG_NAME})" )
	endfunction ()
	
	function ( install_file )
		cmake_parse_arguments(
			ARG
			"FATAL_IF_MISSING"        # одинарный флаг (если указан — отсутствие файла/папки завершит конфигурацию)
			"INSTALL_DIR"             # одно-значный аргумент
			"FILES;DIRECTORY"         # многозначные аргументы
			${ARGN}
			)
		
		if ( NOT ARG_INSTALL_DIR )
			message( FATAL_ERROR "install_file: INSTALL_DIR must be specified." )
		endif ()
		
		if ( NOT ARG_FILES AND NOT ARG_DIRECTORY )
			message( WARNING "install_file: nothing to install (no FILES or DIRECTORY specified)." )
			return()
		endif ()
		
		# Вынесём итоговую директорию установки (относительно CMAKE_INSTALL_PREFIX, если указано)
		set( _dest "${ARG_INSTALL_DIR}" )
		
		# Вспомогательная лямбда-подобная функция для проверки пути (реализовано через macro)
		macro ( _check_path_and_install src is_dir )
			# Попытка получить абсолютный путь для лучшей диагностики
			if ( EXISTS "${src}" )
				file( REAL_PATH "${src}" _real_src )
			else ()
				set( _real_src "${src}" )
			endif ()
			
			if ( "${is_dir}" STREQUAL "DIR" )
				if ( IS_DIRECTORY "${_real_src}" )
					install( DIRECTORY "${_real_src}/" DESTINATION "${_dest}" FILES_MATCHING PATTERN "*" )
					message( STATUS "install_file: installed directory '${_real_src}' -> '${_dest}'" )
				elseif ( EXISTS "${_real_src}" )
					message( WARNING "install_file: path exists but is not a directory: '${_real_src}'" )
					if ( ARG_FATAL_IF_MISSING )
						message( FATAL_ERROR "install_file: aborting due to FATAL_IF_MISSING" )
					endif ()
				else ()
					if ( ARG_FATAL_IF_MISSING )
						message( FATAL_ERROR "install_file: directory not found: '${_real_src}'" )
					else ()
						message( WARNING "install_file: directory does not exist: '${_real_src}'" )
					endif ()
				endif ()
			else () # FILE
				if ( EXISTS "${_real_src}" )
					install( FILES "${_real_src}" DESTINATION "${_dest}" )
					message( STATUS "install_file: installed file '${_real_src}' -> '${_dest}'" )
				else ()
					if ( ARG_FATAL_IF_MISSING )
						message( FATAL_ERROR "install_file: file not found: '${_real_src}'" )
					else ()
						message( WARNING "install_file: file does not exist: '${_real_src}'" )
					endif ()
				endif ()
			endif ()
		endmacro ()
		
		# Обрабатываем директории (если есть)
		foreach ( _d IN LISTS ARG_DIRECTORY )
			_check_path_and_install( "${_d}" "DIR" )
		endforeach ()
		
		# Обрабатываем файлы (если есть)
		foreach ( _f IN LISTS ARG_FILES )
			_check_path_and_install( "${_f}" "FILE" )
		endforeach ()
	endfunction ()
	
	
	get_filename_component( GAME_DIR_NAME ${CMAKE_SOURCE_DIR}/.. NAME )
	get_filename_component( GAME_SOURCE_DIR ${CMAKE_SOURCE_DIR}/.. ABSOLUTE )
	get_filename_component( GAME_BINARY_DIR ${CMAKE_BINARY_DIR}/${GAME_DIR_NAME} ABSOLUTE )
	
	add_subdirectory( ${GAME_SOURCE_DIR} ${GAME_BINARY_DIR} )
	
endif ()
