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

# Invoke ara::gen to provide the list of files (configuration time) and actually
# generate the files (at built time).

set(PROCESS_NAME DiagnosticManager_instance)
set(PROCESS_FQN /ara/diag/DiagnosticManager/${PROCESS_NAME})

add_aragen(
  DESTINATION ${PROJECT_BINARY_DIR}/gen
  TARGET dmMiddlewareInterfaces
  PROCESS_FQN ${PROCESS_FQN}
  ARXMLS
      ${ARA_ARXMLS_DIR}/AUTOSAR_MOD_StandardTypes.arxml
      ${ARA_ARXMLS_DIR}/shared_types.arxml
      ${ARA_MODEL_DIR}/calculator.arxml
      ${ARA_MODEL_DIR}/dcm_calculator_plugin_typed.arxml
      ${ARA_MODEL_DIR}/dcm_plugin_raw_diagnostics.arxml
      ${ARA_MODEL_DIR}/diagnostic_errors.arxml
      ${ARA_MODEL_DIR}/diagnostics.arxml
      ${ARA_MODEL_DIR}/metainfo.arxml
      ${ARA_MODEL_DIR}/security_access.arxml
      ${ARA_MODEL_DIR}/service_ClearDTC.arxml
      ${ARA_MODEL_DIR}/service_DataIdentifier.arxml
      ${ARA_MODEL_DIR}/service_DiagnosticCondition.arxml
      ${ARA_MODEL_DIR}/service_DiagnosticEvent.arxml
      ${ARA_MODEL_DIR}/service_DiagnosticMonitor.arxml
      ${ARA_MODEL_DIR}/service_DiagnosticStatus.arxml
      ${ARA_MODEL_DIR}/service_DoIPGroupIdentification.arxml
      ${ARA_MODEL_DIR}/service_DTCInformation.arxml
      ${ARA_MODEL_DIR}/service_IndicatorStatus.arxml
      ${ARA_MODEL_DIR}/service_OperationCycle.arxml
      ${ARA_MODEL_DIR}/service_RoutineService.arxml
      ${ARA_MODEL_DIR}/system_manifest.arxml
      ${ARA_MODEL_DIR}/system_manifest_eth.arxml
      ${ARA_MODEL_DIR}/system_manifest_security_access.arxml
)

if(HAS_VSOMEIP_BINDING)
    set(MIDDLEWARE_EXCLUDE_REGEX ".*vsomeip_service_mapping-.*\\.cpp")
endif()

if(HAS_WRSOMEIP_BINDING)
    set(MIDDLEWARE_EXCLUDE_REGEX ".*wrsomeip_service_mapping-.*\\.cpp")
endif()

# DM has a custom service_mapping file, which solves the issue
# of having several auto-generated mappings. So auto-generated
# ones should be excluded here.
list(FILTER dmMiddlewareInterfaces_SOURCES EXCLUDE REGEX ${MIDDLEWARE_EXCLUDE_REGEX})

# Generated sources/bindings go into separate target (object library)
add_library(diagbindingsobj OBJECT ${dmMiddlewareInterfaces_SOURCES})
set_property(TARGET diagbindingsobj PROPERTY POSITION_INDEPENDENT_CODE ON)
target_link_libraries(diagbindingsobj
    PRIVATE
        ara::core-types
        ${COMMUNICATION_LIBRARY}
)
target_include_directories(diagbindingsobj PRIVATE ${PROJECT_BINARY_DIR}/gen/includes/)
target_include_directories(diagbindingsobj PRIVATE ${PROJECT_BINARY_DIR}/gen/net-bindings/${SOMEIP_BINDING_NAME}/)
add_dependencies(diagbindingsobj dmMiddlewareInterfaces)

# cmake before 3.12.x doesn't support linking with object libraries, so
# create an interface library for the purpose of "linking"
add_library(diagbindings INTERFACE)
target_sources(diagbindings INTERFACE $<TARGET_OBJECTS:diagbindingsobj>)
add_dependencies(diagbindings diagbindingsobj)
