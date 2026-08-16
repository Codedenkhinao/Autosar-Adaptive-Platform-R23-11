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

set(APD_CMAKE_INSTALL_BINTESTDIR ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-manager)

install(DIRECTORY DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR}
  DIRECTORY_PERMISSIONS
    OWNER_READ OWNER_WRITE OWNER_EXECUTE
    GROUP_READ GROUP_WRITE GROUP_EXECUTE
    WORLD_READ WORLD_WRITE WORLD_EXECUTE
)

add_subdirectory(dependency-calculator)
add_subdirectory(executables-handler)
add_subdirectory(executables-parser)
add_subdirectory(function-group)
add_subdirectory(manifest)
add_subdirectory(modelled-process)

apd_add_test(apd-exec-testexecution-manager
    SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/dependency-calculator/dependency_calculator_test.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/exec-manifest-parsing-error-domain/exec-manifest-parsing-error-domain-test.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/executables-handler/executables_handler_test.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/executables-parser/executables_parser_test.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/filesystem/filesystem_test.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/function-group/function-group-test.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/manifest/execution_manifest_test.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/manifest/machine_manifest_test.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/modelled-process/modelled_process_test.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/state-change-handler/state-change-handler-test.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/trusted-platform/trusted_platform_test.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/modelled-process/stub_pipe_read_end.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/modelled-process/stub_pipe_write_end.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/process-communicator/process_communicator_test.cpp
    INCLUDES ${PROJECT_SOURCE_DIR}/include/private
             ${PROJECT_SOURCE_DIR}/include/protected
             ${PROJECT_SOURCE_DIR}/include/public
             ${ARA_CURRENT_TARGET_DIR}/include
             ${CMAKE_CURRENT_SOURCE_DIR}/test_utils
    LIBS ara::log
         apd::crc
         apd::manifestreader
         cgroup
         target-execution-manager-library
         target-objects-findprocess-common
         target-state-client
         target-execution-client
)

install(
    PROGRAMS test-execution-manager.sh
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}
    RENAME apd-exec-testexecution-manager
)
