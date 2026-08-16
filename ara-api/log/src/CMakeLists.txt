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

set(LOG_SRCS
	logger.cpp
	logging.cpp
	logmanager.cpp
	log_stream.cpp
)
set(ara_log_library_name ara_${PROJECT_NAME})

add_library(${PROJECT_NAME} ${LOG_SRCS})

target_include_directories(${PROJECT_NAME}
	PUBLIC
		$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public>
		$<INSTALL_INTERFACE:include>
	PRIVATE
		$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/private>
)

target_link_libraries(${PROJECT_NAME}
	PUBLIC
		PkgConfig::DLT
		ara::core-types
		Threads::Threads
)
set_target_properties(${PROJECT_NAME} PROPERTIES
	OUTPUT_NAME ${ara_log_library_name}
	POSITION_INDEPENDENT_CODE ON
)

add_library(ara::log ALIAS ${PROJECT_NAME})

# -----------------------------

set(ara_log_export_name "ara-${PROJECT_NAME}")

include(FindPkgConfig)
if(PKG_CONFIG_FOUND)
	configure_file(${PROJECT_SOURCE_DIR}/files/pkgconfig/${ara_log_export_name}.pc.in ${ara_log_export_name}.pc @ONLY)
	install(
		FILES ${CMAKE_CURRENT_BINARY_DIR}/${ara_log_export_name}.pc
		DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
	)
endif()

# Generate *-config.cmake file
include(CMakePackageConfigHelpers)

configure_package_config_file(
	${PROJECT_SOURCE_DIR}/files/cmake/${ara_log_export_name}-config.cmake.in
	${CMAKE_CURRENT_BINARY_DIR}/${ara_log_export_name}-config.cmake
	INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${ara_log_export_name}
	NO_SET_AND_CHECK_MACRO # ara::log does not set any path variables
)
# Generate *-config-version.cmake file
write_basic_package_version_file(
	${CMAKE_CURRENT_BINARY_DIR}/${ara_log_export_name}-config-version.cmake
	COMPATIBILITY ExactVersion
)
# Install generated *-config.cmake and *-version.cmake files
install(
	FILES
		${CMAKE_CURRENT_BINARY_DIR}/${ara_log_export_name}-config.cmake
		${CMAKE_CURRENT_BINARY_DIR}/${ara_log_export_name}-config-version.cmake
	DESTINATION
		${CMAKE_INSTALL_LIBDIR}/cmake/${ara_log_export_name}
)

# Install the actual target(s), i.e. the libraries and executables
install(
	TARGETS ${PROJECT_NAME}
	EXPORT ${ara_log_export_name}-targets
	ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
	LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
	RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
# Install exported targets, i.e. *-targets.cmake
install(
	EXPORT ${ara_log_export_name}-targets
	DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${ara_log_export_name}
	NAMESPACE ara::
)
