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

set(LIBRARY_NAME ara_wrsomeipbinding)

find_package(apd-wrsomeip REQUIRED)

add_library(${LIBRARY_NAME}
	wrsomeip_binding.cpp
	wrsomeip_common.cpp
	wrsomeip_connection.cpp
	wrsomeip_proxy_factory.cpp
	wrsomeip_service_registry.cpp
	wrsomeip_error.cpp
	wrsomeip_error_domains.cpp
	skeleton/wrsomeip_skeleton_base_impl.cpp
	wrapper/wrsomeip_application_impl.cpp
	wrapper/wrsomeip_message_impl.cpp
	wrapper/wrsomeip_payload_impl.cpp
	wrapper/wrsomeip_runtime_impl.cpp
)
set_property(TARGET ${LIBRARY_NAME} PROPERTY POSITION_INDEPENDENT_CODE ON)

add_library(ara::${LIBRARY_NAME} ALIAS ${LIBRARY_NAME})

target_include_directories (${LIBRARY_NAME}
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
)

target_link_libraries(${LIBRARY_NAME}
    PRIVATE
        e2exf
        ara::core-types
    PUBLIC
        apd::wrsomeip
        ${WRS_LIB_JSON}
        ${WRS_LIB_RT}
)

target_compile_definitions(${LIBRARY_NAME} PRIVATE HAS_WRSOMEIP_BINDING)

install(TARGETS
    ${LIBRARY_NAME}
    EXPORT ${PROJECT_NAME}-targets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
