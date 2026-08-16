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

set(PROJECT_NAME "ara-exec-execution-client")

add_library(target-execution-client
    ${CMAKE_CURRENT_LIST_DIR}/src/execution_client.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/exec_error_domain.cpp
)
set_property(TARGET target-execution-client PROPERTY POSITION_INDEPENDENT_CODE ON)

target_include_directories(target-execution-client
PUBLIC
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public>
    $<INSTALL_INTERFACE:include>
PRIVATE
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/private>
)

target_link_libraries(target-execution-client
PUBLIC
    ara::core-types
PRIVATE
    ara::log
    $<BUILD_INTERFACE:target-objects-common>
)

# Create *.pc file
if(PKG_CONFIG_FOUND)
    set(LIBRARIES "-lara_exec_execution_client")
    configure_file(${PROJECT_SOURCE_DIR}/files/pkgconfig/ara-exec.pc.in ara-exec-execution-client.pc @ONLY)
    install(
        FILES ${CMAKE_CURRENT_BINARY_DIR}/ara-exec-execution-client.pc
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
    )
endif()

# Create *-config.cmake file
configure_package_config_file(
    ${PROJECT_SOURCE_DIR}/files/cmake/ara-exec-config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/ara-exec-execution-client-config.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ara-exec-execution-client
    NO_CHECK_REQUIRED_COMPONENTS_MACRO
)
# Create *-config-version.cmake file
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/ara-exec-execution-client-config-version.cmake
    COMPATIBILITY ExactVersion
)
# Install *-config.cmake and *-version.cmake files
install(
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/ara-exec-execution-client-config.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/ara-exec-execution-client-config-version.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ara-exec-execution-client
)

set(EXECUTION_CLIENT_PUBLIC_HEADERS
    ${PROJECT_SOURCE_DIR}/include/public/ara/exec/execution_client.h
    ${PROJECT_SOURCE_DIR}/include/public/ara/exec/exec_error_domain.h
)

set_target_properties(target-execution-client PROPERTIES
    OUTPUT_NAME ara_exec_execution_client
    PUBLIC_HEADER "${EXECUTION_CLIENT_PUBLIC_HEADERS}"
    EXPORT_NAME exec_execution_client
)

install(
    TARGETS target-execution-client
    EXPORT target-export-execution-client
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ara/exec
)

install(
    EXPORT target-export-execution-client
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ara-exec-execution-client
    NAMESPACE ara::
    FILE ara-exec-targets.cmake
)
