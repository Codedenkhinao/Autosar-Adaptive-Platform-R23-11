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

cmake_minimum_required(VERSION 3.15)

project(apd-ma1-artifacts VERSION 1.0.0 LANGUAGES NONE)

set(MACHINE_NAME "ma1")

include(AUTOSAR/apd)

# Do not edit any of the following lines!
# They are generic and do not depend on a specific machine when following the new structure.
# ------------------------------------------------------

set(MACHINE_ARTIFACTS_GEN_OUTPUT_DIR ${GEN_DEST}/artifacts)
set(APD_MACHINE_ARTIFACTS_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}/etc/machine_artifacts")

# Machine Manifest
set(MACHINE_MANIFEST_FILENAME ${MACHINE_ARTIFACTS_GEN_OUTPUT_DIR}/machines/${MACHINE_NAME}_machine_manifest.json)
install(FILES ${MACHINE_MANIFEST_FILENAME} PERMISSIONS OWNER_READ GROUP_READ WORLD_READ DESTINATION etc/system/ RENAME machine_manifest.json)

# Network Interfaces
set(MACHINE_INTERFACE_FILENAME ${MACHINE_ARTIFACTS_GEN_OUTPUT_DIR}/machines/${MACHINE_NAME}_etc_network_interfaces)
install(FILES ${MACHINE_INTERFACE_FILENAME} PERMISSIONS OWNER_READ GROUP_READ WORLD_READ DESTINATION etc/network/ RENAME interfaces)

# DLT
set(MACHINE_DLT_CONFIG_FILENAME ${MACHINE_ARTIFACTS_GEN_OUTPUT_DIR}/machines/${MACHINE_NAME}_dlt.conf)
install(FILES ${MACHINE_DLT_CONFIG_FILENAME} PERMISSIONS OWNER_READ GROUP_READ WORLD_READ DESTINATION etc/machine_artifacts/ RENAME dlt.conf)

# SOME/IP Config (might not be generated when no application makes use of SOME/IP)
set(MACHINE_SOMEIP_CONFIG_FILENAME ${MACHINE_ARTIFACTS_GEN_OUTPUT_DIR}/machines/vsomeip/${MACHINE_NAME}_vsomeip.json)
install(FILES ${MACHINE_SOMEIP_CONFIG_FILENAME} PERMISSIONS OWNER_READ GROUP_READ WORLD_READ DESTINATION etc/machine_artifacts/ RENAME vsomeip.json)

# PHM Config (might not be generated when no application makes use of PHM)
set(PHM_MANIFEST_FILENAME ${MACHINE_ARTIFACTS_GEN_OUTPUT_DIR}/machines/${MACHINE_NAME}_PHM_MANIFEST.json)

if(EXISTS "${PHM_MANIFEST_FILENAME}")
  apd_install_app_phm_manifest(${PHM_MANIFEST_FILENAME})
else()
  message(VERBOSE "PHM manifest not found. Installation skipped")
endif()

# TS Config (might not be generated when no application makes use of TS)
set(TS_MANIFEST_FILENAME ${MACHINE_ARTIFACTS_GEN_OUTPUT_DIR}/machines/${MACHINE_NAME}_TS_MANIFEST.json)

if(EXISTS "${TS_MANIFEST_FILENAME}")
  apd_install_app_ts_manifest(${TS_MANIFEST_FILENAME})
else()
  message(VERBOSE "TS manifest not found. Installation skipped")
endif()
