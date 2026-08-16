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

set(LIBRARY_NAME "ara_keyvaluestorage")

add_library(
	${LIBRARY_NAME}
		key_value_storage_impl.cpp
		key_value_storage_schema.cpp
		compare_versions.cpp
)

target_include_directories(
	${LIBRARY_NAME}
	PUBLIC
		$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public/>
		$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/src/update-per/>
		$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/src/redundancy/>
		$<INSTALL_INTERFACE:include>
	PRIVATE
		$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/internal/>
		$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/private/>
)

target_link_libraries(
	${LIBRARY_NAME}
	PUBLIC
		Boost::filesystem
	PRIVATE
		ara::ara_fileaccess
		ara::ara_kvsparser
		ara::ara_kvstype
		ara::ara_manifestaccess
		ara::ara_per_utility
		# ara::ara_updateper
		ara::ara_redundancy
		ara::core-types
		ara::core
		Threads::Threads
)
# Due to CMake issue #19387, no target is created by the PkgConfig module for header-only libraries such as RapidJSON
# when installing into the default system paths, as is done in typical Yocto builds.
# As a workaround, omit "linking" in that case (which still works, because the headers are then found anyway).
if(TARGET PkgConfig::RapidJSON)
	target_link_libraries(${LIBRARY_NAME} PUBLIC PkgConfig::RapidJSON)
endif()

set_target_properties(
	${LIBRARY_NAME}
	PROPERTIES
		SOVERSION ${PROJECT_VERSION_MAJOR}
		VERSION ${PROJECT_VERSION}
		CXX_STANDARD 14
		OUTPUT_NAME ${LIBRARY_NAME}
		EXPORT_NAME ${LIBRARY_NAME}
		POSITION_INDEPENDENT_CODE ON
)

add_library(ara::${LIBRARY_NAME} ALIAS ${LIBRARY_NAME})

install(
	TARGETS ${LIBRARY_NAME}
	EXPORT ${PROJECT_NAME}-targets
	ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
	LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
)

if (ARA_ENABLE_TESTS)
	add_subdirectory(test)
endif ()
