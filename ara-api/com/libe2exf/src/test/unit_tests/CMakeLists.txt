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

add_compile_options(
	-DJSON_P04_CONFIG="e2exf/ve2e-p04-manifest.json"
	-DXML_P04_CONFIG="e2exf/ve2e-p04-manifest.xml"
	-DJSON_P05_CONFIG="e2exf/ve2e-p05-manifest.json"
	-DXML_P05_CONFIG="e2exf/ve2e-p05-manifest.xml"
	-DJSON_P06_CONFIG="e2exf/ve2e-p06-manifest.json"
	-DXML_P06_CONFIG="e2exf/ve2e-p06-manifest.xml"
	-DJSON_P07_CONFIG="e2exf/ve2e-p07-manifest.json"
	-DXML_P07_CONFIG="e2exf/ve2e-p07-manifest.xml"
	-DJSON_P11_CONFIG="e2exf/ve2e-p11-manifest.json"
	-DXML_P11_CONFIG="e2exf/ve2e-p11-manifest.xml"
	-DJSON_P22_CONFIG="e2exf/ve2e-p22-manifest.json"
	-DXML_P22_CONFIG="e2exf/ve2e-p22-manifest.xml"
	-DJSON_DATAID_MAPPING_CONFIG="e2exf/ve2e-dataid-mapping-manifest.json"
	)

apd_add_test(apd-e2exf-Status_Handler_checkTest
	SOURCES src/status_handler_test.cpp
	LIBS ${PROJECT_NAME} Boost::filesystem
)
apd_add_test(apd-e2exf-Transformer_checkTest
	SOURCES src/transformer_check_test.cpp
	LIBS ${PROJECT_NAME} Boost::filesystem
)
apd_add_test(apd-e2exf-Transformer_counterWrapAroundTest
	SOURCES src/transformer_counter_wrap_around_test.cpp
	LIBS ${PROJECT_NAME} Boost::filesystem
)
apd_add_test(apd-e2exf-Transformer_protectTest
	SOURCES src/transformer_protect_test.cpp
	LIBS ${PROJECT_NAME} Boost::filesystem
)
apd_add_test(apd-e2exf-Transformer_constructTest
	SOURCES src/transformer_transformer_test.cpp
	LIBS ${PROJECT_NAME} Boost::filesystem
)
apd_add_test(apd-e2exf-Transformer_multithreadingTest
	SOURCES src/transformer_multithreading_test.cpp
	LIBS ${PROJECT_NAME} Boost::filesystem
)

if (ARA_RUN_TESTS)
	file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/config/ DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/e2exf)	
endif()

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/config/ DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR}/e2exf)
