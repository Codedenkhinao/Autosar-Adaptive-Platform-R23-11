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

cmake_minimum_required(VERSION 3.12 FATAL_ERROR)
project(ara-iam VERSION 1.0.0 LANGUAGES CXX)

# Threads using pthread
set(THREADS_PREFER_PTHREAD_FLAG ON)

# Load and run CMake code from a file or module
include(FindPkgConfig)
include(CMakePackageConfigHelpers)
include(GNUInstallDirs)
include(AUTOSAR/apd)

# Threading required
find_package(Threads REQUIRED)

# Dependencies to other ara parts
find_package(ara-log REQUIRED)
find_package(ara-exec-execution-client REQUIRED)
find_package(ara-core-types REQUIRED)
find_package(apd-manifestreader REQUIRED)

# Dependencies to other libs
find_package(Poco REQUIRED Foundation)
find_package(Boost COMPONENTS system filesystem REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_search_module(RapidJSON REQUIRED IMPORTED_TARGET RapidJSON)

# Enable tests
if(ARA_ENABLE_TESTS)
    find_package(GTest REQUIRED)
    find_library(GMOCK gmock)
    enable_testing()
endif()

add_subdirectory(doc)
add_subdirectory(src)

## Create *.pc file
if(PKG_CONFIG_FOUND)
    set(LIBRARIES "-lara_iam_grant -lara_iam_ipc -lara_iam ${CMAKE_THREAD_LIBS_INIT}")
    configure_file("${PROJECT_SOURCE_DIR}/files/pkgconfig/${PROJECT_NAME}.pc.in" "${PROJECT_NAME}.pc" @ONLY)
    install(
        FILES ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.pc
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
    )
endif()

# Create *-config.cmake file
configure_package_config_file(
    ${PROJECT_SOURCE_DIR}/files/cmake/${PROJECT_NAME}-config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}#
    NO_CHECK_REQUIRED_COMPONENTS_MACRO # does not provide components
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config-version.cmake
    COMPATIBILITY ExactVersion
)

install(EXPORT ${PROJECT_NAME}-targets
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
    NAMESPACE ara::
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config-version.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)
