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

add_executable(result_demo_ex result_demo.cpp)
target_link_libraries(result_demo_ex PRIVATE ara::core-types)

add_executable(result_demo_noex result_demo.cpp)
target_compile_options(result_demo_noex PUBLIC -fno-exceptions -fno-rtti)
target_compile_definitions(result_demo_noex PUBLIC ARA_NO_EXCEPTIONS)
target_link_libraries(result_demo_noex PRIVATE ara::core-types)

# ----

apd_add_test(apd-core-testabort
	SOURCES test_abort.cpp
	LIBS ara::core-types
	OPTIONS -Wno-noexcept-type
)

apd_add_test(apd-core-testarray
	SOURCES test_array.cpp
	LIBS ara::core-types
)

apd_add_test(apd-core-testbasicstring
	SOURCES test_basicstring.cpp
	LIBS ara::core-types
)

apd_add_test(apd-core-testbyte
	SOURCES test_byte.cpp
	LIBS ara::core-types
)

apd_add_test(apd-core-testcoreerrordomain
	SOURCES test_core_error_domain.cpp
	LIBS ara::core-types
)

apd_add_test(apd-core-testerrorcode
	SOURCES test_error_code.cpp
	LIBS ara::core-types
)

apd_add_test(apd-core-testinstancespecifier
	SOURCES test_instance_specifier.cpp
	LIBS ara::core-types
)

apd_add_test(apd-core-testmap
	SOURCES test_map.cpp
	LIBS ara::core-types
)

apd_add_test(apd-core-testoptional
	SOURCES test_optional.cpp
	LIBS ara::core-types
)

apd_add_test(apd-core-testresult_ex
	SOURCES test_result.cpp
	LIBS
		ara::core-types
		apd::testutils
)

apd_add_test(apd-core-testresult_noex
	SOURCES test_result.cpp
	LIBS
		ara::core-types
		apd::testutils
	OPTIONS -fno-exceptions -fno-rtti
	DEFINITIONS ARA_NO_EXCEPTIONS
)

apd_add_test(apd-core-testresult-properties
	SOURCES test_result_properties.cpp
	LIBS
		ara::core-types
		apd::testutils
)
set_target_properties(apd-core-testresult-properties PROPERTIES
	CXX_STANDARD 17
)

apd_add_test(apd-core-testscalelinearandtexttable
	SOURCES test_scalelinearandtexttable.cpp
	LIBS ara::core-types
)

apd_add_test(apd-core-testspan
	SOURCES test_span.cpp
	LIBS ara::core-types
)

apd_add_test(apd-core-teststeadyclock
	SOURCES test_steady_clock.cpp
	LIBS ara::core-types
)

apd_add_test(apd-core-teststring
	SOURCES test_string.cpp
	LIBS ara::core-types
)

apd_add_test(apd-core-teststringview
	SOURCES test_string_view.cpp
	LIBS
		ara::core-types
		apd::testutils
)

apd_add_test(apd-core-testvector
	SOURCES test_vector.cpp
	LIBS ara::core-types
)
