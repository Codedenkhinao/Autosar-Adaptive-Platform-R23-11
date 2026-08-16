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

set(UNCONFIGURED_FILE ${PROJECT_NAME}-config.cmake.in)
set(CONFIGURED_FILE ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config.cmake)
set(VERSION_FILE ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}-config-version.cmake)
set(TARGETS_FILE ${PROJECT_NAME}-targets)

set(INSTALL_LOCATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME})

# Create the *-config.cmake file
configure_package_config_file(
    ${UNCONFIGURED_FILE}
    ${CONFIGURED_FILE}
    INSTALL_DESTINATION ${INSTALL_LOCATION}
    NO_CHECK_REQUIRED_COMPONENTS_MACRO # package does not provide components
)

# Create *-config-version.cmake file
write_basic_package_version_file(
    ${VERSION_FILE}
    COMPATIBILITY ExactVersion
)

# Install *-config.cmake, *-config-targets.cmake and *-version.cmake files
install(
    FILES
        ${CONFIGURED_FILE}
        ${VERSION_FILE}
    DESTINATION
        ${INSTALL_LOCATION}
)

install(
    EXPORT ${TARGETS_FILE}
    DESTINATION ${INSTALL_LOCATION}
    NAMESPACE ara::
)
