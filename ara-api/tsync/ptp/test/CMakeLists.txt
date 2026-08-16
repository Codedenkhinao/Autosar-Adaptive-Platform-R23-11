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

include_directories(${PROJECT_SOURCE_DIR}/include/private)

apd_add_test(apd-tsync-ptp-message-tests
	SOURCES
        message_tests.cpp
        ${PROJECT_SOURCE_DIR}/src/message.cpp
        ${PROJECT_SOURCE_DIR}/src/sync_message.cpp
        ${PROJECT_SOURCE_DIR}/src/follow_up_message.cpp
        LIBS
        ara::tsync
        ara::core
        ara::log
)

apd_add_test(apd-tsync-ptp-write-tests
	SOURCES
        ptp_write_tests.cpp
        raw_socket_mock.cpp
        clock_mock.cpp
        ${PROJECT_SOURCE_DIR}/src/ptp.cpp
        ${PROJECT_SOURCE_DIR}/src/message.cpp
        ${PROJECT_SOURCE_DIR}/src/sync_message.cpp
        ${PROJECT_SOURCE_DIR}/src/follow_up_message.cpp
        LIBS
        ara::tsync
        ara::core
        ara::log
)

apd_add_test(apd-tsync-ptp-read-tests
	SOURCES
        ptp_read_tests.cpp
        raw_socket_mock.cpp
        clock_mock.cpp
        ${PROJECT_SOURCE_DIR}/src/ptp.cpp
        ${PROJECT_SOURCE_DIR}/src/message.cpp
        ${PROJECT_SOURCE_DIR}/src/sync_message.cpp
        ${PROJECT_SOURCE_DIR}/src/follow_up_message.cpp
        LIBS
        ara::tsync
        ara::core
        ara::log
)
