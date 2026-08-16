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
message(STATUS " test/plugins/ - Importing Plugin Test Cases --------")

# Macro used in subdirectories to add plugins
MACRO(DEFINE_DM_PLUGIN_TEST)

get_filename_component(PLUGIN_NAME ${CMAKE_CURRENT_LIST_DIR} NAME)

cmake_dependent_option(PLUGIN_${PLUGIN_NAME}_ENABLE_TESTS
                       "Enable Tests for plugin: ${PLUGIN_NAME}"
                       ON
                       "PLUGIN_${PLUGIN_NAME}"
                       OFF)

message(STATUS "PLUGIN_${PLUGIN_NAME}_ENABLE_TESTS = ${PLUGIN_${PLUGIN_NAME}_ENABLE_TESTS}")

if (PLUGIN_${PLUGIN_NAME}_ENABLE_TESTS)
  # Collect the TEST_PRJ_SOURCES from the actual build directory
  list(APPEND PLUGIN_TEST_PRJ_SOURCES ${PLUGIN_${PLUGIN_NAME}_SRC})
  set(PLUGIN_TEST_PRJ_SOURCES ${PLUGIN_TEST_PRJ_SOURCES} PARENT_SCOPE)

  # Collect the TEST_SOURCES
  file(GLOB_RECURSE PLUGIN_${PLUGIN_NAME}_TEST_SOURCES *.cpp)
  list(APPEND PLUGIN_TEST_SOURCES ${PLUGIN_${PLUGIN_NAME}_TEST_SOURCES})
  set(PLUGIN_TEST_SOURCES ${PLUGIN_TEST_SOURCES} PARENT_SCOPE)
endif()

ENDMACRO(DEFINE_DM_PLUGIN_TEST)


# Add all subdirectories
FILE(GLOB children RELATIVE ${CMAKE_CURRENT_LIST_DIR} ${CMAKE_CURRENT_LIST_DIR}/*)
FOREACH(child ${children})
  IF(IS_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/${child}")
    add_subdirectory(${child})
  ENDIF()
ENDFOREACH()

# Export variables to parent directory
set(PLUGIN_TEST_PRJ_SOURCES "${PLUGIN_TEST_PRJ_SOURCES}" PARENT_SCOPE)
set(PLUGIN_TEST_SOURCES "${PLUGIN_TEST_SOURCES}" PARENT_SCOPE)
