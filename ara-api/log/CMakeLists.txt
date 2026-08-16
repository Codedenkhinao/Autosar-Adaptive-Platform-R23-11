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

project(log VERSION 1.0.0 LANGUAGES CXX)

option(ARA_ENABLE_DOXYGEN "Enables the documentation target" OFF)


include(GNUInstallDirs)
include(AUTOSAR/apd)

find_package(ara-core-types REQUIRED)

find_package(PkgConfig REQUIRED)
pkg_search_module(DLT REQUIRED IMPORTED_TARGET automotive-dlt 2.16)

# dlt.pc stupidly defines -I<dir>/dlt instead of -I<dir>, but the code is using <dlt/...h>, as it should.
# We thus correct the include directory property of the generated target.
get_target_property(_originalDltIncludePath PkgConfig::DLT INTERFACE_INCLUDE_DIRECTORIES)
get_filename_component(_properDltIncludePath ${_originalDltIncludePath} DIRECTORY)
set_target_properties(PkgConfig::DLT PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "${_properDltIncludePath}")
unset(_properDltIncludePath)
unset(_originalDltIncludePath)

if(ARA_ENABLE_TESTS)
    find_package(GTest REQUIRED)
    find_library(GMOCK gmock)
    enable_testing()
endif()

add_subdirectory(doc)

add_subdirectory(include/public)
add_subdirectory(src)
#add_subdirectory(mocklib)

if(ARA_ENABLE_TESTS)
    add_subdirectory(src/test)
endif()

