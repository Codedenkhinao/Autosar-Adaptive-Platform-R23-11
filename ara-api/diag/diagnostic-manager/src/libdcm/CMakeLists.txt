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

set(DCM_src
    service/service_dispatch_table.cpp
    service/service_not_supported_processor.cpp
    service/processors/0x10_session_control.cpp
    service/processors/0x22_read_did.cpp
    service/processors/0x27_security_access.cpp
    service/processors/0x27_security_access_config.cpp
    service/processors/0x2e_write_did.cpp
    service/processors/0x3e_tester_present.cpp
    service/processors/0x31_routine_service.cpp
    service/diagnostic_manager_core_factory.cpp
    service/work_unit_service.cpp
    service/registry/registry_collection.cpp
    service/registry/security_registry.cpp
    service/registry/session_registry.cpp
    service_skeleton/diagnostic_status_impl.cpp
    diagnostic_communication_manager.cpp
    connection/connection.cpp
    connection/do_ip_packet.cpp
    connection/do_ip_connection.cpp
    connection/do_ip_handler.cpp
    connection/do_ip_constants.cpp
    connection/do_ip_connection_manager.cpp
    connection/do_ip_protocol_mgr.cpp
    connection/entity_identification.cpp
    conversation/conversation.cpp
    conversation/conversation_manager.cpp
)

add_library(dcm STATIC ${DCM_src})
set_property(TARGET dcm PROPERTY POSITION_INDEPENDENT_CODE ON)
add_dependencies(dcm dmMiddlewareInterfaces)
target_include_directories(dcm PRIVATE ${DMCOMMON_INCLUDE_DIRS} ${PROJECT_BINARY_DIR}/gen/includes/)
target_link_libraries(dcm
	INTERFACE
		DMCommon
		apd::rng
	PUBLIC
		ara::core-types
)
