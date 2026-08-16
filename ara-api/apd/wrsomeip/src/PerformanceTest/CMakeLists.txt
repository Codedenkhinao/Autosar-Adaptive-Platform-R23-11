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

cmake_minimum_required(VERSION 3.2)

project(wrsomeip-performance-test
    VERSION 1.0.0
	LANGUAGES C
)

include(GNUInstallDirs)

find_package(apd-wrsomeip)

add_definitions(-D_XOPEN_SOURCE=700)

add_executable(MethodClient method_client.c utils.c)
add_executable(MethodServer method_server.c utils.c)
add_executable(EventClient event_client.c utils.c)
add_executable(EventServer event_server.c utils.c)

target_link_libraries(MethodClient
	apd::wrsomeip
)

target_link_libraries(MethodServer
	apd::wrsomeip
)

target_link_libraries(EventClient
	apd::wrsomeip
)

target_link_libraries(EventServer
	apd::wrsomeip
)

install(
	TARGETS MethodClient
	DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(
	TARGETS MethodServer
	DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(
	TARGETS EventClient
	DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(
	TARGETS EventServer
	DESTINATION ${CMAKE_INSTALL_BINDIR}
)
