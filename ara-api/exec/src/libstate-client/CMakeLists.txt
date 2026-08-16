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

set(PROJECT_NAME "ara-exec-state-client")

add_library(target-state-client
    ${CMAKE_CURRENT_LIST_DIR}/src/state_client.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/state_client_impl.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/function_group_state.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/meta_model_identifier_check.cpp
    ${STATE_CLIENT_PUBLIC_HEADERS}
    ${PROJECT_SOURCE_DIR}/include/private/ara/exec/internal/state_client_impl.h
    ${PROJECT_SOURCE_DIR}/include/private/ara/exec/internal/meta_model_identifier_check.h
)
set_property(TARGET target-state-client PROPERTY POSITION_INDEPENDENT_CODE ON)

target_include_directories(target-state-client
PUBLIC
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public>
PRIVATE
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/private>
)

target_link_libraries(target-state-client
PUBLIC
    ara::core-types
PRIVATE
    ara::log
    $<BUILD_INTERFACE:target-objects-common>
    target-execution-client
    Threads::Threads
)

if(ARA_ENABLE_TESTS)
    add_subdirectory(test)
endif()

# Create *.pc file
if(PKG_CONFIG_FOUND)
    set(LIBRARIES "-lara_exec_state_client")
    configure_file(${PROJECT_SOURCE_DIR}/files/pkgconfig/ara-exec.pc.in ara-exec-state-client.pc @ONLY)
    install(
        FILES ${CMAKE_CURRENT_BINARY_DIR}/ara-exec-state-client.pc
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
    )
endif()

# Create *-config.cmake file
configure_package_config_file(
    ${PROJECT_SOURCE_DIR}/files/cmake/ara-exec-config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/ara-exec-state-client-config.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ara-exec-state-client
    NO_CHECK_REQUIRED_COMPONENTS_MACRO
)

# Create *-config-version.cmake file
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/ara-exec-state-client-config-version.cmake
    COMPATIBILITY ExactVersion
)

# Install *-config.cmake and *-version.cmake files
install(
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/ara-exec-state-client-config.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/ara-exec-state-client-config-version.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ara-exec-state-client
)

set(STATE_CLIENT_PUBLIC_HEADERS
    ${PROJECT_SOURCE_DIR}/include/public/ara/exec/state_client.h
    ${PROJECT_SOURCE_DIR}/include/public/ara/exec/function_group_state.h
    ${PROJECT_SOURCE_DIR}/include/public/ara/exec/execution_error_event.h
)


set_target_properties(target-state-client PROPERTIES
    OUTPUT_NAME ara_exec_state_client
    PUBLIC_HEADER "${STATE_CLIENT_PUBLIC_HEADERS}"
    EXPORT_NAME exec_state_client
)

install(
    TARGETS target-state-client
    EXPORT target-export-state-client
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ara/exec
)

install(
    EXPORT target-export-state-client
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ara-exec-state-client
    NAMESPACE ara::
    FILE ara-exec-targets.cmake
)
