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

#  --------------------------------------------------------------------------
#  Sources outside the main.cpp are placed in a separate lib to facilitate
#  unit testing of the source files
#  --------------------------------------------------------------------------

set(LIBRARY_NAME "ara_iam_access_manager")

add_library(${LIBRARY_NAME} STATIC
    ${CMAKE_CURRENT_LIST_DIR}/access_manager.cpp
    ${CMAKE_CURRENT_LIST_DIR}/grant_check_helper.cpp
    ${CMAKE_CURRENT_LIST_DIR}/grant_storage.cpp
    ${CMAKE_CURRENT_LIST_DIR}/json_parser.cpp
)
set_property(TARGET ${LIBRARY_NAME} PROPERTY POSITION_INDEPENDENT_CODE ON)

target_include_directories(${LIBRARY_NAME}
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(${LIBRARY_NAME}
    PUBLIC
        ara::exec_execution_client
        ara::iam_grant
        ara::iam
        ara::iam_ipc
        ara::iam_parameters
        ara::log
        apd::manifestreader
        ${ADAPTIVEPLATFORM_LIBRARIES}
        ${ARAEXEC_LIBRARIES}
        Boost::boost
        ${Boost_FILESYSTEM_LIBRARY}
        ${Boost_SYSTEM_LIBRARY}
        Threads::Threads
)

# Due to CMake issue #19387, no target is created by the PkgConfig module for header-only libraries such as RapidJSON
# when installing into the default system paths, as is done in typical Yocto builds.
# As a workaround, omit "linking" in that case (which still works, because the headers are then found anyway).
if(TARGET PkgConfig::RapidJSON)
    target_link_libraries(${LIBRARY_NAME} PUBLIC PkgConfig::RapidJSON)
endif()

add_library(iam::${LIBRARY_NAME} ALIAS ${LIBRARY_NAME})

#  --------------------------------------------------------------------------
#  Main executable
#  --------------------------------------------------------------------------
set(EXECUTABLE_NAME access_manager)

add_executable(${EXECUTABLE_NAME}
    ${CMAKE_CURRENT_LIST_DIR}/main.cpp
)

target_link_libraries(${EXECUTABLE_NAME}
    PUBLIC
        ${LIBRARY_NAME}
)

target_compile_definitions(${EXECUTABLE_NAME} PRIVATE APD_APP_INSTALL_PREFIX=${APD_APP_INSTALL_PREFIX})

if(ARA_ENABLE_TESTS)
    set(TEST_TARGET_SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR})
    add_subdirectory(test)
endif()

apd_install_app_executable(${EXECUTABLE_NAME} ${EXECUTABLE_NAME})

apd_install_app_execution_manifest(${EXECUTABLE_NAME} ${PROJECT_SOURCE_DIR}/files/manifests/MANIFEST.json)
