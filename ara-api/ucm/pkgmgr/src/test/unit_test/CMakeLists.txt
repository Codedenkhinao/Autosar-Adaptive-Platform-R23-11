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

set(TEST_SOURCES
    manifest_samples.cpp

    software_package_manager_test.cpp

    fsm/fsm_manager_test.cpp

    executors/activate_executor_test.cpp
    executors/process_executor_test.cpp
    executors/verify_executor_test.cpp
    executors/rollback_executor_test.cpp

    parsing/software_package_test.cpp
    parsing/software_cluster_test.cpp
    parsing/software_package_file_test.cpp
    parsing/software_cluster_manifest_parser_test.cpp
    parsing/software_package_manifest_parser_test.cpp
    parsing/manifest_parser_test.cpp

    storage/action_generator_test.cpp
    storage/install_action_test.cpp
    storage/remove_action_test.cpp
    storage/update_action_test.cpp
    storage/filesystem_swcl_manager_test.cpp

    test_helper.cpp
)

apd_add_test(apd-ucm-testpackage-manager
	SOURCES ${TEST_SOURCES}
	INCLUDES
		${CMAKE_CURRENT_SOURCE_DIR}
	LIBS
		pm_common
		ara::exec_execution_client
        ara::ara_ucm_libcrypto
		ara::ara_ucm_libtransfer
		ara::ara_ucm_libextraction
		ara::ara_ucm_libparsing
        Boost::thread
)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/HISTORYtest.json
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/ucm)

    install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/HISTORYtest2.json
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/ucm)

install(DIRECTORY
    ${CMAKE_CURRENT_SOURCE_DIR}/../data/opt
    USE_SOURCE_PERMISSIONS
    DESTINATION ${CMAKE_INSTALL_PREFIX}/var/apdtest/ucm)
