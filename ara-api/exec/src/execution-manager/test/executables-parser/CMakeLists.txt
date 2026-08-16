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

set(EXECUTABLES_PARSER_TEST_INSTALLDIR ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-manager/config-executables-parser-test)
set(EXECUTABLES_PARSER_TEST_FAULTYINSTALLDIR ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/execution-manager/faultyconfig-executables-parser-test)

# install config
install(
  DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/config/
  DESTINATION ${EXECUTABLES_PARSER_TEST_INSTALLDIR}
  USE_SOURCE_PERMISSIONS
)

#install faultyconfig
install(
    DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/faultyconfig/
    DESTINATION ${EXECUTABLES_PARSER_TEST_FAULTYINSTALLDIR}
    USE_SOURCE_PERMISSIONS
)

# install dummy binaries for config
install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${EXECUTABLES_PARSER_TEST_INSTALLDIR}/opt/dummyapplication/bin/
    RENAME dummyapplication
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${EXECUTABLES_PARSER_TEST_INSTALLDIR}/opt/testapplication/bin/
    RENAME testapplication
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${EXECUTABLES_PARSER_TEST_INSTALLDIR}/var/process/bin/
    RENAME process
)

# install dummy binaries for faulty config
install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${EXECUTABLES_PARSER_TEST_FAULTYINSTALLDIR}/opt/applicationWithoutStartupConfigs/bin
    RENAME applicationWithoutStartupConfigs
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${EXECUTABLES_PARSER_TEST_FAULTYINSTALLDIR}/opt/applicationWithTwoBinaries/bin
    RENAME applicationWithTwoBinariesOne
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${EXECUTABLES_PARSER_TEST_FAULTYINSTALLDIR}/opt/applicationWithTwoBinaries/bin
    RENAME applicationWithTwoBinariesTwo
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${EXECUTABLES_PARSER_TEST_FAULTYINSTALLDIR}/opt/applicationWithTwoManifests/bin
    RENAME applicationWithTwoManifests
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${EXECUTABLES_PARSER_TEST_FAULTYINSTALLDIR}/opt/onlySuitableApplication/bin
    RENAME onlySuitableApplication
)
