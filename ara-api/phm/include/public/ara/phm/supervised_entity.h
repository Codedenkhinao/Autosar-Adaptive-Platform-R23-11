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

#ifndef ARA_PHM_SUPERVISED_ENTITY_H_
#define ARA_PHM_SUPERVISED_ENTITY_H_

#include <cstdint>
#include <type_traits>
#include "ara/phm/phm.h"

namespace ara
{
namespace phm
{

/// @brief   SupervisedEntity Class Template
///
/// @uptrace{SWS_PHM_01132, f4784e76818b38ade268fda16cdd6f5dfecb07cd}
template <typename EnumT>
class SupervisedEntity : public PHM
{
public:
    /// @brief   Creation of a SupervisedEntity
    ///
    /// @uptrace{SWS_PHM_01123, a59e2f3f0ea57e823bbdec47ee5ab65855296e0b}
    explicit SupervisedEntity(const ara::core::InstanceSpecifier& instance);

    /// @brief   The copy constructor for SupervisedEntity shall not be used
    ///
    /// @uptrace{SWS_PHM_01212, 47ebf811f09ceb33f8f5a3cf3151f56880c078a4}
    SupervisedEntity(const SupervisedEntity& se) = delete;

    /// @brief   Move constructor for SupervisedEntity
    ///
    /// @uptrace{SWS_PHM_01214, 79a180b14e3c66d6934e69395392b6d20ad44923}
    SupervisedEntity(SupervisedEntity&& se) noexcept = default;

    /// @brief   The copy assignment operator for SupervisedEntity shall not be used
    ///
    /// @uptrace{SWS_PHM_01213, aa21da1296a2a43697df13ad02c6630be4ece8b4}
    SupervisedEntity& operator=(const SupervisedEntity& se) = delete;

    /// @brief   Move assignment operator for SupervisedEntity
    ///
    /// @uptrace{SWS_PHM_01215, f94ebd91c208ec3c59c5e0111639beda65255161}
    SupervisedEntity& operator=(SupervisedEntity&& se) noexcept = default;

    /// @brief   Destructor of a SupervisedEntity
    ///
    /// @uptrace{SWS_PHM_01211, 71dcfc18f5c4d39496283b32d00e9d764a7c9018}
    ~SupervisedEntity() noexcept = default;

    /// @brief   ReportCheckpoint method declaration
    ///
    /// @uptrace{SWS_PHM_01127, 440ffa445c2d5fe77a111a5fd1e80f916b32f3af}
    void ReportCheckpoint(EnumT checkpointId) noexcept;
};

template <typename EnumT>
SupervisedEntity<EnumT>::SupervisedEntity(const ara::core::InstanceSpecifier& instance)
{
    PHM::SupervisedEntityInstance(instance);
}

template <typename EnumT>
void SupervisedEntity<EnumT>::ReportCheckpoint(EnumT checkpointId) noexcept
{
    PHM::ReportCheckpoint(static_cast<std::uint32_t>(checkpointId));
}
}  // namespace phm
}  // namespace ara

#endif  // ARA_PHM_SUPERVISED_ENTITY_H_
