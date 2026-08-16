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

set(APD_CMAKE_INSTALL_BINTESTDIR ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/update-reparsing)

# install config
install(
    DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/config/
    DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR}
    USE_SOURCE_PERMISSIONS
)

# Executable application-with-version-number
install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR}/opt/application-with-version-number/bin/
    RENAME application-with-version-number
)

# Executable application-in-different-folder
install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR}/var/application-in-different-folder/bin/
    RENAME application-in-different-folder
)

# Executable removable-application
install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR}/opt/removable-application/bin/
    RENAME removable-application
)

# Executable unchanged-application
install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR}/opt/unchanged-application/bin/
    RENAME unchanged-application
)

# Executable updatable-application
install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR}/opt/updatable-application/bin/
    RENAME updatable-application
)

# Executable newly-installed-application
install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR}/var/temp/newly-installed-application/bin/
    RENAME newly-installed-application
)


# install bash script to execute test
install(
    PROGRAMS update-reparsing-test.sh
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}
    RENAME apd-exec-testupdate-reparsing
)

# install helper scripts
install(
    PROGRAMS install-update.sh
    DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR}
)

install(
    PROGRAMS revert-update.sh
    DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR}
)

# test state player
set(APD_CMAKE_INSTALL_BINTESTDIR ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/update-reparsing/opt/state-player/bin)

apd_add_test(state-player
    SOURCES test-state-player.cpp
    LIBS target-execution-client
         target-state-client
)

