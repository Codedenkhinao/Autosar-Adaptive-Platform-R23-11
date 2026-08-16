// --------------------------------------------------------------------------
// |              _    _ _______     .----.      _____         _____        |
// |         /\  | |  | |__   __|  .  ____ .    / ____|  /\   |  __ \       |
// |        /  \ | |  | |  | |    .  / __ \ .  | (___   /  \  | |__) |      |
// |       / /\ \| |  | |  | |   .  / / / / v   \___ \ / /\ \ |  _  /       |
// |      / /__\ \ |__| |  | |   . / /_/ /  .   ____) / /__\ \| | \ \       |
// |     /________\____/   |_|   ^ \____/  .   |_____/________\_|  \_\      |
// |                              . _ _  .                                  |
// --------------------------------------------------------------------------
//
// All Rights Reserved.
// Any use of this source code is subject to a license agreement with the
// AUTOSAR development cooperation.
// More information is available at www.autosar.org.
//
// Disclaimer
//
// This work (specification and/or software implementation) and the material
// contained in it, as released by AUTOSAR, is for the purpose of information
// only. AUTOSAR and the companies that have contributed to it shall not be
// liable for any use of the work.
//
// The material contained in this work is protected by copyright and other
// types of intellectual property rights. The commercial exploitation of the
// material contained in this work requires a license to such intellectual
// property rights.
//
// This work may be utilized or reproduced without any modification, in any
// form or by any means, for informational purposes only. For any other
// purpose, no part of the work may be utilized or reproduced, in any form
// or by any means, without permission in writing from the publisher.
//
// The work has been developed for automotive applications only. It has
// neither been developed, nor tested for non-automotive applications.
//
// The word AUTOSAR and the AUTOSAR logo are registered trademarks.
// --------------------------------------------------------------------------

#ifndef SAMPLE_ADAS_APP_ULTRASONICDETECTIONS_H_
#define SAMPLE_ADAS_APP_ULTRASONICDETECTIONS_H_

#include <mutex>
#include <string>
#include <random>

#include "ara/adi/sensoritf/ultrasonicdetectionsservice_proxy.h"
#include "ara/log/logger.h"

class UltrasonicDetections
{
    using UDProxy = ara::adi::sensoritf::proxy::UltrasonicDetectionsServiceProxy;

public:
    /// @brief Start service discovery
    UltrasonicDetections();

    /// @brief Store the received ultrasonicDetectionsInterface value
    /// @param ultrasonicDetectionsInterface
    void setUltrasonicDetectionsInterfaceValue(
        const ara::adi::sensoritf::UltrasonicDetectionsInterface& ultrasonicDetectionsInterface);

    /// @brief Check subscription to UltrasonicDetections Event
    void Act();

private:
    /// @brief Service Discovery on the specified port
    void Init();

    /// @brief  Check service instance is available or not and use the available proxy instance
    /// @param handles
    void serviceAvailabilityCallback(ara::com::ServiceHandleContainer<UDProxy::HandleType> handles);

#ifdef CAPABILITY_VECTOR
    bool pullCapablityVector();
#endif

    /// @brief Access the StaticObjectEvent contents
    void UltrasonicDetectionsInterfaceEventIsSubscribed();

    void UltrasonicDetectionsInterfaceEventIsNotSubscribed();

    void ReadUltrasonicDetectionsInterfaceEventData();

private:
    ara::adi::sensoritf::UltrasonicDetectionsInterface ultrasonicDetectionsInterface_;
    std::shared_ptr<UDProxy> m_ud_proxy_;
    bool m_ud_proxy_is_initialized{false};
    std::mutex m_proxy_mutex_;
    ara::core::Vector<bool> m_capVectorUltrasonicDetections_{};
    static const std::uint16_t m_kSizeCapVectorUltrasonicDetections_ = 87;

    ara::log::Logger& m_logger_{ara::log::CreateLogger("SAUD", "SampleAdas --> UltrasonicDetectionsService")};
};

#endif  // SAMPLE_ADAS_APP_ULTRASONICDETECTIONS_H_
