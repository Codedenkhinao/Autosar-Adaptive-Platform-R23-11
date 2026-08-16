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

set(LIBRARY_NAME ara_ddsidlbinding)

include(AUTOSAR/apd)
include(GNUInstallDirs)

find_package(OpenDDS REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_search_module(RapidJSON REQUIRED IMPORTED_TARGET RapidJSON)

message(STATUS "DDS_ROOT = ${DDS_ROOT}")
message(STATUS "ACE_ROOT = ${ACE_ROOT}")
message(STATUS "TAO_ROOT = ${TAO_ROOT}")
message(STATUS "OPENDDS_ACE = ${OPENDDS_ACE}")
message(STATUS "OPENDDS_BIN_DIR = ${OPENDDS_BIN_DIR}")
message(STATUS "OPENDDS_LIB_DIR = ${OPENDDS_LIB_DIR}")
message(STATUS "OPENDDS_INCLUDE_DIR = ${OPENDDS_INCLUDE_DIR}")
message(STATUS "ACE_BIN_DIR = ${ACE_BIN_DIR}")
message(STATUS "TAO_BIN_DIR = ${TAO_BIN_DIR}")
message(STATUS "_OPENDDS_RELATIVE_PREFIX_ROOT = ${_OPENDDS_RELATIVE_PREFIX_ROOT}")

add_library(${LIBRARY_NAME}
    binding.cpp
    common.cpp
    domain_participant.cpp
    participant_factory.cpp
    proxy_factory.cpp
    service_registry.cpp
    skeleton/service_impl.cpp
    user_data_observer.cpp
    publisher.cpp
    subscriber.cpp
    service_instance_manifest.cpp
    error_domains.cpp
)
set_property(TARGET ${LIBRARY_NAME} PROPERTY POSITION_INDEPENDENT_CODE ON)

target_include_directories(${LIBRARY_NAME}
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
)

target_link_libraries(${LIBRARY_NAME}
	OpenDDS::OpenDDS
	ara::core-types
)
# Due to CMake issue #19387, no target is created by the PkgConfig module for header-only libraries such as RapidJSON
# when installing into the default system paths, as is done in typical Yocto builds.
# As a workaround, omit "linking" in that case (which still works, because the headers are then found anyway).
if(TARGET PkgConfig::RapidJSON)
    target_link_libraries(${LIBRARY_NAME} PkgConfig::RapidJSON)
endif()

install(TARGETS ${LIBRARY_NAME} EXPORT ${PROJECT_NAME}-targets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/files/dds_idl/dds_base_types.idl"
    "${CMAKE_CURRENT_SOURCE_DIR}/files/dds_idl/dds_rpc.idl"
    "${CMAKE_CURRENT_SOURCE_DIR}/files/dds_idl/ara_core.idl"
    "${CMAKE_CURRENT_SOURCE_DIR}/files/dds_idl/type_converter_ara_core.h"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/dds_idl
)
