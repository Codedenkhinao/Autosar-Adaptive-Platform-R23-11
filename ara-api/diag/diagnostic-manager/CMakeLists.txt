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
project(DiagnosticManager VERSION 1.0.0 LANGUAGES CXX)

include(AUTOSAR/apd)

# dependencies
set(CMAKE_THREAD_PREFER_PTHREAD ON)
if("${CMAKE_VERSION}" VERSION_EQUAL "3.10.0" OR "${CMAKE_VERSION}" VERSION_GREATER "3.10.0")
	# This leads to build failure when cross-compiling in CMake below 3.10.0
	set(THREADS_PREFER_PTHREAD_FLAG ON)
endif()
find_package(Threads REQUIRED)
if("${CMAKE_VERSION}" VERSION_LESS "3.10.0" AND CMAKE_USE_PTHREADS_INIT)
	# Fallback to modifying CXX_FLAGS in older versions
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")
endif()

find_package(ara-arxmls REQUIRED)
find_package(ara-core-types REQUIRED)
find_package(ara-com REQUIRED)
find_package(ara-gen REQUIRED)
find_package(ara-log REQUIRED)
find_package(apd-rng REQUIRED)

find_package(ara-exec-execution-client REQUIRED)

find_package(Boost REQUIRED)

# Get rid of warning
# "The practice of declaring the Bind placeholders (_1, _2, ...) in the global namespace is deprecated"
add_compile_definitions(BOOST_BIND_GLOBAL_PLACEHOLDERS)

include(GNUInstallDirs)

if(HAS_VSOMEIP_BINDING AND HAS_WRSOMEIP_BINDING)
    message(FATAL_ERROR "Both VSOMEIP and WRSOMEIP Bindings are enabled")
endif()

# use vsomeip binding by default
if(NOT HAS_VSOMEIP_BINDING AND NOT HAS_WRSOMEIP_BINDING)
    set(HAS_VSOMEIP_BINDING ON CACHE BOOL "Use communication over some/ip via vsomeip" FORCE)
endif()

if(HAS_VSOMEIP_BINDING)
    set(COMMUNICATION_LIBRARY ara_vsomeipbinding)
    set(SOMEIP_BINDING_NAME vsomeip)
endif()

if(HAS_WRSOMEIP_BINDING)
    set(COMMUNICATION_LIBRARY ara_wrsomeipbinding)
    set(SOMEIP_BINDING_NAME wrsomeip)
endif()

set(ARA_LIBRARIES
    ara_com
    ${COMMUNICATION_LIBRARY}
    ara::log
    apd::rng
)

option(ARA_ENABLE_UBSAN "Use UndefinedBehaviorSanitizer?" OFF)

if(NOT DEFINED DIAGMANAGER_DIR)
    set(DIAGMANAGER_DIR ${CMAKE_INSTALL_PREFIX})
endif()
find_file(DIAG_ARXML name system_manifest.arxml
         PATHS "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_DATAROOTDIR}"
         PATH_SUFFIXES diag
         )
if("${DIAG_ARXML}" STREQUAL "DIAG_ARXML-NOTFOUND")
    message(FATAL_ERROR "Failed to find DIAG ARXML Files")
else()
    get_filename_component(ARA_MODEL_DIR "${DIAG_ARXML}" DIRECTORY CACHE)
endif()

if(ARA_ENABLE_UBSAN)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=undefined")
endif()

add_definitions(-DHAS_VSOMEIP_BINDING)

message(STATUS "Compiler options: ${CMAKE_CXX_FLAGS}")


# Offer the user the choice of overriding the installation directories
set(INSTALL_CMAKE_DIR "${CMAKE_INSTALL_FULL_LIBDIR}/cmake/DiagnosticManager" CACHE PATH "Installation directory for CMake files")

# Execution Manager expects some configs in the location which doesn't conform
# GNUInstallDirs special cases ((ara-api/exec/execution_manager/README.md).
# Workaround is to use EMCONFDIR instead of SYSCONFDIR in this case.
set(INSTALL_EMCONFDIR "${DIAGMANAGER_DIR}/etc" CACHE PATH "configuration files location for ExecutionManager")

option(
    ENABLE_GCOV
    "Use Gcov for meassuring test coverage?"
    OFF
)
message(STATUS "option ENABLE_GCOV=" ${ENABLE_GCOV})

option(
    ENABLE_DOXYGEN
    "Create and install the HTML based API documentation "
    OFF
)
message(STATUS "option ENABLE_DOXYGEN=" ${ENABLE_DOXYGEN})

# setting some variables for DMCommon to be used in this project
set(DMCOMMON_INCLUDE_DIRS "${PROJECT_SOURCE_DIR}/include/public;${PROJECT_SOURCE_DIR}/include/private")
set(DMCOMMON_LIBRARIES DMCommon)

# remove variable from cache explicitly
message(STATUS "option ARA_ENABLE_TESTS=" ${ARA_ENABLE_TESTS})


if (ARA_ENABLE_TESTS)
  enable_testing()
endif()

# Add actual DM core code
add_subdirectory(src)

install(EXPORT DMCommonTargets DESTINATION ${INSTALL_CMAKE_DIR}/lib_dm_common)

# Now create the configuration data that cmake wants to find when looking in this directory for "DCM"
file(RELATIVE_PATH REL_INCLUDE_DIR "${INSTALL_CMAKE_DIR}" "${CMAKE_INSTALL_FULL_INCLUDEDIR}")
