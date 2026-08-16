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

find_package(GTest REQUIRED)
find_library(GMOCK gmock)

set (TEST_TARGET target-test-execution-dependency)
set (APD_APP_INSTALL_PREFIX ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-dependency/opt)

# install config
install(
  DIRECTORY config/
  DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-dependency
  USE_SOURCE_PERMISSIONS
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-state-player>
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-dependency/opt/test-state-player/bin
    RENAME test-state-player
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-dependency/opt/test-process-a/bin
    RENAME test-process-a
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-dependency/opt/test-process-b/bin
    RENAME test-process-b
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-dependency/opt/test-process-c/bin
    RENAME test-process-c
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-dependency/opt/test-process-d/bin
    RENAME test-process-d
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-dependency/opt/test-process-e/bin
    RENAME test-process-e
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-dependency/opt/test-process-f/bin
    RENAME test-process-f
)

# test executable
add_executable(${TEST_TARGET}
    execution_dependency_test.cpp
    system_call_implementation.c
    system_call_mocking.h
    system_call_mocking.cpp
)

target_include_directories(${TEST_TARGET}
PRIVATE
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/src/execution-manager/include>
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/private>
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/protected>
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public>
    ${Boost_INCLUDE_DIRS}
)

target_link_libraries(${TEST_TARGET}
    apd::crc 
    apd::manifestreader
    ara::log
    cgroup
    GTest::GTest
    ${GMOCK}
    target-execution-manager-library
    target-objects-common
    target-execution-client
    target-findprocess-client
    target-objects-findprocess-common
    target-state-client
)

add_test(
    NAME test-execution-dependency
    COMMAND $<TARGET_FILE:target-execution-manager> ARA_ROOT=${CMAKE_CURRENT_BINARY_DIR}/config/
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/config/
)

set_target_properties(${TEST_TARGET} PROPERTIES
    OUTPUT_NAME test-execution-dependency
    C_STANDARD 11
)

install(
    TARGETS ${TEST_TARGET}
    RUNTIME DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec
) 

# install bash script
install(
    PROGRAMS execution-dependency-test.sh
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}
    RENAME apd-exec-testexecution-dependency
)
