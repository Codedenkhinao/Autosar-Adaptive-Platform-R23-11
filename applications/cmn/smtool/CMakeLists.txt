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

cmake_minimum_required(VERSION 3.15 FATAL_ERROR)
get_filename_component(PROJECTNAME ${CMAKE_CURRENT_SOURCE_DIR} NAME)
project(${PROJECTNAME} VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(AUTOSAR/apd)
add_definitions(-DHAS_VSOMEIP_BINDING)

find_package(ara-core-types REQUIRED)
find_package(ara-com REQUIRED)
find_package(ara-core REQUIRED)

set(PROC_NAME smtool)
set(GEN_DEST ${GEN_DEST}/${PROC_NAME})

file(GLOB_RECURSE NET_BINDING_SRC_FILES "${GEN_DEST}/net-bindings/*.cpp")

set(SMTOOL_SOURCES
  ${CMAKE_CURRENT_SOURCE_DIR}/src/arg_parser.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/cmd_handler.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/command.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/helper.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/logger.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/smtool_client.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/trigger_in.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/trigger_out.cpp
  ${NET_BINDING_SRC_FILES}
)

include_directories(
  ${GEN_DEST}/includes
  ${ARA_INCLUDE_DIRS}
  include
)

add_executable(${PROJECTNAME}
  ${SMTOOL_SOURCES}
)

target_link_libraries(${PROJECTNAME}
  ${ARA_LIBRARIES}
  ${COMMUNICATION_LIBRARY} 
  ara_com
  ara_vsomeipbinding
  ara::core
)

install(
  PROGRAMS smtool.sh
  DESTINATION ${CMAKE_INSTALL_SBINDIR}
  RENAME smtool
)

apd_install_app_executable(${PROJECTNAME} ${PROJECTNAME})

set(CM_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_CM_MANIFEST.json)
apd_install_app_com_manifest(${CMAKE_PROJECT_NAME} ${CM_MANIFEST_FILENAME})

set(EM_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_EM_MANIFEST.json)
apd_install_app_execution_manifest(${CMAKE_PROJECT_NAME} ${EM_MANIFEST_FILENAME})

set(SI_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_SI_MANIFEST.json)
apd_install_app_service_instance_manifest(${CMAKE_PROJECT_NAME} ${SI_MANIFEST_FILENAME})

set(LT_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_LT_MANIFEST.json)
apd_install_app_log_trace_manifest(${CMAKE_PROJECT_NAME} ${LT_MANIFEST_FILENAME})