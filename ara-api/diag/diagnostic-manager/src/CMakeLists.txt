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

# Add Plugins

set(DM_PLUGIN_FACTORY_LIST)
set(DM_PLUGIN_LIBS)
set(DM_PLUGIN_FACTORY_FILENAME_LIST)
set(DM_PLUGIN_EXTRA_INCLUDEDIRS)
set(DM_PLUGIN_EXTRA_DEPENDENCIES)
set(DM_PLUGIN_GENERATED_SOURCES)
set(DM_PLUGIN_ADDITIONAL_LIBS)
set(DM_PLUGIN_DEFINITIONS)

add_subdirectory(plugins)

message(STATUS "DM_PLUGIN_FACTORY_LIST: ${DM_PLUGIN_FACTORY_LIST}")
# Uncomment the following line and rerun CMake to debug build problems for plugins
#message(STATUS "DM_PLUGIN_SOURCES: ${DM_PLUGIN_SOURCES}")
message(STATUS "DM_PLUGIN_FACTORY_FILENAME_LIST: ${DM_PLUGIN_FACTORY_FILENAME_LIST}")
message(STATUS "DM_PLUGIN_EXTRA_INCLUDEDIRS: ${DM_PLUGIN_EXTRA_INCLUDEDIRS}")
message(STATUS "DM_PLUGIN_ADDITIONAL_LIBS: ${DM_PLUGIN_ADDITIONAL_LIBS}")
message(STATUS "DM_PLUGIN_LIBS: ${DM_PLUGIN_LIBS}")
message(STATUS "DM_PLUGIN_DEFINITIONS: ${DM_PLUGIN_DEFINITIONS}")

# Build the plugin factory file
set(DM_FACTORY_LIST_STRING "")
foreach(ENTRY ${DM_PLUGIN_FACTORY_LIST})
  set(DM_FACTORY_LIST_STRING "${DM_FACTORY_LIST_STRING}\n  factories.push_back(\n      std::make_shared<${ENTRY}>());")
endforeach()
list(LENGTH DM_PLUGIN_FACTORY_LIST DM_FACTORY_LIST_LENGTH)

set(DM_FACTORY_INCLUDE_LIST_STRING "")
foreach(ENTRY ${DM_PLUGIN_FACTORY_FILENAME_LIST})
  set(DM_FACTORY_INCLUDE_LIST_STRING "${DM_FACTORY_INCLUDE_LIST_STRING}\n#include \"${ENTRY}\"")
endforeach()

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/../files/templates/factories.cpp.in "${PROJECT_BINARY_DIR}/src/diagnostic-manager/factories.cpp" @ONLY)

add_subdirectory(diagbindings)
add_subdirectory(common)
add_subdirectory(libdcm)
add_subdirectory(libdem)
add_subdirectory(diagnostic-manager)
if (ARA_ENABLE_TESTS)
  add_subdirectory(test)
endif()
