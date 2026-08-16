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

set(PROJECT_NAME "ara-phm-client")

add_library(${PROJECT_NAME} SHARED
    src/libphm_client.cpp
)

set_property(TARGET ${PROJECT_NAME} PROPERTY POSITION_INDEPENDENT_CODE ON)

target_include_directories(${PROJECT_NAME}
PUBLIC
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public>
    $<INSTALL_INTERFACE:include>
PRIVATE
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/private>
)

target_link_libraries(${PROJECT_NAME}
PUBLIC
    ara::core-types
PRIVATE
    ara::log
    apd::manifestreader
    $<BUILD_INTERFACE:phm-objects-common>
)

# create .cmake and install to sysroot location for other FCs cmake project build operation
# Create *.pc file from ara-phm.pc.in and install to /sysroot/lib/pkgconfig
if(PKG_CONFIG_FOUND)
    set(LIBRARIES "-lara_phm_client")
    configure_file(${PROJECT_SOURCE_DIR}/files/pkgconfig/ara-phm.pc.in ara-phm-client.pc @ONLY)
    install(
        FILES ${CMAKE_CURRENT_BINARY_DIR}/ara-phm-client.pc
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
    )
endif()
# Create *-config.cmake file
configure_package_config_file(
    ${PROJECT_SOURCE_DIR}/files/cmake/ara-phm-config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/ara-phm-client-config.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ara-phm-client
    NO_CHECK_REQUIRED_COMPONENTS_MACRO
)
# Create *-config-version.cmake file
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/ara-phm-client-config-version.cmake
    COMPATIBILITY ExactVersion
)
# Install *-config.cmake and *-version.cmake files
install(
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/ara-phm-client-config.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/ara-phm-client-config-version.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ara-phm-client
)

set(PHM_CLIENT_PUBLIC_HEADERS
    # client interface header files: interface classes for Supervision, HealthChannel, RecoveryAction and PHM errors
    ${PROJECT_SOURCE_DIR}/include/public/ara/phm/supervised_entity.h
    ${PROJECT_SOURCE_DIR}/include/public/ara/phm/health_channel.h
    ${PROJECT_SOURCE_DIR}/include/public/ara/phm/recovery_action.h
    ${PROJECT_SOURCE_DIR}/include/public/ara/phm/phm_error_domain.h
    # TBD: TO BE UPDATED, change class design, move internal header under this to private
    ${PROJECT_SOURCE_DIR}/include/public/ara/phm/phm.h
    ${PROJECT_SOURCE_DIR}/include/public/ara/phm/global_supervision_status.h
    ${PROJECT_SOURCE_DIR}/include/public/ara/phm/local_supervision_status.h
    ${PROJECT_SOURCE_DIR}/include/public/ara/phm/types.h
)

string(REPLACE "-" "_" LIBRARY_NAME "${PROJECT_NAME}")

set_target_properties(${PROJECT_NAME} PROPERTIES
    OUTPUT_NAME ${LIBRARY_NAME}
    PUBLIC_HEADER "${PHM_CLIENT_PUBLIC_HEADERS}"
    EXPORT_NAME phm_client
)

install(
    TARGETS ${PROJECT_NAME}
    EXPORT target-export-phm-client
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ara/phm
)

install(
    EXPORT target-export-phm-client
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ara-phm-client
    NAMESPACE ara::
    FILE ara-phm-targets.cmake
)
