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

#ifndef ARA_PHM_HEALTH_CHANNEL_H_
#define ARA_PHM_HEALTH_CHANNEL_H_

#include <cstdint>
#include <type_traits>
#include "ara/phm/phm.h"

namespace ara
{
namespace phm
{

/// @brief   HealthChannel Class
///
/// @uptrace{SWS_PHM_01122, e7a74a8f5864155b1b6ddb17f9c2175122e516f1}
template <typename EnumT>
class HealthChannel : public PHM
{
public:
    /// @brief   Creation of a HealthChannel
    ///
    /// @uptrace{SWS_PHM_00457, 55c71642806a1e5f1b0acf35bc14bd0d28864e26}
    explicit HealthChannel(const ara::core::InstanceSpecifier& instance);

    /// @brief   The copy constructor for SupervisedEntity shall not be used
    ///
    /// @uptrace{SWS_PHM_01222, 5709f5d4dc87ac9e279111ea47a382615447f42a}
    HealthChannel(const HealthChannel& channel) = delete;

    /// @brief   Move constructor for HealthChannel
    ///
    /// @uptrace{SWS_PHM_01224, 10fa5dfc4cf945c532dc17509afa75275d8dcdc5}
    HealthChannel(HealthChannel&& channel) noexcept = default;

    /// @brief   The copy assignment operator for HealthChannel shall not be used
    ///
    /// @uptrace{SWS_PHM_01223, 412a4496ce1de90405c07a873e386c8201c68aeb}
    HealthChannel& operator=(const HealthChannel& channel) = delete;

    /// @brief   Move assignment operator for HealthChannel
    ///
    /// @uptrace{SWS_PHM_01225, 88d56e31b0259503f5ce96d3e2ee34f2d735b549}
    HealthChannel& operator=(HealthChannel&& channel) noexcept = default;

    /// @brief   Destructor of a HealthChannel
    ///
    /// @uptrace{SWS_PHM_01221, d174a33755c1d8d4acfa4a10a97db34d5c2c3b28}
    ~HealthChannel() noexcept = default;

    /// @brief   ReportHealthStatus method declaration
    ///
    /// @uptrace{SWS_PHM_01128, 2d688686ad6c8ee08646962c460c15fc3febb437}
    void ReportHealthStatus(EnumT healthStatusId) noexcept;
};

template <typename EnumT>
HealthChannel<EnumT>::HealthChannel(const ara::core::InstanceSpecifier& instance)
{
    PHM::HealthChannelInstance(instance);
}

template <typename EnumT>
void HealthChannel<EnumT>::ReportHealthStatus(EnumT healthStatusId) noexcept
{
    PHM::ReportCheckpoint(static_cast<std::uint32_t>(healthStatusId));
}

}  // namespace phm
}  // namespace ara

#endif  // ARA_PHM_HEALTH_CHANNEL_H_
