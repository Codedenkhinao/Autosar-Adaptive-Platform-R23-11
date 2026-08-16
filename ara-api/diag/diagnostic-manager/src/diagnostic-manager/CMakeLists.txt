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

message(STATUS "---------------------------------------------------")
message(STATUS "./src/ - Importing dependencies -------------------")


message(STATUS "ARA_INCLUDE_DIRS = ${ARA_INCLUDE_DIRS}.")

message(STATUS "-->>${DM_PLUGIN_EXTRA_INCLUDEDIRS}")

# Application
include_directories(
  ${DMCOMMON_INCLUDE_DIRS}
  ${PROJECT_SOURCE_DIR}/src/plugins/
  ${PROJECT_SOURCE_DIR}/src/diagnostic-manager/
  ${PROJECT_BINARY_DIR}/gen/includes/
  ${PROJECT_BINARY_DIR}/gen/net-bindings/${SOMEIP_BINDING_NAME}/
  ${DM_PLUGIN_EXTRA_INCLUDEDIRS}
  ${ARA_INCLUDE_DIRS}
  )

add_definitions(-DUSE_ARA ${DM_PLUGIN_DEFINITIONS})

set(DiagnosticManager_src
    factories.cpp
    main.cpp
    runtime_dm.cpp
    ${SOMEIP_BINDING_NAME}_service_mapping_diagnostic_manager.cpp
    common/thread_pool.cpp
    common/runtime.cpp
    common/timer.cpp
    common/wrapped_diagnostic_manager_plugin_factory.cpp
    common/diagnostic_manager.cpp
)
# Append plugin sources
list(APPEND DiagnosticManager_src ${DM_PLUGIN_SOURCES})

add_executable(DiagnosticManager ${DiagnosticManager_src})

add_dependencies(DiagnosticManager diagbindings)

# Add dependencies of plugins to generated files.
if(DM_PLUGIN_DEPENDENCIES)
  add_dependencies(DiagnosticManager ${DM_PLUGIN_DEPENDENCIES})
endif()

if(DM_PLUGIN_GENERATED_SOURCES)
  set_source_files_properties(${DM_PLUGIN_GENERATED_SOURCES} PROPERTIES GENERATED TRUE)
endif()

target_link_libraries (DiagnosticManager ${DMCOMMON_LIBRARIES})
target_link_libraries (DiagnosticManager dcm)
target_link_libraries (DiagnosticManager dem)
target_link_libraries (DiagnosticManager diagbindings)
target_link_libraries (DiagnosticManager ${ARA_LIBRARIES})
target_link_libraries (DiagnosticManager ${CMAKE_DL_LIBS})
target_link_libraries (DiagnosticManager ara::exec_execution_client)
target_link_libraries (DiagnosticManager Threads::Threads)

if(DM_PLUGIN_ADDITIONAL_LIBS)
  target_link_libraries(DiagnosticManager ${DM_PLUGIN_ADDITIONAL_LIBS})
endif()

file(TOUCH ${CMAKE_CURRENT_BINARY_DIR}/kvsdatabase.json)

apd_install_app_executable(DiagnosticManager DiagnosticManager)
apd_install_app_execution_manifest(DiagnosticManager ${PROJECT_SOURCE_DIR}/files/etc/MANIFEST.json)
apd_install_app_file(DiagnosticManager etc ${PROJECT_SOURCE_DIR}/files/etc/dm_config.json)
apd_install_app_file(${PROJECT_NAME} var ${CMAKE_CURRENT_BINARY_DIR}/kvsdatabase.json)
