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

set(TARGET_LIBRARY target-ara-phm-lib)
set(TARGET_EXECUTABLE target-phm-daemon)
set(OUTPUT_EXECUTABLE_NAME ara_phm_daemon)
add_library(${TARGET_LIBRARY} STATIC
    alive_supervision.cpp
    async_handler_service.cpp
    deadline_supervision.cpp
    global_supervision_status_state_machine.cpp
    handler.cpp
    local_supervision_status_state_machine.cpp
    local_supervision.cpp
    logical_supervision.cpp
    manifest_parser.cpp
    phm_life_cycle.cpp
    phm.cpp
    temporal_supervision.cpp
)

set_property(TARGET ${TARGET_LIBRARY} PROPERTY POSITION_INDEPENDENT_CODE ON)

find_package(apd-manifestreader REQUIRED)

target_include_directories(${TARGET_LIBRARY}
PRIVATE
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public/>
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/private/>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(${TARGET_LIBRARY}
PRIVATE
    Boost::system
    Threads::Threads
    $<BUILD_INTERFACE:phm-objects-common>
PUBLIC
    ara::log
    ara::core-types
    apd::manifestreader
)

add_executable(${TARGET_EXECUTABLE} main.cpp)

target_include_directories(${TARGET_EXECUTABLE}
PRIVATE
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public>
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/private>
)

target_link_libraries(${TARGET_EXECUTABLE}
PRIVATE
    ${TARGET_LIBRARY}
    ara::exec_execution_client
    ara::core
    ara::log
)

set_target_properties(${TARGET_EXECUTABLE} PROPERTIES
    OUTPUT_NAME ${OUTPUT_EXECUTABLE_NAME}
)

apd_install_app_executable(${OUTPUT_EXECUTABLE_NAME} ${TARGET_EXECUTABLE})

set(EM_CONFIG_FILENAME ${GEN_DEST}/${OUTPUT_EXECUTABLE_NAME}/processes/${OUTPUT_EXECUTABLE_NAME}_EM_MANIFEST.json)
apd_install_app_execution_manifest(${CMAKE_PROJECT_NAME} ${EM_CONFIG_FILENAME})

set(LT_MANIFEST_FILENAME ${GEN_DEST}/${OUTPUT_EXECUTABLE_NAME}/processes/${OUTPUT_EXECUTABLE_NAME}_LT_MANIFEST.json)
apd_install_app_log_trace_manifest(${CMAKE_PROJECT_NAME} ${LT_MANIFEST_FILENAME})