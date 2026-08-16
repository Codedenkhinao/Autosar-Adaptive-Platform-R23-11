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

cmake_minimum_required(VERSION 3.2)

# While WRSomeIP itself is C-only, our unit tests are using GTest,
# which requires C++.
project(apd-wrsomeip VERSION 1.0.0 LANGUAGES C CXX)

include(AUTOSAR/apd)
include(GNUInstallDirs)

# The jansson library does have CMake support, but meta-oe's recipe for it
# inherits 'autotools', so it installs no *-config.cmake file.
find_package(PkgConfig REQUIRED)
find_package(e2e REQUIRED)
find_package(ara-core-types REQUIRED)
pkg_search_module(JANSSON REQUIRED IMPORTED_TARGET jansson 2.11)
pkg_search_module(DLT REQUIRED IMPORTED_TARGET automotive-dlt 2.16)

# dlt.pc stupidly defines -I<dir>/dlt instead of -I<dir>, but the code is using <dlt/...h>, as it should.
# We thus correct the include directory property of the generated target.
get_target_property(_originalDltIncludePath PkgConfig::DLT INTERFACE_INCLUDE_DIRECTORIES)
get_filename_component(_properDltIncludePath ${_originalDltIncludePath} DIRECTORY)
set_target_properties(PkgConfig::DLT PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "${_properDltIncludePath}")
unset(_properDltIncludePath)
unset(_originalDltIncludePath)

# Build options

# Enable POSIX.1-2008 types such as 'struct timespec'
add_definitions(-D_XOPEN_SOURCE=700)


# Debug options

# enable debug mode
add_definitions(-DSOMEIP_DEBUG_MODE=TRUE)

# enable debug mode for service lists
# add_definitions(-DSOMEIP_SERV_LIST_DEBUG)

# enable debug mode for router manager
# add_definitions(-DSOMEIP_RM_DBG_ON)

# enable debug mode for daemon
# add_definitions(-DSOMEIP_DM_DBG_ON)

# enable debug mode for service application
# add_definitions(-DSOMEIP_SA_DBG_ON)

# Features options

# enable communication through Router Manager
#add_definitions(-DSOMEIP_COM_RM)

# enable local and remote service monitoring
#add_definitions(-DSOMEIP_REM_SVC_MON)
#add_definitions(-DSOMEIP_LOC_SVC_MON)

# performance settings
#add_definitions(-DSOMEIP_USE_LCL_SRV_EP_TO_RESP)

set(WRSOMEIP wrsomeip)

# Environment configuration
set(WRS_RUNTIME_ETC_DIR "${CMAKE_INSTALL_SYSCONFDIR}")
set(WRS_INSTALL_ETC_DIR "${CMAKE_INSTALL_SYSCONFDIR}")
set(WRS_INSTALL_INC_DIR "${CMAKE_INSTALL_INCLUDEDIR}")
set(WRS_INSTALL_LIB_DIR "${CMAKE_INSTALL_LIBDIR}")
set(WRS_INSTALL_BIN_DIR "${CMAKE_INSTALL_BINDIR}")

set(WRS_LIB_JSON PkgConfig::JANSSON)
set(WRS_LIB_NET "")
set(WRS_LIB_PTHREAD "pthread")
set(WRS_LIB_RT "rt")
set(WRS_LIB_DLT PkgConfig::DLT)
set(WRS_LIB_E2E "e2e")
set(WRS_LIB_SECOC "arasecoc")

add_definitions(-DSOMEIP_RUNTIME_CFG_PATH="${WRS_INSTALL_ETC_DIR}/${WRSOMEIP}/")

if(ARA_ENABLE_TESTS)
	enable_testing()
	find_package(GTest REQUIRED)
endif()

add_subdirectory(src)
