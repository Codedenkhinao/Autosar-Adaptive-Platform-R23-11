#  --------------------------------------------------------------------------
#  |              _    _ _______     .----.      _____         _____        |
#  |         /\  | |  | |__   __|  .  ____ .    / ____|  /\   |  __ \       |
#  |        /  \ | |  | |  | |    .  / __ \ .  | (___   /  \  | |__) |      |
#  |       / /\ \| |  | |  | |   .  / / / / v   \___ \ / /\ \ |  _  /       |
#  |      / /__\ \ |__| |  | |   . / /_/ /  .   ____) / /__\ \| | \ \       |
#  |     /________\____/   |_|   ^ \____/  .   |_____/________\_|  \_\      |
#  |                              . _ _  .                                  |
#  --------------------------------------------------------------------------
#
#  All Rights Reserved.
#  Any use of this source code is subject to a license agreement with the
#  AUTOSAR development cooperation.
#  More information is available at www.autosar.org.
#
#  Disclaimer
#
#  This work (specification and/or software implementation) and the material
#  contained in it, as released by AUTOSAR, is for the purpose of information
#  only. AUTOSAR and the companies that have contributed to it shall not be
#  liable for any use of the work.
#
#  The material contained in this work is protected by copyright and other
#  types of intellectual property rights. The commercial exploitation of the
#  material contained in this work requires a license to such intellectual
#  property rights.
#
#  This work may be utilized or reproduced without any modification, in any
#  form or by any means, for informational purposes only. For any other
#  purpose, no part of the work may be utilized or reproduced, in any form
#  or by any means, without permission in writing from the publisher.
#
#  The work has been developed for automotive applications only. It has
#  neither been developed, nor tested for non-automotive applications.
#
#  The word AUTOSAR and the AUTOSAR logo are registered trademarks.
#  --------------------------------------------------------------------------

include(CMakeParseArguments)

if(NOT ARAGEN_PATH)
	set(ARAGEN_PATH ${ARA_ARAGEN_SCRIPT})
endif()

if(HAS_WRSOMEIP_BINDING)
        set(SOMEIP_LIBS_OPTION "--someip-libs=wrsomeip")
        set(SOMEIP_COMPILER_DEFINE "-DHAS_WRSOMEIP_BINDING")
else()
        set(SOMEIP_LIBS_OPTION "--someip-libs=vsomeip")
        set(SOMEIP_COMPILER_DEFINE "-DHAS_VSOMEIP_BINDING")
endif()

if(NO_REFERENCE_CHECKING)
        set(SKIP_RC_OPTION "--no-reference-checking")
else()
        set(SKIP_RC_OPTION "")
endif()

set(DDS_LIBS_OPTION "--dds-libs=opendds")
set(DDS_COMPILER_DEFINE "-DHAS_OPENDDS_BINDING")

set(USERDEF_LIBS_OPTION "--user-defined-libs=vsomeip")
set(USERDEF_COMPILER_DEFINE "-DHAS_VSOMEIP_BINDING")

function(add_aragen)
	set(options ALL FORCE_PKGPATH_FALLBACK)
	set(oneValueArgs DESTINATION PROCESS_FQN SCHEMA TARGET)
	set(multiValueArgs ARXMLS)
	cmake_parse_arguments(add_aragen_ARGS "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})
	if(add_aragen_ARGS_FORCE_PKGPATH_FALLBACK)
		set(add_aragen_PKGPATH_ARGUMENT "--force-pkg-path-fallback")
	endif()

	# Arguments, which are common for all invocations of aragen below (for code generation)
	set(add_aragen_COMMON_ARGS
		${SKIP_RC_OPTION}
		-o ${add_aragen_ARGS_DESTINATION}
		-p ${add_aragen_ARGS_PROCESS_FQN}
		-g CODE,RECURSIVE
		${add_aragen_PKGPATH_ARGUMENT}
		${SOMEIP_LIBS_OPTION}
		${DDS_LIBS_OPTION}
		${USERDEF_LIBS_OPTION}
	)

	execute_process(
		COMMAND
		${ARAGEN_PATH}
		--list-files
		${add_aragen_COMMON_ARGS}
		${add_aragen_ARGS_ARXMLS}
		ERROR_VARIABLE aragen_errors
		OUTPUT_VARIABLE aragen_outputs
		RESULT_VARIABLE aragen_return
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)
	if(NOT aragen_return EQUAL 0)
		message(STATUS "aragen_outputs: ${aragen_outputs}")
		message(STATUS "aragen_errors: ${aragen_errors}")
		message(FATAL_ERROR "aragen failed!")
	endif()
	# Add input .arxmls to the list of input files to the configuration process.
	# This is needed so that CMake is re-run, if any of this files are changed,
	# because it might affect which output files the generator produces.
	set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${add_aragen_ARGS_ARXMLS})
	# Export the list of files (sources and headers) to the caller
	set(aragen_hdrs)
	set(aragen_srcs)
	set(aragen_idls)
	foreach(f IN LISTS aragen_outputs)
		if(f MATCHES ".*\\.h")
			list(APPEND aragen_hdrs ${f})
		elseif(f MATCHES ".*\\.cpp")
			list(APPEND aragen_srcs ${f})
		elseif(f MATCHES ".*\\.idl")
			list(APPEND aragen_idls ${f})
		endif()
	endforeach()
	set(${add_aragen_ARGS_TARGET}_HEADERS ${aragen_hdrs} PARENT_SCOPE)
	set(${add_aragen_ARGS_TARGET}_SOURCES ${aragen_srcs} PARENT_SCOPE)
	set(${add_aragen_ARGS_TARGET}_IDLS ${aragen_idls} PARENT_SCOPE)

	# Finally setup custom command/target for invoking the generator
	# (this will happen during build, i.e. upon `make' invocation)
	add_custom_command(
		OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/${add_aragen_ARGS_TARGET}.stamp
		COMMAND
		${ARAGEN_PATH}
		${add_aragen_COMMON_ARGS}
		${add_aragen_VALIDATE_ARGUMENT}
		${add_aragen_ARGS_ARXMLS}
		COMMAND
		${CMAKE_COMMAND} -E touch ${CMAKE_CURRENT_BINARY_DIR}/${add_aragen_ARGS_TARGET}.stamp
		DEPENDS ${add_aragen_ARGS_ARXMLS}
		BYPRODUCTS ${aragen_outputs}
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)

	if(add_aragen_ARGS_ALL)
		set(add_aragen_ALL_VALUE "ALL")
	else()
		set(add_aragen_ALL_VALUE "")
	endif()
	add_custom_target(${add_aragen_ARGS_TARGET} ${add_aragen_ALL_VALUE} DEPENDS ${add_aragen_ARGS_TARGET}.stamp)
endfunction()

if(NOT JSONGEN_PATH)
	set(JSONGEN_PATH ${ARA_ARAGEN_SCRIPT})
endif()

function(add_jsongen)
	set(options LOG_DLT LOG_CONSOLE)
	set(oneValueArgs DESTINATION MACHINE TARGET LOG_FILE LOG_LEVEL)
	set(multiValueArgs ARXMLS)
	cmake_parse_arguments(add_jsongen_ARGS "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

	set(LOG_DLT "")
	if(add_jsongen_ARGS_LOG_DLT)
		set(LOG_DLT "--log-dlt")
	endif()

	set(LOG_CONSOLE "")
	if(add_jsongen_ARGS_LOG_CONSOLE)
		set(LOG_CONSOLE "--log-console")
	endif()

	set(LOG_LEVEL "")
	if(add_jsongen_ARGS_LOG_LEVEL)
		set(LOG_LEVEL "--log-level=${add_jsongen_ARGS_LOG_LEVEL}")
	endif()

	# Arguments, which are common for all invocations of aragen below (for config generation)
	set(add_jsongen_COMMON_ARGS
		${SKIP_RC_OPTION}
		-o ${add_jsongen_ARGS_DESTINATION}
		-m ${add_jsongen_ARGS_MACHINE}
		${SOMEIP_LIBS_OPTION}
		${DDS_LIBS_OPTION}
		${USERDEF_LIBS_OPTION}
	)

	execute_process(
		COMMAND
		${JSONGEN_PATH}
		${add_jsongen_COMMON_ARGS}
		--list-files
		${add_jsongen_ARGS_ARXMLS}
		ERROR_VARIABLE jsongen_errors
		OUTPUT_VARIABLE jsongen_outputs
		RESULT_VARIABLE jsongen_return
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)
	if(NOT jsongen_return EQUAL 0)
		message(STATUS "jsongen_outputs: ${jsongen_outputs}")
		message(STATUS "jsongen_errors: ${jsongen_errors}")
		message(FATAL_ERROR "jsongen failed!")
	endif()

	set(jsongen_path)
	foreach(f IN LISTS jsongen_outputs)
		if(f MATCHES ".*_vsomeip\\.json")
			list(APPEND jsongen_path ${f})
		endif()
	endforeach()
	set(${add_jsongen_ARGS_TARGET}_OUTPUTS ${jsongen_path} PARENT_SCOPE)

	add_custom_command(
		OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/${add_jsongen_ARGS_TARGET}.stamp
		COMMAND
		${JSONGEN_PATH}
		${add_jsongen_COMMON_ARGS}
		${LOG_LEVEL}
		${LOG_DLT}
		${LOG_CONSOLE}
		${add_jsongen_ARGS_ARXMLS}
		COMMAND
		${CMAKE_COMMAND} -E touch ${CMAKE_CURRENT_BINARY_DIR}/${add_jsongen_ARGS_TARGET}.stamp
		DEPENDS ${add_jsongen_ARGS_ARXMLS}
		BYPRODUCTS ${jsongen_outputs}
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)

	add_custom_target(${add_jsongen_ARGS_TARGET} DEPENDS ${add_jsongen_ARGS_TARGET}.stamp)
endfunction()

function(add_em_gen)
	set(options ALL)
	set(oneValueArgs DESTINATION TARGET MACHINE PROCESS_FQN)
	set(multiValueArgs ARXMLS)
	cmake_parse_arguments(em_gen_ARGS "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

	set(em_gen_COMMON_ARGS
		${SKIP_RC_OPTION}
		-o ${em_gen_ARGS_DESTINATION}
	)

        if(DEFINED em_gen_ARGS_PROCESS_FQN)
            set(em_gen_COMMON_ARGS
                ${em_gen_COMMON_ARGS}
                -p ${em_gen_ARGS_PROCESS_FQN}
                -g CONFIG
		${SOMEIP_LIBS_OPTION}
		${DDS_LIBS_OPTION}
		${USERDEF_LIBS_OPTION}
	)
        endif(DEFINED em_gen_ARGS_PROCESS_FQN)

        if(DEFINED em_gen_ARGS_MACHINE)
            set(em_gen_COMMON_ARGS
                ${em_gen_COMMON_ARGS}
		-m ${em_gen_ARGS_MACHINE}
	)
        endif(DEFINED em_gen_ARGS_MACHINE)

	execute_process(
		COMMAND
		${ARAGEN_PATH}
		--list-files
		${em_gen_COMMON_ARGS}
		${em_gen_ARGS_ARXMLS}
		ERROR_VARIABLE aragen_errors
		OUTPUT_VARIABLE aragen_outputs
		RESULT_VARIABLE aragen_return
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)
	if(NOT aragen_return EQUAL 0)
		message(STATUS "aragen_outputs: ${aragen_outputs}")
		message(STATUS "aragen_errors: ${aragen_errors}")
		message(FATAL_ERROR "EM manifests generation failed!")
	endif()
	# Add input .arxmls to the list of input files to the configuration process.
	# This is needed so that CMake is re-run, if any of this files are changed,
	# because it might affect which output files the generator produces.
	set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${em_gen_ARGS_ARXMLS})
	# Export the list of files to the caller
	set(${em_gen_ARGS_TARGET}_OUTPUTS ${aragen_outputs} PARENT_SCOPE)

	# Finally setup custom command/target for invoking the generator
	# (this will happen during build, i.e. upon `make' invocation)
	add_custom_command(
		OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/${em_gen_ARGS_TARGET}.stamp
		COMMAND
		${ARAGEN_PATH}
		${em_gen_COMMON_ARGS}
		${em_gen_ARGS_ARXMLS}
		COMMAND
		${CMAKE_COMMAND} -E touch ${CMAKE_CURRENT_BINARY_DIR}/${em_gen_ARGS_TARGET}.stamp
		DEPENDS ${em_gen_ARGS_ARXMLS}
		BYPRODUCTS ${aragen_outputs}
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)

	if(em_gen_ARGS_ALL)
		set(em_gen_ALL_VALUE "ALL")
	else()
		set(em_gen_ALL_VALUE "")
	endif()
	add_custom_target(${em_gen_ARGS_TARGET} ${em_gen_ALL_VALUE} DEPENDS ${em_gen_ARGS_TARGET}.stamp)
endfunction()

function(add_opendds)
	set(options "")
	set(oneValueArgs APP_NAME DESTINATION PROCESS_FQN SCHEMA TARGET GENERATED_LIB)
	set(multiValueArgs ARXMLS)

	cmake_parse_arguments(add_opendds_ARGS "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

	set(GENERATED_TARGET ${add_opendds_ARGS_APP_NAME}Generated)
	set(OPENDDS_GENERATED_LIB ${GENERATED_TARGET}Lib)
	set(OPENDDS_GEN_DEST ${add_opendds_ARGS_DESTINATION}/net-bindings/opendds)
	set(ARA_GEN_INCLUDE_DEST ${add_opendds_ARGS_DESTINATION}/include)

	add_aragen(
		DESTINATION ${add_opendds_ARGS_DESTINATION}
		TARGET ${GENERATED_TARGET}
		PROCESS_FQN ${add_opendds_ARGS_PROCESS_FQN}
		ARXMLS ${add_opendds_ARGS_ARXMLS}
	)

	add_library(${OPENDDS_GENERATED_LIB} OBJECT ${${GENERATED_TARGET}_SOURCES})
	set_property(TARGET ${OPENDDS_GENERATED_LIB} PROPERTY POSITION_INDEPENDENT_CODE ON)
	add_dependencies(${OPENDDS_GENERATED_LIB} ${GENERATED_TARGET})
	target_compile_definitions(${OPENDDS_GENERATED_LIB} PRIVATE HAS_OPENDDS_BINDING)
	target_include_directories(${OPENDDS_GENERATED_LIB}
	    PRIVATE ${ARA_GEN_INCLUDE_DEST}
	            ${CMAKE_CURRENT_SOURCE_DIR}
	            ${OPENDDS_GEN_DEST})

	foreach(IDL_PATH IN LISTS ${add_opendds_ARGS_APP_NAME}Generated_IDLS)
	    get_filename_component(IDL_DIR ${IDL_PATH} DIRECTORY)
		file(RELATIVE_PATH IDL_DIR ${CMAKE_CURRENT_BINARY_DIR} ${IDL_DIR})
	    OPENDDS_TARGET_SOURCES(${OPENDDS_GENERATED_LIB} ${IDL_PATH}
	        TAO_IDL_OPTIONS -o ${IDL_DIR} -I${OPENDDS_GEN_DEST} -Cw
	        OPENDDS_IDL_OPTIONS -o ${IDL_DIR} -I${OPENDDS_GEN_DEST} -Cw
	    )
	endforeach()

	find_path(DDS_IDL_DIR dds_idl/dds_base_types.idl)
	set(DDS_IDL_GEN_DIR ${DDS_IDL_DIR}/dds_idl)
	set(COMMON_IDL_FILES "${DDS_IDL_GEN_DIR}/dds_base_types.idl;${DDS_IDL_GEN_DIR}/dds_rpc.idl;${DDS_IDL_GEN_DIR}/ara_core.idl")
	file(RELATIVE_PATH DDS_IDL_GEN_DIR ${CMAKE_CURRENT_BINARY_DIR} ${DDS_IDL_GEN_DIR})

	foreach(FILE_NAME ${COMMON_IDL_FILES})
	    OPENDDS_TARGET_SOURCES(${OPENDDS_GENERATED_LIB} ${FILE_NAME}
	      TAO_IDL_OPTIONS -o ${DDS_IDL_GEN_DIR}
	      OPENDDS_IDL_OPTIONS -o ${DDS_IDL_GEN_DIR}
	    )
	endforeach()
endfunction()

function(add_middleware_interfaces)
	set(oneValueArgs DESTINATION SWC_FQN TARGET)
	set(multiValueArgs ARXMLS)
	cmake_parse_arguments(ARGS "" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

	set(COMMON_ARGS
		--output=${ARGS_DESTINATION}
		--software-components=${ARGS_SWC_FQN}
	)

	execute_process(
		COMMAND
			${ARAGEN_PATH}
			--list-files
			${COMMON_ARGS}
			${ARGS_ARXMLS}
		ERROR_VARIABLE aragen_errors
		OUTPUT_VARIABLE aragen_outputs
		RESULT_VARIABLE aragen_return
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)
	if(NOT aragen_return EQUAL 0)
		message(STATUS "aragen_outputs: ${aragen_outputs}")
		message(STATUS "aragen_errors: ${aragen_errors}")
		message(FATAL_ERROR "add_middleware_interfaces: aragen --list-files failed!")
	else()
		message(STATUS "add_middleware_interfaces: aragen --list-files passed")
	endif()

	set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ARGS_ARXMLS})

	# Export the list of files (sources and headers) to the caller
	set(aragen_hdrs)
	set(aragen_srcs)
	foreach(f IN LISTS aragen_outputs)
		if(f MATCHES ".*\\.h")
			list(APPEND aragen_hdrs ${f})
		elseif(f MATCHES ".*\\.cpp")
			list(APPEND aragen_srcs ${f})
		endif()
	endforeach()
	set(${ARGS_TARGET}_HEADERS ${aragen_hdrs} PARENT_SCOPE)
	set(${ARGS_TARGET}_SOURCES ${aragen_srcs} PARENT_SCOPE)
	set(${ARGS_TARGET}_ALL ${aragen_outputs} PARENT_SCOPE)
	set(${ARGS_TARGET}_INCLUDE_DIRS ${ARGS_DESTINATION}/includes/ PARENT_SCOPE)

	set(ARTIFICAL_FILENAME ${CMAKE_CURRENT_BINARY_DIR}/${ARGS_TARGET}.stamp)
	# (this will happen during build, i.e. upon `make' invocation)
	add_custom_command(
		OUTPUT ${ARTIFICAL_FILENAME}
		COMMAND
			${CMAKE_COMMAND} -E remove_directory ${ARGS_DESTINATION}/includes
		COMMAND
			${ARAGEN_PATH}
			${COMMON_ARGS}
			${ARGS_ARXMLS}
		COMMAND
			${CMAKE_COMMAND} -E touch ${ARTIFICAL_FILENAME}
		DEPENDS ${ARGS_ARXMLS}
		BYPRODUCTS ${aragen_outputs}
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)

	add_custom_target(${ARGS_TARGET} ALL DEPENDS ${ARTIFICAL_FILENAME})
	set_directory_properties(PROPERTIES ADDITIONAL_MAKE_CLEAN_FILES ${ARGS_DESTINATION})
endfunction()

function(add_process_artifacts)
	set(options CODE CONFIG)
	set(oneValueArgs DESTINATION PROCESS_FQN TARGET)
	set(multiValueArgs ARXMLS)
	cmake_parse_arguments(ARGS "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

	set(GENERATION_OPTIONS "ALL")
	if(ARGS_CODE AND ARGS_CONFIG)
		message(FATAL_ERROR "options CODE and CONFIG are mutually exclusive, skip both if you need to generate all.")
	endif()
	if(ARGS_CODE)
		set(GENERATION_OPTIONS "CODE")
	endif()
	if(ARGS_CONFIG)
		set(GENERATION_OPTIONS "CONFIG")
	endif()


	set(COMMON_ARGS
		--output=${ARGS_DESTINATION}
		--processes=${ARGS_PROCESS_FQN}
		--generate=${GENERATION_OPTIONS}
		${SOMEIP_LIBS_OPTION}
		${DDS_LIBS_OPTION}
		${USERDEF_LIBS_OPTION}
	)

	execute_process(
		COMMAND
			${ARAGEN_PATH}
				--list-files
				${COMMON_ARGS}
				${ARGS_ARXMLS}
		ERROR_VARIABLE aragen_errors
		OUTPUT_VARIABLE aragen_outputs
		RESULT_VARIABLE aragen_return
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)
	if(NOT aragen_return EQUAL 0)
		message(STATUS "aragen_outputs: ${aragen_outputs}")
		message(STATUS "aragen_errors: ${aragen_errors}")
		message(FATAL_ERROR "add_process_artifacts: aragen --list-files failed!")
	else()
		message(STATUS "add_process_artifacts: aragen --list-files passed")
	endif()

	set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ARGS_ARXMLS})

	# Export the list of files (sources and headers) to the caller
	set(aragen_hdrs)
	set(aragen_srcs)
	set(aragen_jsons)
	foreach(f IN LISTS aragen_outputs)
		if(f MATCHES ".*\\.h")
			list(APPEND aragen_hdrs ${f})
		elseif(f MATCHES ".*\\.cpp")
			list(APPEND aragen_srcs ${f})
		elseif(f MATCHES ".*\\.json")
			list(APPEND aragen_jsons ${f})
		endif()
	endforeach()
	set(${ARGS_TARGET}_HEADERS ${aragen_hdrs} PARENT_SCOPE)
	set(${ARGS_TARGET}_SOURCES ${aragen_srcs} PARENT_SCOPE)
	set(${ARGS_TARGET}_CONFIGS ${aragen_jsons} PARENT_SCOPE)
	set(${ARGS_TARGET}_ALL ${aragen_outputs} PARENT_SCOPE)
	set(${ARGS_TARGET}_INCLUDE_DIRS ${ARGS_DESTINATION}/net-bindings/ PARENT_SCOPE)

	set(ARTIFICAL_FILENAME ${CMAKE_CURRENT_BINARY_DIR}/${ARGS_TARGET}.stamp)
	# (this will happen during build, i.e. upon `make' invocation)
	add_custom_command(
		OUTPUT ${ARTIFICAL_FILENAME}
		COMMAND
			${CMAKE_COMMAND} -E remove_directory ${ARGS_DESTINATION}/processes
		COMMAND
			${CMAKE_COMMAND} -E remove_directory ${ARGS_DESTINATION}/net-bindings
		COMMAND
			${ARAGEN_PATH}
			${COMMON_ARGS}
			${ARGS_ARXMLS}
		COMMAND
			${CMAKE_COMMAND} -E touch ${ARTIFICAL_FILENAME}
		DEPENDS ${ARGS_ARXMLS}
		BYPRODUCTS ${aragen_outputs}
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)

	add_custom_target(${ARGS_TARGET} ALL DEPENDS ${ARTIFICAL_FILENAME})
	set_directory_properties(PROPERTIES ADDITIONAL_MAKE_CLEAN_FILES ${ARGS_DESTINATION})
endfunction()

function(add_machine_artifacts)
	set(oneValueArgs DESTINATION MACHINE_FQN TARGET)
	set(multiValueArgs ARXMLS)
	cmake_parse_arguments(ARGS "" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

	set(COMMON_ARGS
		--output=${ARGS_DESTINATION}
		--machines=${ARGS_MACHINE_FQN}
		--log-console
		--log-dlt
		${SOMEIP_LIBS_OPTION}
		${DDS_LIBS_OPTION}
		${USERDEF_LIBS_OPTION}
	)

	execute_process(
		COMMAND
			${ARAGEN_PATH}
				--list-files
				${COMMON_ARGS}
				${ARGS_ARXMLS}
		ERROR_VARIABLE aragen_errors
		OUTPUT_VARIABLE aragen_outputs
		RESULT_VARIABLE aragen_return
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)
	if(NOT aragen_return EQUAL 0)
		message(STATUS "aragen_outputs: ${aragen_outputs}")
		message(STATUS "aragen_errors: ${aragen_errors}")
		message(FATAL_ERROR "add_machine_artifacts: aragen --list-files failed!")
	else()
		message(STATUS "add_machine_artifacts: aragen --list-files passed")
	endif()

	set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ARGS_ARXMLS})

	# Export the list of files (sources and headers) to the caller
	set(${ARGS_TARGET}_ALL ${aragen_outputs} PARENT_SCOPE)
	foreach(f IN LISTS aragen_outputs)
		if(f MATCHES ".*machine_manifest\\.json")
			set(${ARGS_TARGET}_MACHINE_MANIFEST ${f} PARENT_SCOPE)
		elseif(f MATCHES ".*network_interfaces")
			set(${ARGS_TARGET}_NETWORK_INTERFACES ${f} PARENT_SCOPE)
		else()
			set(${ARGS_TARGET}_BINDING ${f} PARENT_SCOPE)
		endif()
	endforeach()

	set(ARTIFICAL_FILENAME ${CMAKE_CURRENT_BINARY_DIR}/${ARGS_TARGET}.stamp)
	# (this will happen during build, i.e. upon `make' invocation)
	add_custom_command(
		OUTPUT ${ARTIFICAL_FILENAME}
		COMMAND
			${CMAKE_COMMAND} -E remove_directory ${ARGS_DESTINATION}/machines
		COMMAND
			${ARAGEN_PATH}
			${COMMON_ARGS}
			${ARGS_ARXMLS}
		COMMAND
			${CMAKE_COMMAND} -E touch ${ARTIFICAL_FILENAME}
		DEPENDS ${ARGS_ARXMLS}
		BYPRODUCTS ${aragen_outputs}
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)

	add_custom_target(${ARGS_TARGET} ALL DEPENDS ${ARTIFICAL_FILENAME})
	set_directory_properties(PROPERTIES ADDITIONAL_MAKE_CLEAN_FILES ${ARGS_DESTINATION})
endfunction()

function(add_swcl_artifacts)
	set(oneValueArgs DESTINATION SWCL_FQN TARGET)
	set(multiValueArgs ARXMLS)
	cmake_parse_arguments(ARGS "" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

	set(COMMON_ARGS
		--output=${ARGS_DESTINATION}
		--swcls=${ARGS_SWCL_FQN}
	)

	execute_process(
		COMMAND
			${ARAGEN_PATH}
				--list-files
				${COMMON_ARGS}
				${ARGS_ARXMLS}
		ERROR_VARIABLE aragen_errors
		OUTPUT_VARIABLE aragen_outputs
		RESULT_VARIABLE aragen_return
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)
	if(NOT aragen_return EQUAL 0)
		message(STATUS "aragen_outputs: ${aragen_outputs}")
		message(STATUS "aragen_errors: ${aragen_errors}")
		message(FATAL_ERROR "add_swcl_artifacts: aragen --list-files failed!")
	else()
		message(STATUS "add_swcl_artifacts: aragen --list-files passed")
	endif()

  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ARGS_ARXMLS})

	# Export the list of files (sources and headers) to the caller
	set(${ARGS_TARGET}_ALL ${aragen_outputs} PARENT_SCOPE)
	foreach(f IN LISTS aragen_outputs)
		if(f MATCHES ".*SWCL_MANIFEST\\.json")
			set(${ARGS_TARGET}_MACHINE_MANIFEST ${f} PARENT_SCOPE)
		endif()
	endforeach()

	set(ARTIFICAL_FILENAME ${CMAKE_CURRENT_BINARY_DIR}/${ARGS_TARGET}.stamp)
	# (this will happen during build, i.e. upon `make' invocation)
	add_custom_command(
		OUTPUT ${ARTIFICAL_FILENAME}
		COMMAND
			${CMAKE_COMMAND} -E remove_directory ${ARGS_DESTINATION}/swcls
		COMMAND
			${ARAGEN_PATH}
			${COMMON_ARGS}
			${ARGS_ARXMLS}
		COMMAND
			${CMAKE_COMMAND} -E touch ${ARTIFICAL_FILENAME}
		DEPENDS ${ARGS_ARXMLS}
		BYPRODUCTS ${aragen_outputs}
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)

	add_custom_target(${ARGS_TARGET} ALL DEPENDS ${ARTIFICAL_FILENAME})
	set_directory_properties(PROPERTIES ADDITIONAL_MAKE_CLEAN_FILES ${ARGS_DESTINATION})
endfunction()

function(add_swp_artifacts)
	set(oneValueArgs DESTINATION SWP_FQN TARGET)
	set(multiValueArgs ARXMLS)
	cmake_parse_arguments(ARGS "" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

	set(COMMON_ARGS
		--output=${ARGS_DESTINATION}
		--swps=${ARGS_SWP_FQN}
	)

	execute_process(
		COMMAND
			${ARAGEN_PATH}
				--list-files
				${COMMON_ARGS}
				${ARGS_ARXMLS}
		ERROR_VARIABLE aragen_errors
		OUTPUT_VARIABLE aragen_outputs
		RESULT_VARIABLE aragen_return
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)
	if(NOT aragen_return EQUAL 0)
		message(STATUS "aragen_outputs: ${aragen_outputs}")
		message(STATUS "aragen_errors: ${aragen_errors}")
		message(FATAL_ERROR "add_swp_artifacts: aragen --list-files failed!")
	else()
		message(STATUS "add_swp_artifacts: aragen --list-files passed")
	endif()

	set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ARGS_ARXMLS})

	# Export the list of files (sources and headers) to the caller
	set(${ARGS_TARGET}_ALL ${aragen_outputs} PARENT_SCOPE)
	foreach(f IN LISTS aragen_outputs)
		if(f MATCHES ".*SWP_MANIFEST\\.json")
			set(${ARGS_TARGET}_MACHINE_MANIFEST ${f} PARENT_SCOPE)
		endif()
	endforeach()

	set(ARTIFICAL_FILENAME ${CMAKE_CURRENT_BINARY_DIR}/${ARGS_TARGET}.stamp)
	# (this will happen during build, i.e. upon `make' invocation)
	add_custom_command(
		OUTPUT ${ARTIFICAL_FILENAME}
		COMMAND
			${CMAKE_COMMAND} -E remove_directory ${ARGS_DESTINATION}/swps
		COMMAND
			${ARAGEN_PATH}
			${COMMON_ARGS}
			${ARGS_ARXMLS}
		COMMAND
			${CMAKE_COMMAND} -E touch ${ARTIFICAL_FILENAME}
		DEPENDS ${ARGS_ARXMLS}
		BYPRODUCTS ${aragen_outputs}
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)

	add_custom_target(${ARGS_TARGET} ALL DEPENDS ${ARTIFICAL_FILENAME})
	set_directory_properties(PROPERTIES ADDITIONAL_MAKE_CLEAN_FILES ${ARGS_DESTINATION})
endfunction()

function(add_types)
	set(oneValueArgs DESTINATION TYPES_FQN TARGET)
	set(multiValueArgs ARXMLS)
	cmake_parse_arguments(ARGS "" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

	set(COMMON_ARGS
		--output=${ARGS_DESTINATION}
		--types=${ARGS_TYPES_FQN}
	)

	execute_process(
		COMMAND
			${ARAGEN_PATH}
				--list-files
				${COMMON_ARGS}
				${ARGS_ARXMLS}
		ERROR_VARIABLE aragen_errors
		OUTPUT_VARIABLE aragen_outputs
		RESULT_VARIABLE aragen_return
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)
	if(NOT aragen_return EQUAL 0)
		message(STATUS "aragen_outputs: ${aragen_outputs}")
		message(STATUS "aragen_errors: ${aragen_errors}")
		message(FATAL_ERROR "add_types: aragen --list-files failed!")
	else()
	    message(STATUS "add_types: aragen --list-files passed")
	endif()

	set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ARGS_ARXMLS})

	# Export the list of headers to the caller
	set(${ARGS_TARGET}_ALL ${aragen_outputs} PARENT_SCOPE)
	foreach(f IN LISTS aragen_outputs)
	    set(${ARGS_TARGET}_BINDING ${f} PARENT_SCOPE)
	endforeach()

	set(ARTIFICAL_FILENAME ${CMAKE_CURRENT_BINARY_DIR}/${ARGS_TARGET}.stamp)
	# (this will happen during build, i.e. upon `make' invocation)
	add_custom_command(
		OUTPUT ${ARTIFICAL_FILENAME}
		COMMAND
			${CMAKE_COMMAND} -E remove_directory ${ARGS_DESTINATION}/include
		COMMAND
			${ARAGEN_PATH}
			${COMMON_ARGS}
			${ARGS_ARXMLS}
		COMMAND
			${CMAKE_COMMAND} -E touch ${ARTIFICAL_FILENAME}
		DEPENDS ${ARGS_ARXMLS}
		BYPRODUCTS ${aragen_outputs}
		WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	)

	add_custom_target(${ARGS_TARGET} ALL DEPENDS ${ARTIFICAL_FILENAME})
	set_directory_properties(PROPERTIES ADDITIONAL_MAKE_CLEAN_FILES ${ARGS_DESTINATION})
endfunction()
