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

set(DEM_src
    dem_runtime_context.cpp
    dem_uds_processor_factory.cpp
    diagnostic_event_manager.cpp
    service_skeleton/clear_dtc_impl.cpp
    service_skeleton/operation_cycle_impl.cpp
    service_skeleton/diagnostic_event_impl.cpp
    service_skeleton/dtc_information_impl.cpp
    config/did_configuration.cpp
    opcycle/operation_cycle.cpp
    events/dem_diagnostic_common_props.cpp
    events/no_debounce.cpp
    events/dem_dtc.cpp
    events/event_related_data/diagnostic_freeze_frame.cpp
    events/event_related_data/memory_mapping_handler.cpp
    events/dem_dtc_filter.cpp
    events/dem_dtc_manager.cpp
    events/counter_debounce.cpp
    events/event_status_handler.cpp
    events/dtc_status_handler.cpp
    events/dem_dtc_group.cpp
    events/debounce_manager.cpp
    events/dem_event.cpp
    events/diagnostic_monitor_proxy.cpp
    condition/enable_condition_group.cpp
    condition/enable_condition.cpp
    types/debouncing_state.cpp
    types/dtc_status.cpp
    types/event_status.cpp
    uds_processors/0x14_clear_diagnostic_information.cpp
    uds_processors/0x19_read_dtc_information.cpp
    uds_processors/0x19_read_dtc_information_config.cpp
    uds_processors/0x85_control_dtc_setting.cpp
)

add_library(dem STATIC ${DEM_src})
set_property(TARGET dem PROPERTY POSITION_INDEPENDENT_CODE ON)
add_dependencies(dem dmMiddlewareInterfaces)
target_include_directories(dem PRIVATE ${DMCOMMON_INCLUDE_DIRS} ${PROJECT_BINARY_DIR}/gen/includes/)
target_link_libraries(dem
	PUBLIC
		ara::log
)
