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

include(CMakeParseArguments)
include(CMakeDependentOption)

find_library(GMOCK NAMES libgmock.a)

message(STATUS "---------------------------------------------------")
message(STATUS "./test/ - Importing dependencies ------------------")

find_package(GTest REQUIRED)

include_directories(
        ${CMAKE_CURRENT_LIST_DIR}
        ${DMCOMMON_INCLUDE_DIRS}
        ${PROJECT_SOURCE_DIR}/include/private/test/
        ${PROJECT_SOURCE_DIR}/src/diagnostic-manager/
        ${PROJECT_SOURCE_DIR}/src/libdcm/
        ${PROJECT_SOURCE_DIR}/src/libdem/
        ${PROJECT_SOURCE_DIR}/src/test/plugins/
        ${ARA_INCLUDE_DIRS}
)

# Collect test cases for active plugins
set(PLUGIN_TEST_SOURCES "")
set(PLUGIN_TEST_PRJ_SOURCES "")
add_subdirectory(plugins)
add_subdirectory(common/wrapped_diagnostic_manager_plugin_factory_test_dummy_plugin)

# Code Coverage
if (ENABLE_GCOV)
  message(STATUS "CodeCoverage is enabled")

  #Append test to cmake module search path to be able to find CodeCoverage.cmake
  set (CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${PROJECT_SOURCE_DIR}/test )

  if(CMAKE_COMPILER_IS_GNUCXX)
    INCLUDE(CodeCoverage)
    SETUP_TARGET_FOR_COVERAGE( CoverageTest gtest_diagnostic_manager_test coverage)
    SETUP_TARGET_FOR_COVERAGE( CoverageDiagnosticManager DiagnosticManager coverage)
  else()
    message(WARNING "Coverage is only supported by GCC")
  endif()
endif()

function(add_gtest name)
    cmake_parse_arguments(add_gtest "" "" "SOURCE;LIBS;DEP_TARGETS" ${ARGN})

#    foreach(sourcefile ${add_gtest_SOURCE})
#        list(APPEND sourcepath ${CMAKE_CURRENT_SOURCE_DIR}/${sourcefile})
#    endforeach(sourcefile)
    set(sourcepath ${add_gtest_SOURCE})

    add_executable(gtest_${name} ${sourcepath})
    target_include_directories(gtest_${name} PRIVATE ${PROJECT_BINARY_DIR}/gen/includes/)
  
    if(HAS_VSOMEIP_BINDING)
      target_include_directories(gtest_${name} PRIVATE ${PROJECT_BINARY_DIR}/gen/net-bindings/vsomeip/)
    endif()

    if(HAS_WRSOMEIP_BINDING)
      target_include_directories(gtest_${name} PRIVATE ${PROJECT_BINARY_DIR}/gen/net-bindings/wrsomeip/)
    endif()
    target_link_libraries(gtest_${name} GTest::Main ${add_gtest_LIBS} ${GMOCK} Threads::Threads)
    # Add the dependency for gtest/gmock
    add_test(NAME ${name} COMMAND gtest_${name} "--gtest_break_on_failure")
    # Add further target dependencies if any
    if(add_gtest_DEP_TARGETS)
      add_dependencies(gtest_${name} ${add_gtest_DEP_TARGETS})
    endif()
endfunction()

function(add_gcov name)
    # include coverage script and set target
    if(CMAKE_COMPILER_IS_GNUCXX)
        include("CodeCoverage.cmake")
        setup_target_for_coverage(gcov_${name} gtest_${name} test/coverage)
        setup_target_for_coverage_cobertura(gcovr_${name} gtest_${name} test/coverage)
        target_link_libraries(gtest_${name} gcov)
    endif()
endfunction()

file(GLOB_RECURSE TEST_PRJ_SOURCES ${PROJECT_SOURCE_DIR}/src/diagnostic-manager/*)
list(REMOVE_ITEM TEST_PRJ_SOURCES ${PROJECT_SOURCE_DIR}/src/diagnostic-manager/main.cpp)
list(REMOVE_ITEM TEST_PRJ_SOURCES ${PROJECT_SOURCE_DIR}/src/diagnostic-manager/vsomeip_service_mapping_diagnostic_manager.cpp)
list(REMOVE_ITEM TEST_PRJ_SOURCES ${PROJECT_SOURCE_DIR}/src/diagnostic-manager/wrsomeip_service_mapping_diagnostic_manager.cpp)
list(APPEND TEST_PRJ_SOURCES ${PROJECT_SOURCE_DIR}/src/test/common/dummy_factories.cpp)
list(APPEND TEST_PRJ_SOURCES ${PLUGIN_TEST_PRJ_SOURCES})

file(GLOB TEST_SOURCES common/*.cpp dcm/*.cpp dem/*.cpp)
list(APPEND TEST_SOURCES ${PLUGIN_TEST_SOURCES})
list(APPEND TEST_SOURCES ${TEST_PRJ_SOURCES})

if(HAS_VSOMEIP_BINDING)
    list(REMOVE_ITEM TEST_SOURCES ${PROJECT_SOURCE_DIR}/src/test/common/wrsomeip_service_mapping_test.cpp)
endif()

if(HAS_WRSOMEIP_BINDING)
    list(REMOVE_ITEM TEST_SOURCES ${PROJECT_SOURCE_DIR}/src/test/common/vsomeip_service_mapping_test.cpp)
endif()

# add test targets here
if(DUMMY_PLUGIN_INSTALL_DIR)
  file(TO_CMAKE_PATH ${DUMMY_PLUGIN_INSTALL_DIR}/libdummydynlplugin.so DUMMY_PLUGIN_LOCATION)
  add_definitions(-DDMTEST_DUMMY_PLUGIN_LOCATION="${DUMMY_PLUGIN_LOCATION}")
else()
  add_definitions(-DDMTEST_DUMMY_PLUGIN_LOCATION="$<TARGET_FILE:dummydynlplugin>")
endif()

add_gtest(diagnostic_manager_test
 SOURCE
 ${TEST_SOURCES}
 LIBS
  diagbindings
  ${DMCOMMON_LIBRARIES}
  ${CMAKE_DL_LIBS}
  ${ARA_LIBRARIES}
 DEP_TARGETS
  dummydynlplugin
)

if(ENABLE_GCOV)
  add_gcov(diagnostic_manager_test)
endif()

add_dependencies(gtest_diagnostic_manager_test diagbindings)

target_link_libraries(gtest_diagnostic_manager_test dcm dem)

# for code coverage, set compiler options
if(ENABLE_GCOV)
  if(CMAKE_COMPILER_IS_GNUCXX)
    SET(CMAKE_CXX_FLAGS "-g -O0 -fprofile-arcs -ftest-coverage")
    SET(CMAKE_C_FLAGS "-g -O0 -fprofile-arcs -ftest-coverage")
  endif()
endif()

install(TARGETS gtest_diagnostic_manager_test DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR})
