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

#ifndef ARA_PHM_SUPERVISED_ENTITIES_ENGINE_RADARSUPERVISEDENTITYINTERFACE_H_
#define ARA_PHM_SUPERVISED_ENTITIES_ENGINE_RADARSUPERVISEDENTITYINTERFACE_H_

namespace ara
{
namespace phm
{
namespace supervised_entities
{
namespace engine
{

/// @uptrace{SWS_PHM_00424, 84d07eba619db1c3a0bffd2d618bf0f4336568ab}
/// @uptrace{SWS_PHM_00425, 2623c5634777411aafe4b54a4d7844781ca1b130}
/// @uptrace{SWS_PHM_00426, 7caaa0ac0c89f13e324691af9a5e4c5ff2c39d1d}
enum class Checkpoints : std::uint32_t
{
    kInitializing = 0U,
    kInitialized = 1U,
    kRunningHigh = 2U,
    kRunningLow = 3U,
    kNormalMode = 4U,
    kPowerDown = 5U,
    kShuttingDown = 6U
};
}  // namespace engine
}  // namespace supervised_entities
}  // namespace phm
}  // namespace ara


#endif  // ARA_PHM_SUPERVISED_ENTITIES_ENGINE_RADARSUPERVISEDENTITYINTERFACE_H_
