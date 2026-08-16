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

find_package(ara-com REQUIRED)

set(DMCOMMON_SRC
    ara_com_main-DiagnosticManagerSwComponent.cpp
    common/diagnostic_manager_plugin_factory_impl.cpp
    dcm/connection/uds_message.cpp
    dcm/connection/uds_message_ext.cpp
    dcm/service/i_service_validation.cpp
    dcm/service/service_processor.cpp
    dcm/service/service_processor_session_support.cpp
    dcm/service/service_processor_with_sid.cpp
)

add_library(DMCommon SHARED ${DMCOMMON_SRC})
target_link_libraries(DMCommon
    INTERFACE
        ${COMMUNICATION_LIBRARY}
    PUBLIC
        ara_com
        Boost::boost
)

set(DMCOMMON_CMAKE_DIR ${CMAKE_CURRENT_LIST_DIR})

include_directories(${DMCOMMON_INCLUDE_DIRS})

install (
    TARGETS DMCommon
    EXPORT DMCommonTargets
    DESTINATION "${CMAKE_INSTALL_FULL_LIBDIR}"
)

file (RELATIVE_PATH REL_INCLUDE_DIR "${INSTALL_CMAKE_DIR}" "${CMAKE_INSTALL_FULL_INCLUDEDIR}")

