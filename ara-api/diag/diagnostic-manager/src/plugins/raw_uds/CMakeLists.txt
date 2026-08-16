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

# Call DEFINE_CM_PLUGIN to register this plugin
# The parameter is the name of the header file containing the PluginFactory for this plugin.

# Perform additional actions
if(PLUGIN_ENABLED)
  set(PLUGIN_SOURCES
      ${CMAKE_CURRENT_LIST_DIR}/raw_uds_plugin_factory.cpp
      ${CMAKE_CURRENT_LIST_DIR}/handler/raw_routine_handler.cpp
      ${CMAKE_CURRENT_LIST_DIR}/handler/raw_rw_did_handler.cpp
      ${CMAKE_CURRENT_LIST_DIR}/handler/raw_service_validation.cpp
      ${CMAKE_CURRENT_LIST_DIR}/handler/raw_uds_handler.cpp
  )

  # set default include dirs
  set(PLUGIN_INCLUDE_DIRS
      "${CMAKE_CURRENT_LIST_DIR};${DMCOMMON_INCLUDE_DIRS}"
     )

  # Generate middleware interfaces
  set(PROCESS_NAME dcmPluginRawUDS_instance1)
  set(PROCESS_FQN /ara/diag/dcmPluginRawUDS/${PROCESS_NAME})

  add_aragen(
    DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/gen
    TARGET dcmPluginRawUDS
    PROCESS_FQN ${PROCESS_FQN}
    ARXMLS
        ${ARA_ARXMLS_DIR}/AUTOSAR_MOD_StandardTypes.arxml
        ${ARA_ARXMLS_DIR}/shared_types.arxml
        ${ARA_MODEL_DIR}/calculator.arxml
        ${ARA_MODEL_DIR}/dcm_calculator_plugin_typed.arxml
        ${ARA_MODEL_DIR}/dcm_plugin_raw_diagnostics.arxml
        ${ARA_MODEL_DIR}/diagnostic_errors.arxml
        ${ARA_MODEL_DIR}/diagnostics.arxml
        ${ARA_MODEL_DIR}/security_access.arxml
        ${ARA_MODEL_DIR}/service_ClearDTC.arxml
        ${ARA_MODEL_DIR}/service_DTCInformation.arxml
        ${ARA_MODEL_DIR}/service_DataIdentifier.arxml
        ${ARA_MODEL_DIR}/service_DiagnosticCondition.arxml
        ${ARA_MODEL_DIR}/service_DiagnosticEvent.arxml
        ${ARA_MODEL_DIR}/service_DiagnosticMonitor.arxml
        ${ARA_MODEL_DIR}/service_DiagnosticStatus.arxml
        ${ARA_MODEL_DIR}/service_DoIPGroupIdentification.arxml
        ${ARA_MODEL_DIR}/service_IndicatorStatus.arxml
        ${ARA_MODEL_DIR}/service_OperationCycle.arxml
        ${ARA_MODEL_DIR}/service_RoutineService.arxml
        ${ARA_MODEL_DIR}/system_manifest.arxml
        ${ARA_MODEL_DIR}/system_manifest_eth.arxml
        ${ARA_MODEL_DIR}/system_manifest_security_access.arxml
  )

  # export additional include directories for the plugin
  if(HAS_VSOMEIP_BINDING)
    list(APPEND PLUGIN_INCLUDE_DIRS
      "${CMAKE_CURRENT_BINARY_DIR}/gen/includes/"
      "${CMAKE_CURRENT_BINARY_DIR}/gen/net-bindings/vsomeip/"
      ${ARA_INCLUDE_DIRS}
      )
  endif()

  if(HAS_WRSOMEIP_BINDING)
    list(APPEND PLUGIN_INCLUDE_DIRS
      "${CMAKE_CURRENT_BINARY_DIR}/gen/includes/"
      "${CMAKE_CURRENT_BINARY_DIR}/gen/net-bindings/wrsomeip/"
      ${ARA_INCLUDE_DIRS}
      )
  endif()

  # export generator make target as depency
  list(APPEND PLUGIN_DEPENDENCIES
    dcmPluginRawUDS
    )
  DEFINE_DM_MANUAL_PLUGIN("raw_uds_plugin_factory.h" "${PLUGIN_SOURCES}" "${PLUGIN_INCLUDE_DIRS}" "${dcmPluginRawUDS_SOURCES}" "${PLUGIN_DEPENDENCIES}" "")
endif()
