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

find_package(GTest REQUIRED)

set(APD_CMAKE_INSTALL_BINTESTDIR ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/state-client/opt/test-state-client/bin)
set(APD_APP_INSTALL_PREFIX ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/state-client/opt)

# install config
install(
  DIRECTORY config/
  DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/state-client
  USE_SOURCE_PERMISSIONS
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/state-client/opt/test-a/bin/
    RENAME test-a
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/state-client/opt/test-b/bin/
    RENAME test-b
)

install(
    PROGRAMS $<TARGET_FILE:target-test-demo-process>
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}/exec/state-client/opt/test-c/bin/
    RENAME test-c
)

# test state player
apd_add_test(state-client-test-state-player
  SOURCES state_client_test.cpp
  LIBS target-execution-client
       target-state-client
)

# install bash script
install(
    PROGRAMS state-client-test.sh
    DESTINATION ${ARA_CMAKE_INSTALL_BINTESTDIR}
    RENAME apd-exec-teststate-client
)

