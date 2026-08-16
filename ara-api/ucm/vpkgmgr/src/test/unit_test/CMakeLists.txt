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

apd_add_test(apd-vpm-testpackage-manager
	SOURCES
		vehicle_package_manager/vehicle_package_manager_test.cpp
		parser/vehicle_package_parser_test.cpp
		fsm_paths.cpp
		vehicle_package_manager_impl_test.cpp
		communication_with_subordinates.cpp
	INCLUDES
		${CMAKE_CURRENT_SOURCE_DIR}
	LIBS
		vpm_common
		ara::ara_ucm_libtransfer
		ara::ara_ucm_libextraction
		ara::ara_ucm_libcrypto
		ara::ara_ucm_libparsing
		ara::exec_execution_client
		${Boost_LIBRARIES}
)

file(TOUCH ${CMAKE_CURRENT_BINARY_DIR}/VPMHistoryTest.json)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/VPMHistoryTest.json
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/VpmHistorySchema.json
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test1.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test2.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test3.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test4.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test5.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test6.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test7.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test8.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test9.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test10.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test11.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test12.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test13.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test14.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test15.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test16.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test17.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test18.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/templates/dependency_test19.arxml
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/vpm)
