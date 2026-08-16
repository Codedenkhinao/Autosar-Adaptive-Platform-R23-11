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

add_library(target-execution-manager-library STATIC
    ./src/config/enter_exit_timeout.cpp
    ./src/config/execution_manifest.cpp
    ./src/config/machine_manifest.cpp
    ./src/config/state.cpp
    ./src/dependency_calculator.cpp
    ./src/exec_arguments.cpp
    ./src/executables_handler.cpp
    ./src/executables_parser.cpp
    ./src/execution_manager.cpp
    ./src/execution_ordering.cpp
    ./src/filesystem.cpp
    ./src/function_group_handler.cpp
    ./src/function_group.cpp
    ./src/filesys_init.cpp
    ./src/posix_interface.cpp
    ./src/redirect_process_output.cpp
    ./src/modelled_process.cpp
    ./src/process_communicator.cpp
    ./src/state_change_handler.cpp
    ./src/state_client_handler.cpp
    ./src/system_components.cpp
    ./src/trusted_platform.cpp
    ./src/findprocess/em_find_process_wrapper.cpp
)
set_property(TARGET target-execution-manager-library PROPERTY POSITION_INDEPENDENT_CODE ON)

target_include_directories(target-execution-manager-library
PRIVATE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/include>
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public>
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/protected>
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/private>
)

target_link_libraries(target-execution-manager-library
PUBLIC
    ara::log
    apd::manifestreader
    apd::crc
PRIVATE
    cgroup
    mount
    target-objects-common
    target-objects-findprocess-common
    target-execution-client
)

add_executable(target-execution-manager
    ./src/main.cpp
)

target_include_directories(target-execution-manager
PRIVATE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/include>
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public>
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/protected>
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/private>
)

target_link_libraries(target-execution-manager
PRIVATE
    target-execution-manager-library
    ara::log
)

set_target_properties(target-execution-manager PROPERTIES
    OUTPUT_NAME execution-manager
)

install(
    TARGETS target-execution-manager
    RUNTIME DESTINATION ${CMAKE_INSTALL_SBINDIR}
)

install(
    FILES ${PROJECT_SOURCE_DIR}/files/etc/fstab
    PERMISSIONS OWNER_READ GROUP_READ WORLD_READ
    DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}
    RENAME fstab_from_meta
)

install(
    FILES ${PROJECT_SOURCE_DIR}/files/scripts/network_up
    PERMISSIONS OWNER_EXECUTE GROUP_EXECUTE WORLD_EXECUTE
    DESTINATION ${CMAKE_INSTALL_SBINDIR}
)

if(ARA_ENABLE_TESTS)
    set(ARA_CURRENT_TARGET_DIR ${CMAKE_CURRENT_LIST_DIR})
    add_subdirectory(test)
endif()
