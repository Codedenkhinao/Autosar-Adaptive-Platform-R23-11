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

find_package(GTest)

set(EXECUTABLES_HANDLER_TEST_INSTALLDIR ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-manager/config-executables-handler-test/)

# install config
install(
  DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/config/
  DESTINATION ${EXECUTABLES_HANDLER_TEST_INSTALLDIR}/
  USE_SOURCE_PERMISSIONS
)

# install dummy binaries
install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${EXECUTABLES_HANDLER_TEST_INSTALLDIR}/opt/StateManager/bin
    RENAME StateManager
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${EXECUTABLES_HANDLER_TEST_INSTALLDIR}/opt/ProcessInCustomFG/bin
    RENAME ProcessInCustomFG
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${EXECUTABLES_HANDLER_TEST_INSTALLDIR}/var/AdditionalApplication/bin
    RENAME AdditionalApplication
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${EXECUTABLES_HANDLER_TEST_INSTALLDIR}/var/NewlyInstalledAppInCustomFG/bin
    RENAME NewlyInstalledAppInCustomFG
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${EXECUTABLES_HANDLER_TEST_INSTALLDIR}/opt/MovableApp/bin
    RENAME MovableApp
)

# install helper scripts
 install(
    PROGRAMS install-update.sh
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-manager/
)

 install(
    PROGRAMS revert-update.sh
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-manager/
)

install(
    PROGRAMS setup-directory-for-update.sh
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-manager/
)
