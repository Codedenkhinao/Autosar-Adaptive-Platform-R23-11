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

include(CMakePackageConfigHelpers)

include("GNUInstallDirs")

set(CONFIG_SWCL_MANIFEST      "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}/TEMPLATE_SWCL_MANIFEST.json")
set(CONFIG_SWPKG_MANIFEST     "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}/TEMPLATE_SWPKG_MANIFEST.json")
set(CONFIG_INSERT_CHECKSUM_SCRIPT  "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}/insert_checksum.sh")
set(CONFIG_VEHICLE_PACKAGE_GEN_SCRIPT  "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}/vehiclepackage_generator")
# set(CONFIG_PACKAGER_CRT       "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}/packager_crt.pem")
# set(CONFIG_PACKAGER_KEY       "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}/packager_key.pem")
# set(CONFIG_VENDOR_CRT         "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}/vendor_crt.pem")
# set(CONFIG_VENDOR_KEY         "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}/vendor_key.pem")
# set(CONFIG_OEMSUBCA_CRT       "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}/oemsubca_crt.pem")
# set(CONFIG_INTEGRATOR_CRT     "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}/integrator_crt.pem")
# set(CONFIG_INTEGRATOR_KEY     "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}/integrator_key.pem")

configure_package_config_file(
    ${PROJECT_SOURCE_DIR}/files/cmake/${PROJECT_NAME}-config.cmake.in
    ${PROJECT_BINARY_DIR}/${PROJECT_NAME}-config.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}
    PATH_VARS CONFIG_SWCL_MANIFEST CONFIG_SWPKG_MANIFEST CONFIG_INSERT_CHECKSUM_SCRIPT CONFIG_VEHICLE_PACKAGE_GEN_SCRIPT
    NO_CHECK_REQUIRED_COMPONENTS_MACRO
)

install(FILES "${PROJECT_SOURCE_DIR}/files/TEMPLATE_SWCL_MANIFEST.json"
    "${PROJECT_SOURCE_DIR}/files/TEMPLATE_SWPKG_MANIFEST.json"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}"
)

install(PROGRAMS "${PROJECT_SOURCE_DIR}/files/insert_checksum.sh"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}"
)

install(PROGRAMS "${PROJECT_SOURCE_DIR}/files/vehiclepackage_generator"
    DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}"
)

install(FILES ${PROJECT_BINARY_DIR}/${PROJECT_NAME}-config.cmake
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}"
)

install(FILES "${PROJECT_SOURCE_DIR}/files/cmake/${PROJECT_NAME}.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}"
)

# install(FILES 
#     "${PROJECT_SOURCE_DIR}/files/integrator_crt.pem"
#     "${PROJECT_SOURCE_DIR}/files/integrator_key.pem"
#     "${PROJECT_SOURCE_DIR}/files/oemsubca_crt.pem"
#     "${PROJECT_SOURCE_DIR}/files/oemca_crt.pem"
#     "${PROJECT_SOURCE_DIR}/files/packager_crt.pem"
#     "${PROJECT_SOURCE_DIR}/files/packager_key.pem"
#     "${PROJECT_SOURCE_DIR}/files/vendor_crt.pem"
#     "${PROJECT_SOURCE_DIR}/files/vendor_key.pem"
#     DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}"
# )
