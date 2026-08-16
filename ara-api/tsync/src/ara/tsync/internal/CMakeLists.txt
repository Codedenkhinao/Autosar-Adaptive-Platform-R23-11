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

set(LIBRARY_NAME "ara_tsync")
set(PROJECT_NAME "ara-tsync")
set(ARA_TSYNC_INCLUDE_DIR "include")

add_library(tsync
	posix_wrapper.cpp
	clock_data.cpp
	clock.cpp
	raw_clock.cpp
	raw_clock_data.cpp
	specifier_mapping.cpp
)

target_include_directories(tsync
	PUBLIC
		$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public>
		$<INSTALL_INTERFACE:${ARA_TSYNC_INCLUDE_DIR}>
	PRIVATE
		$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/private>
)

target_link_libraries(tsync
	PUBLIC
		ara::core-types
		Threads::Threads
		rt
)

set(TSYNC_PUBLIC_HEADERS
	${PROJECT_SOURCE_DIR}/include/public/ara/tsync/synchronized_time_base_consumer.h
	${PROJECT_SOURCE_DIR}/include/public/ara/tsync/synchronized_time_base_provider.h
	${PROJECT_SOURCE_DIR}/include/public/ara/tsync/synchronized_time_base_status.h
	${PROJECT_SOURCE_DIR}/include/public/ara/tsync/time_precision_measurement_type.h
	${PROJECT_SOURCE_DIR}/include/public/ara/tsync/time_validation_measurement_types.h
	${PROJECT_SOURCE_DIR}/include/public/ara/tsync/timestamp.h
)

set_target_properties(tsync PROPERTIES
	OUTPUT_NAME ${LIBRARY_NAME}
	PUBLIC_HEADER "${TSYNC_PUBLIC_HEADERS}"
	EXPORT_NAME tsync
	POSITION_INDEPENDENT_CODE ON
)

# -----------------------------

# Generate *.pc file
include(FindPkgConfig)
if(PKG_CONFIG_FOUND)
	set(LIBRARIES "-lara_tsync")
	configure_file(${PROJECT_SOURCE_DIR}/files/pkgconfig/${PROJECT_NAME}.pc.in ${PROJECT_NAME}.pc @ONLY)
	install(
		FILES ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.pc
		DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
	)
endif()

# Generate *-config.cmake file
include(CMakePackageConfigHelpers)
configure_package_config_file(
	${PROJECT_SOURCE_DIR}/files/cmake/${PROJECT_NAME}-config.cmake.in
	${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config.cmake
	INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
	NO_CHECK_REQUIRED_COMPONENTS_MACRO
)
# Generate *-config-version.cmake file
write_basic_package_version_file(
	${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config-version.cmake
	COMPATIBILITY ExactVersion
)
# Install generated *-config.cmake and *-version.cmake files
install(
	FILES
		${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config.cmake
		${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config-version.cmake
	DESTINATION
		${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)

# Install the actual target(s), i.e. the libraries and executables
install(
	TARGETS tsync
	EXPORT target-export-${PROJECT_NAME}
	ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
	PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ara/tsync
)

# Install generated *-targets.cmake and *-targets-<buildtype>.cmake files
install(
	EXPORT target-export-${PROJECT_NAME}
	DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
	NAMESPACE ara::
	FILE ara-tsync-targets.cmake
)
