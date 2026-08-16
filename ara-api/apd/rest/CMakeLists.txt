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

cmake_minimum_required(VERSION 3.4)

project(apd-rest VERSION 1.0.0 LANGUAGES CXX)

include(AUTOSAR/apd)
# these were present in the original code, so we can as well keep them
add_compile_options(-Wconversion)
# this would currently cause compile errors
add_compile_options(-Wno-shadow)

include(GNUInstallDirs)

# Subdir for include files at install location.
# We'll need this for defining the *_INCLUDE_DIRS variable in our installed *-config.cmake file.
set(APD_REST_INCLUDE_DIR "include")

# Dependencies
find_package(ara-log REQUIRED)
find_package(Poco COMPONENTS Foundation Net REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_search_module(RapidJSON REQUIRED IMPORTED_TARGET RapidJSON)
# One class of the library uses GTest's FRIEND_TEST()
find_package(GTest REQUIRED)

# All targets built under this script (libraries, executables, tests) need to reference
# the files under include/public. This also avoids reaching up from sub-directories.
#
# Also, using include_directories ensures that paths from the build tree will not be
# accidentally exported.
include_directories(include/public)

add_subdirectory(src)

# -----------------------------

# Create *-config.cmake file
include(CMakePackageConfigHelpers)
configure_package_config_file(
	${PROJECT_SOURCE_DIR}/files/cmake/${PROJECT_NAME}-config.cmake.in
	${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config.cmake
	INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
	PATH_VARS APD_REST_INCLUDE_DIR
	NO_CHECK_REQUIRED_COMPONENTS_MACRO # apd::rest does not provide components
)
# Create *-config-version.cmake file
write_basic_package_version_file(
	${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config-version.cmake
	COMPATIBILITY ExactVersion
)
# Install *-config.cmake and *-version.cmake files
install(
	FILES
		${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config.cmake
		${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config-version.cmake
	DESTINATION
		${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)

# Install exported targets, i.e. *-targets.cmake
install(
	EXPORT ${PROJECT_NAME}-targets
	DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
	NAMESPACE apd::
)

# Install header files
install(
	DIRECTORY ${PROJECT_SOURCE_DIR}/include/public/
	DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
	COMPONENT dev
)
