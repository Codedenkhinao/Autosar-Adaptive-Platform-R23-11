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
message(STATUS " plugins/ - Importing Application Bindings --------")


set(DM_PLUGINS_DIR ${CMAKE_CURRENT_LIST_DIR})

# Private Macro to set PLUGIN_ENABLED variable for a Plugin directory
MACRO(CHECK_PLUGIN_ENABLED PLUGIN_NAME)
set(PLUGIN_ENABLED NO)
if(NOT ((PLUGIN_${PLUGIN_NAME} STREQUAL "OFF") OR (PLUGIN_${PLUGIN_NAME} STREQUAL "ON") OR (PLUGIN_${PLUGIN_NAME} STREQUAL "SHARED")))
  message(FATAL_ERROR "Unrecognized value \"${PLUGIN_${PLUGIN_NAME}}\" for build option \"PLUGIN_${PLUGIN_NAME}\", should be one of OFF, ON, SHARED")
elseif(PLUGIN_${PLUGIN_NAME})
  set(PLUGIN_ENABLED YES)
endif()
ENDMACRO(CHECK_PLUGIN_ENABLED)

# Macro used in subdirectories to add plugins
# \param plugin_factory_filename header file declaring the plugin class
# This macro should be used if and only if the plugin complete sources are statically present under the plugin folder,
# in case the plugin needs to define dependencies, extra sources e.g. generated, extra include directories, or
# additional libraries to be linked use DEFINE_DM_MANUAL_PLUGIN instead
MACRO(DEFINE_DM_PLUGIN plugin_factory_filename)

get_filename_component(PLUGIN_NAME ${CMAKE_CURRENT_LIST_DIR} NAME)

CHECK_PLUGIN_ENABLED(${PLUGIN_NAME})

if(PLUGIN_ENABLED)
  # Get all source files for the plugins
  file(GLOB_RECURSE PLUGIN_SRC *.cpp)
  DEFINE_DM_MANUAL_PLUGIN(${plugin_factory_filename}
                          "${PLUGIN_SRC}"
                          "${CMAKE_CURRENT_LIST_DIR};${DMCOMMON_INCLUDE_DIRS}"
                          ""
                          ""
                          "${DMCOMMON_LIBRARIES}")
endif()

ENDMACRO(DEFINE_DM_PLUGIN)

# Use this macro to define a plugin that has additional sources outside of its directory, additional headers, additional
# dependencies, additional libraries to be linked, or a custom plugin class name
MACRO(DEFINE_DM_MANUAL_PLUGIN PLUGIN_HEADER
                              PLUGIN_SOURCES
                              PLUGIN_INCLUDES
                              PLUGIN_GENERATED_SOURCES
                              PLUGIN_CMAKE_TARGET_DEPENDENCIES
                              PLUGIN_ADDITIONAL_LIBS)
# \param PLUGIN_HEADER plugin main header file
# \param PLUGIN_SOURCES plugin source files
# \param PLUGIN_INCLUDES plugin include directories
# \param PLUGIN_GENERATED_SOURCES source files that CMake would ignore if not present
# \param PLUGIN_CMAKE_TARGET_DEPENDENCIES additional dependencies
# \param PLUGIN_ADDITIONAL_LIBS libraries added to either the executable or the plugin shared object, note that
#                               find_package and find_library commands should be called in the plugin's own CMakeLists.
# \param arg7 optional plugin class name, if not given ${PLUGIN_NAME}PluginFactory will be used by default.

get_filename_component(PLUGIN_NAME ${CMAKE_CURRENT_LIST_DIR} NAME)
set (EXTRA_ARGS ${ARGN})
list(LENGTH EXTRA_ARGS EXTRA_ARGS_N)
if(${EXTRA_ARGS_N} GREATER 0)
  list(GET EXTRA_ARGS 0 PLUGIN_FACTORY_NAME)
else()
  # Convert filename to type name, i.e. first letter and letters following undercores to uppercase skipping the
  # underscore itself: dm_pluging_dummy -> DmPluginDummy.
  execute_process(
      COMMAND echo -n "${PLUGIN_NAME}PluginFactory"
      COMMAND sed "s/^\\(.\\)\\|_\\(.\\)/\\u\\1\\2/g"
      OUTPUT_VARIABLE PLUGIN_FACTORY_NAME
  )
endif()
CHECK_PLUGIN_ENABLED(${PLUGIN_NAME})
if(PLUGIN_ENABLED)

  # workaround CMake macro madness
  set(PLUGIN_HEADER ${PLUGIN_HEADER})
  set(PLUGIN_SOURCES ${PLUGIN_SOURCES})
  set(PLUGIN_INCLUDES ${PLUGIN_INCLUDES})
  set(PLUGIN_GENERATED_SOURCES ${PLUGIN_GENERATED_SOURCES})
  set(PLUGIN_CMAKE_TARGET_DEPENDENCIES ${PLUGIN_CMAKE_TARGET_DEPENDENCIES})
  set(PLUGIN_ADDITIONAL_LIBS ${PLUGIN_ADDITIONAL_LIBS})

  foreach(f IN LISTS PLUGIN_GENERATED_SOURCES)
    if(f MATCHES ".*vsomeip_service_mapping-.*\\.cpp")
      # Intentionally empty to filter such files out
    elseif(f MATCHES ".*ara_com_main-.*\\.cpp")
      # Intentionally empty to filter such files out
    elseif(f MATCHES ".*wrsomeip_service_mapping-.*\\.cpp")
      # Intentionally empty to filter such files out
    else()
      list(APPEND PLUGIN_GENERATED_SOURCES_FILTERED ${f})
    endif()
  endforeach()

  set(PLUGIN_${PLUGIN_NAME}_DEFS "-DPLUGIN_${PLUGIN_NAME}_ENABLED" PARENT_SCOPE)

  if(PLUGIN_${PLUGIN_NAME}_DIRS_VERBOSE)
    message(STATUS "Plugin ${PLUGIN_NAME} Include Directories:")
    foreach(dir ${PLUGIN_INCLUDES})
      message(STATUS "  ${dir}")
    endforeach()
  endif()

  if(PLUGIN_${PLUGIN_NAME} STREQUAL "SHARED")
    add_definitions(-DPLUGIN_IS_SHARED)
    include_directories(${PLUGIN_INCLUDES})

    add_library(${PLUGIN_NAME} SHARED ${PLUGIN_SOURCES} ${PLUGIN_GENERATED_SOURCES_FILTERED})

    if(PLUGIN_ADDITIONAL_LIBS)
      target_link_libraries(${PLUGIN_NAME} ${PLUGIN_ADDITIONAL_LIBS})
    endif()

    # test executable statically loads the libraries, so we need to export them to parent
    list(APPEND DM_PLUGIN_LIBS ${PLUGIN_NAME})
    set(DM_PLUGIN_LIBS ${DM_PLUGIN_LIBS} PARENT_SCOPE)

    if(PLUGIN_CMAKE_TARGET_DEPENDENCIES)
      add_dependencies(${PLUGIN_NAME} ${PLUGIN_CMAKE_TARGET_DEPENDENCIES})
    endif()
    install(TARGETS ${PLUGIN_NAME} LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
  else()
    file(RELATIVE_PATH INCLUDE_PATH "${PROJECT_SOURCE_DIR}/src/plugins/" "${CMAKE_CURRENT_LIST_DIR}/${PLUGIN_HEADER}")
    list(APPEND DM_PLUGIN_FACTORY_FILENAME_LIST "${INCLUDE_PATH}")
    set(DM_PLUGIN_FACTORY_FILENAME_LIST "${DM_PLUGIN_FACTORY_FILENAME_LIST}" PARENT_SCOPE)

    set(PLUGIN_${PLUGIN_NAME}_SRC ${PLUGIN_SOURCES} ${PLUGIN_GENERATED_SOURCES_FILTERED} PARENT_SCOPE)
    set(DEPENDENCY_TARGET DiagnosticManager)

    set(PLUGIN_FACTORY_NAME "plugins::${PLUGIN_NAME}::${PLUGIN_FACTORY_NAME}")
    list(APPEND DM_PLUGIN_FACTORY_LIST "${PLUGIN_FACTORY_NAME}")
    set(DM_PLUGIN_FACTORY_LIST "${DM_PLUGIN_FACTORY_LIST}" PARENT_SCOPE)

    set(PLUGIN_${PLUGIN_NAME}_INC)
    foreach(inc ${PLUGIN_INCLUDES})
      get_filename_component(abs_inc ${inc} ABSOLUTE)
      list(APPEND PLUGIN_${PLUGIN_NAME}_INC ${abs_inc})
    endforeach()
    set(PLUGIN_${PLUGIN_NAME}_INC ${PLUGIN_${PLUGIN_NAME}_INC} PARENT_SCOPE)

    set(PLUGIN_${PLUGIN_NAME}_DEPS ${PLUGIN_CMAKE_TARGET_DEPENDENCIES} PARENT_SCOPE)

    set(PLUGIN_${PLUGIN_NAME}_GEN ${PLUGIN_GENERATED_SOURCES_FILTERED} PARENT_SCOPE)

    set(PLUGIN_${PLUGIN_NAME}_LIBS ${PLUGIN_ADDITIONAL_LIBS} PARENT_SCOPE)
  endif()
endif()
ENDMACRO(DEFINE_DM_MANUAL_PLUGIN)

# Add all subdirectories
SET(DM_PLUGIN_SOURCES "")
SET(DM_PLUGIN_DEPENDENCIES "")
FILE(GLOB children RELATIVE ${CMAKE_CURRENT_LIST_DIR} ${CMAKE_CURRENT_LIST_DIR}/*)
FOREACH(child ${children})
  IF(IS_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/${child}")
    set(PLUGIN_${child} "OFF" CACHE STRING "Build option for the ${child} Plugin, one of ON, OFF, SHARED")
    option(PLUGIN_${child}_DIRS_VERBOSE "Should include directories for ${child} be shown" OFF)
    message(STATUS "PLUGIN_${child} = ${PLUGIN_${child}}")
    CHECK_PLUGIN_ENABLED(${child})
    add_subdirectory(${child})
    LIST(APPEND DM_PLUGIN_SOURCES ${PLUGIN_${child}_SRC})
    LIST(APPEND DM_PLUGIN_DEPENDENCIES ${PLUGIN_${child}_DEPS})
    LIST(APPEND DM_PLUGIN_EXTRA_INCLUDEDIRS ${PLUGIN_${child}_INC})
    LIST(APPEND DM_PLUGIN_GENERATED_SOURCES ${PLUGIN_${child}_GEN})
    LIST(APPEND DM_PLUGIN_ADDITIONAL_LIBS ${PLUGIN_${child}_LIBS})
    LIST(APPEND DM_PLUGIN_DEFINITIONS ${PLUGIN_${child}_DEFS})
  ENDIF()
ENDFOREACH()

# Export variables to parent directory
set(DM_PLUGIN_FACTORY_LIST "${DM_PLUGIN_FACTORY_LIST}" PARENT_SCOPE)
set(DM_PLUGIN_FACTORY_FILENAME_LIST "${DM_PLUGIN_FACTORY_FILENAME_LIST}" PARENT_SCOPE)
set(DM_PLUGIN_SOURCES ${DM_PLUGIN_SOURCES} PARENT_SCOPE)
set(DM_PLUGIN_DEPENDENCIES ${DM_PLUGIN_DEPENDENCIES} PARENT_SCOPE)
if(DM_PLUGIN_EXTRA_INCLUDEDIRS)
  list(REMOVE_DUPLICATES DM_PLUGIN_EXTRA_INCLUDEDIRS)
endif()
set(DM_PLUGIN_EXTRA_INCLUDEDIRS ${DM_PLUGIN_EXTRA_INCLUDEDIRS} PARENT_SCOPE)
set(DM_PLUGIN_GENERATED_SOURCES ${DM_PLUGIN_GENERATED_SOURCES} PARENT_SCOPE)
set(DM_PLUGIN_ADDITIONAL_LIBS ${DM_PLUGIN_ADDITIONAL_LIBS} PARENT_SCOPE)
set(DM_PLUGIN_DEFINITIONS ${DM_PLUGIN_DEFINITIONS} PARENT_SCOPE)
set(DM_PLUGIN_LIBS "${DM_PLUGIN_LIBS}" PARENT_SCOPE)
