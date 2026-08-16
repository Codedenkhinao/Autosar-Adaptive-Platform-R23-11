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

function(add_software_package)
	find_program(JQ "jq")
	if ("${JQ}" STREQUAL "JQ-NOTFOUND")
		message(FATAL_ERROR "add_software_package requires that jq be installed in the PATH")
	endif()

	find_program(BOTAN "botan" HINTS $ENV{botan_prefix}/bin)
	if ("${BOTAN}" STREQUAL "BOTAN-NOTFOUND")
		message(FATAL_ERROR "add_software_package requires that botan be installed in the PATH or in \${botan_prefix}")
	else()
		# need to add library path to the call
		if(DEFINED ENV{botan_prefix})
			set(LD_LIB_BOTAN "LD_LIBRARY_PATH=$ENV{botan_prefix}/lib")
		endif()
	endif()

	set(oneValueArgs SWP_TARGET PACKAGE_NAME PACKAGE_VERSION ACTION_TYPE APP_MANIFEST APP_PER)
	cmake_parse_arguments(add_swp_ARGS "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})
	
	if (NOT DEFINED add_swp_ARGS_SWP_TARGET )
		message(WARNING "add_software_package: Missing SWP_TARGET")
	endif()
	
	if (NOT DEFINED add_swp_ARGS_PACKAGE_NAME)
		message(WARNING "add_software_package: Missing PACKAGE_NAME")
	endif()
	
	if (NOT DEFINED add_swp_ARGS_PACKAGE_VERSION)
		message(WARNING "add_software_package: Missing PACKAGE_VERSION")
	endif()
	
	if (NOT DEFINED add_swp_ARGS_ACTION_TYPE)
		message(WARNING "add_software_package: Missing ACTION_TYPE")
	endif()
	
	if (NOT DEFINED add_swp_ARGS_APP_MANIFEST OR NOT EXISTS ${add_swp_ARGS_APP_MANIFEST})
		message(WARNING "add_software_package: Missing or invalid APP_MANIFEST")
	endif()
	
	if (NOT DEFINED add_swp_ARGS_APP_PER OR NOT EXISTS ${add_swp_ARGS_APP_PER})
		message(WARNING "add_software_package: Missing or invalid APP_PER")
	endif()
	
	set(SWP_NAME "${add_swp_ARGS_PACKAGE_NAME}_${add_swp_ARGS_PACKAGE_VERSION}_${add_swp_ARGS_ACTION_TYPE}")

	add_custom_command(OUTPUT ${SWP_NAME}.zip
	COMMAND echo "Creating ${SWP_NAME}.zip"
	COMMAND jq -M '.+{actionType:"${add_swp_ARGS_ACTION_TYPE}",shortName:"${add_swp_ARGS_PACKAGE_NAME}"}'
		${TEMPLATE_SWPKG_MANIFEST}  > SWPKG_MANIFEST.json
	COMMAND jq -M '.+{shortName:"${add_swp_ARGS_PACKAGE_NAME}",version:"${add_swp_ARGS_PACKAGE_VERSION}"}'
		${TEMPLATE_SWCL_MANIFEST}  > SWCL_MANIFEST.json
	COMMAND rm -f ${SWP_NAME}.zip
	COMMAND mkdir -p ${SWP_NAME}/${add_swp_ARGS_PACKAGE_NAME}/bin
				${SWP_NAME}/${add_swp_ARGS_PACKAGE_NAME}/etc
				${SWP_NAME}/${add_swp_ARGS_PACKAGE_NAME}/var
	COMMAND ln -sf ${CMAKE_CURRENT_BINARY_DIR}/SWPKG_MANIFEST.json ${CMAKE_CURRENT_BINARY_DIR}/SWCL_MANIFEST.json ${SWP_NAME}/
	COMMAND if [ -e \"${add_swp_ARGS_SWP_TARGET}\"  ] \;
		then ln -sf ${add_swp_ARGS_SWP_TARGET}/* ${SWP_NAME}/${add_swp_ARGS_PACKAGE_NAME}/bin \; fi
	COMMAND if [ -e \"${add_swp_ARGS_APP_MANIFEST}\" ] \;
		then ln -sf ${add_swp_ARGS_APP_MANIFEST}/* ${SWP_NAME}/${add_swp_ARGS_PACKAGE_NAME}/etc \; fi
	COMMAND if [ -e \"${add_swp_ARGS_APP_PER}\" ] \;
		then ln -sf ${add_swp_ARGS_APP_PER} ${SWP_NAME}/${add_swp_ARGS_PACKAGE_NAME}/var \; fi
	# add SHA256 hashes for all vendor supplied files
	COMMAND ${INSERT_CHECKSUM_SCRIPT} -f ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME} -m SWCL_MANIFEST.json -a SHA-256 -e SWPKG_MANIFEST.json
	# add the vendor certificate to the cluster manifest, needs to remove all linebreaks
	COMMAND jq \"setpath\([\\\"vendorSignature\\\"]\; \\\"`tr -d '\\n' <${VENDOR_CRT}`\\\"\)\" ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWCL_MANIFEST.json > ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWCL_MANIFEST.json.tmp
	COMMAND mv ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWCL_MANIFEST.json.tmp ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWCL_MANIFEST.json
	# sign the hash file with the vendor public key
	COMMAND ${LD_LIB_BOTAN} ${BOTAN} sign ${VENDOR_KEY} ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWCL_MANIFEST.json > ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWCL_MANIFEST.sig
	# packager steps
	# add SHA256 checksums for all files
	COMMAND ${INSERT_CHECKSUM_SCRIPT} -f ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME} -m SWPKG_MANIFEST.json -a SHA-256
	# add the packager certificate to the package manifest, needs to remove all linebreaks
	COMMAND jq \"setpath\([\\\"packagerSignature\\\"]\; \\\"`tr -d '\\n' <${PACKAGER_CRT}`\\\"\)\" ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWPKG_MANIFEST.json > ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWPKG_MANIFEST.json.tmp
	COMMAND mv ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWPKG_MANIFEST.json.tmp ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWPKG_MANIFEST.json
	# sign the SWPKG_MANIFEST with the packager key
	COMMAND ${LD_LIB_BOTAN} ${BOTAN} sign ${PACKAGER_KEY} ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWPKG_MANIFEST.json > ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWPKG_MANIFEST.sig
	COMMAND cd ${SWP_NAME} \;
		zip -r ../${SWP_NAME}.zip
			SWPKG_MANIFEST.json
			SWPKG_MANIFEST.sig
			SWCL_MANIFEST.json
			SWCL_MANIFEST.sig
			${add_swp_ARGS_PACKAGE_NAME}
	DEPENDS ${add_swp_ARGS_SWP_TARGET} ${add_swp_ARGS_APP_MANIFEST} ${add_swp_ARGS_APP_PER}
	)

	add_custom_target(swp ALL
	DEPENDS ${SWP_NAME}.zip
	)

endfunction()


function(add_self_defined_software_package)
	find_program(JQ "jq")
	if ("${JQ}" STREQUAL "JQ-NOTFOUND")
		message(FATAL_ERROR "add_software_package requires that jq be installed in the PATH")
	endif()

	find_program(BOTAN "botan" HINTS $ENV{botan_prefix}/bin)
	if ("${BOTAN}" STREQUAL "BOTAN-NOTFOUND")
		message(FATAL_ERROR "add_software_package requires that botan be installed in the PATH or in \${botan_prefix}")
	else()
		# need to add library path to the call
		if(DEFINED ENV{botan_prefix})
			set(LD_LIB_BOTAN "LD_LIBRARY_PATH=$ENV{botan_prefix}/lib")
		endif()
	endif()

	set(oneValueArgs SWP_TARGET PACKAGE_NAME PACKAGE_VERSION ACTION_TYPE APP_MANIFEST APP_PER SWCL_MANIFEST SWPKG_MANIFEST)
	cmake_parse_arguments(add_swp_ARGS "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})
	
	if (NOT DEFINED add_swp_ARGS_SWP_TARGET )
		message(WARNING "add_self_defined_software_package: Missing SWP_TARGET")
	endif()
	
	if (NOT DEFINED add_swp_ARGS_PACKAGE_NAME)
		message(WARNING "add_self_defined_software_package: Missing PACKAGE_NAME")
	endif()
	
	if (NOT DEFINED add_swp_ARGS_PACKAGE_VERSION)
		message(WARNING "add_self_defined_software_package: Missing PACKAGE_VERSION")
	endif()
	
	if (NOT DEFINED add_swp_ARGS_ACTION_TYPE)
		message(WARNING "add_self_defined_software_package: Missing ACTION_TYPE")
	endif()
	
	if (NOT DEFINED add_swp_ARGS_APP_MANIFEST OR NOT EXISTS ${add_swp_ARGS_APP_MANIFEST})
		message(WARNING "add_self_defined_software_package: Missing or invalid APP_MANIFEST")
	endif()
	
	if (NOT DEFINED add_swp_ARGS_APP_PER OR NOT EXISTS ${add_swp_ARGS_APP_PER})
		message(WARNING "add_self_defined_software_package: Missing or invalid APP_PER")
	endif()
	
	if (NOT DEFINED add_swp_ARGS_SWCL_MANIFEST OR NOT EXISTS ${add_swp_ARGS_SWCL_MANIFEST})
		message(WARNING "add_self_defined_software_package: Missing or invalid SWCL_MANIFEST")
	endif()
	if (NOT DEFINED add_swp_ARGS_SWPKG_MANIFEST OR NOT EXISTS ${add_swp_ARGS_SWPKG_MANIFEST})
		message(WARNING "add_self_defined_software_package: Missing or invalid SWPKG_MANIFEST")
	endif()
	
	set(SWP_NAME "${add_swp_ARGS_PACKAGE_NAME}_${add_swp_ARGS_PACKAGE_VERSION}_${add_swp_ARGS_ACTION_TYPE}")

	add_custom_command(OUTPUT ${SWP_NAME}.zip
	COMMAND echo "Creating ${SWP_NAME}.zip"
	COMMAND rm -f ${SWP_NAME}.zip
	COMMAND mkdir -p ${SWP_NAME}/${add_swp_ARGS_PACKAGE_NAME}/bin
				${SWP_NAME}/${add_swp_ARGS_PACKAGE_NAME}/etc
				${SWP_NAME}/${add_swp_ARGS_PACKAGE_NAME}/var
	COMMAND cp ${add_swp_ARGS_SWCL_MANIFEST} ${add_swp_ARGS_SWPKG_MANIFEST} ${SWP_NAME}/
	COMMAND if [ -e \"${add_swp_ARGS_SWP_TARGET}\"  ] \;
		then ln -sf ${CMAKE_CURRENT_BINARY_DIR}/${add_swp_ARGS_SWP_TARGET} ${SWP_NAME}/${add_swp_ARGS_PACKAGE_NAME}/bin \; fi
	COMMAND if [ -e \"${add_swp_ARGS_APP_MANIFEST}\" ] \;
		then ln -sf ${add_swp_ARGS_APP_MANIFEST} ${SWP_NAME}/${add_swp_ARGS_PACKAGE_NAME}/etc/MANIFEST.json \; fi
	COMMAND if [ -e \"${add_swp_ARGS_APP_PER}\" ] \;
		then ln -sf ${add_swp_ARGS_APP_PER} ${SWP_NAME}/${add_swp_ARGS_PACKAGE_NAME}/var \; fi
	# add SHA256 hashes for all vendor supplied files
	COMMAND ${INSERT_CHECKSUM_SCRIPT} -f ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME} -m SWCL_MANIFEST.json -a SHA-256 -e SWPKG_MANIFEST.json
	# add the vendor certificate to the cluster manifest, needs to remove all linebreaks
	COMMAND jq \"setpath\([\\\"vendorSignature\\\"]\; \\\"`tr -d '\\n' <${VENDOR_CRT}`\\\"\)\" ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWCL_MANIFEST.json > ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWCL_MANIFEST.json.tmp
	COMMAND mv ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWCL_MANIFEST.json.tmp ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWCL_MANIFEST.json
	# sign the hash file with the vendor public key
	COMMAND ${LD_LIB_BOTAN} ${BOTAN} sign ${VENDOR_KEY} ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWCL_MANIFEST.json > ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWCL_MANIFEST.sig
	# packager steps
	# add SHA256 checksums for all files
	COMMAND ${INSERT_CHECKSUM_SCRIPT} -f ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME} -m SWPKG_MANIFEST.json -a SHA-256
	# add the packager certificate to the package manifest, needs to remove all linebreaks
	COMMAND jq \"setpath\([\\\"packagerSignature\\\"]\; \\\"`tr -d '\\n' <${PACKAGER_CRT}`\\\"\)\" ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWPKG_MANIFEST.json > ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWPKG_MANIFEST.json.tmp
	COMMAND mv ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWPKG_MANIFEST.json.tmp ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWPKG_MANIFEST.json
	# sign the SWPKG_MANIFEST with the packager key
	COMMAND ${LD_LIB_BOTAN} ${BOTAN} sign ${PACKAGER_KEY} ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWPKG_MANIFEST.json > ${CMAKE_CURRENT_BINARY_DIR}/${SWP_NAME}/SWPKG_MANIFEST.sig
	COMMAND cd ${SWP_NAME} \;
		zip -r ../${SWP_NAME}.zip
			SWPKG_MANIFEST.json
			SWPKG_MANIFEST.sig
			SWCL_MANIFEST.json
			SWCL_MANIFEST.sig
			${add_swp_ARGS_PACKAGE_NAME}
	DEPENDS ${add_swp_ARGS_SWP_TARGET} ${add_swp_ARGS_APP_MANIFEST} ${add_swp_ARGS_APP_PER}
	)

	add_custom_target(swp ALL
	DEPENDS ${SWP_NAME}.zip
	)

endfunction()

function(generate_vehicle_package)

	set(oneValueArgs MAJOR_VERSION MINOR_VERSION ARXML_INPUT PRIVATE_KEY WORKING_DIRECTORY)
	set(multiValueArgs CERTIFICATE_FILES)

	cmake_parse_arguments(gen_vpkg_ARGS "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

	if (NOT DEFINED  gen_vpkg_ARGS_MAJOR_VERSION)
		message(WARNING "gen_vpkg_ARGS_MAJOR_VERSION: Missing MAJOR_VERSION")
	endif()

	if (NOT DEFINED  gen_vpkg_ARGS_MINOR_VERSION)
		message(WARNING "gen_vpkg_ARGS_MINOR_VERSION: Missing MINOR_VERSION")
	endif()

	if (NOT DEFINED gen_vpkg_ARGS_CERTIFICATE_FILES)
		message(WARNING "gen_vpkg_ARGS_CERTIFICATE_FILES: Missing or invalid CERTIFICATE_FILES")
	endif()

	# the arxml input might be dynamically created, so existence cannot be checked at configure time
	if (NOT DEFINED gen_vpkg_ARGS_ARXML_INPUT)
		message(FATAL_ERROR "gen_vpkg_ARGS_ARXML_INPUT: Missing or invalid ARXML_INPUT")
	endif()

	if (NOT DEFINED gen_vpkg_ARGS_PRIVATE_KEY OR NOT EXISTS ${gen_vpkg_ARGS_PRIVATE_KEY})
		message(FATAL_ERROR "gen_vpkg_ARGS_PRIVATE_KEY: Missing or invalid PRIVATE_KEY")
	endif()

	if (NOT DEFINED gen_vpkg_ARGS_WORKING_DIRECTORY OR NOT EXISTS ${gen_vpkg_ARGS_WORKING_DIRECTORY})
		message(FATAL_ERROR "gen_vpkg_ARGS_WORKING_DIRECTORY: Missing WORKING_DIRECTORY")
	endif()

	get_filename_component(ARXML_NAME ${gen_vpkg_ARGS_ARXML_INPUT} NAME_WE)

	add_custom_command (OUTPUT ${ARXML_NAME}.arvp
	COMMAND ${VEHICLE_PCKG_GEN_SCRIPT} 
			-maj ${gen_vpkg_ARGS_MAJOR_VERSION}
			-min ${gen_vpkg_ARGS_MINOR_VERSION}
			-f ${gen_vpkg_ARGS_CERTIFICATE_FILES}
			-i ${gen_vpkg_ARGS_ARXML_INPUT}
			-p ${gen_vpkg_ARGS_PRIVATE_KEY}
	DEPENDS ${gen_vpkg_ARGS_ARXML_INPUT} ${gen_vpkg_ARGS_PRIVATE_KEY}
	WORKING_DIRECTORY ${gen_vpkg_ARGS_WORKING_DIRECTORY})

	add_custom_target(
		gen_veh_pack_${ARXML_NAME} ALL
		DEPENDS ${ARXML_NAME}.arvp
	)
endfunction()

function(create_classic_swp)
	set(oneValueArgs OUTPUT_FILE INPUT_DIR)
	cmake_parse_arguments(gen_cswp_ARGS "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

	if (NOT DEFINED  gen_cswp_ARGS_OUTPUT_FILE)
		message(FATAL_ERROR "gen_cswp_ARGS_OUTPUT_FILE: Missing OUTPUT_FILE")
	endif()
	if (NOT DEFINED  gen_cswp_ARGS_INPUT_DIR)
		message(FATAL_ERROR "gen_cswp_ARGS_INPUT_DIR: Missing INPUT_DIR")
	endif()
	file(GLOB INPUT_DATA "${gen_cswp_ARGS_INPUT_DIR}/*.hex")
	add_custom_command(
		COMMAND ${CMAKE_COMMAND} -E tar "cf" "${gen_cswp_ARGS_OUTPUT_FILE}" --format=zip -- "${gen_cswp_ARGS_INPUT_DIR}/PROG_CONF.json" ${INPUT_DATA}
		WORKING_DIRECTORY "${gen_cswp_ARGS_INPUT_DIR}"
		OUTPUT  "${gen_cswp_ARGS_OUTPUT_FILE}"
		DEPENDS "${gen_cswp_ARGS_INPUT_DIR}/PROG_CONF.json" ${INPUT_DATA}
		COMMENT "Zipping to ${gen_cswp_ARGS_OUTPUT_FILE}."
	)
	get_filename_component(SWP_NAME ${gen_cswp_ARGS_OUTPUT_FILE} NAME_WE)
	add_custom_target(
		gen_classic_swp_pack_${SWP_NAME} ALL DEPENDS ${SWP_NAME}.zip
	)
endfunction()
