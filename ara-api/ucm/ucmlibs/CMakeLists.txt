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

project(ara-ucm-libs LANGUAGES CXX VERSION 0.1.0)

include(AUTOSAR/apd)

# Import ARA
message(STATUS "Importing Dependencies")
include(GNUInstallDirs)
add_compile_options(-Werror)
# Threads using pthread
set(THREADS_PREFER_PTHREAD_FLAG ON)
set(THREADS_PTHREAD_ARG "2" CACHE STRING "Forcibly set to circumvent cross-compiler bug in cmake <=3.10" FORCE)
find_package(Threads)

find_package(Boost 1.60.0 REQUIRED COMPONENTS system filesystem thread)
find_package(Poco COMPONENTS Foundation Zip REQUIRED)
find_package(PkgConfig REQUIRED)

pkg_search_module(BOTAN REQUIRED botan-2)

find_package(ara-log REQUIRED)
find_package(ara-per REQUIRED)
find_package(ara-com REQUIRED)
find_package(ara-core-types REQUIRED)

if (ARA_ENABLE_TESTS)
    enable_testing()
    find_package(GTest REQUIRED)
    find_library(GMOCK gmock)
endif ()

add_subdirectory(src)

install(
    EXPORT ${PROJECT_NAME}-targets
    NAMESPACE ara::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
)

install(
    DIRECTORY include/transfer include/types include/test-helpers include/extraction include/crypto include/parsing
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    COMPONENT dev
)
