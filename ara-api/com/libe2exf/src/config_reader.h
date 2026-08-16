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

#ifndef ARA_COM_LIBE2EXF_CONFIG_READER_H
#define ARA_COM_LIBE2EXF_CONFIG_READER_H

#include <cstdint>
#include <tuple>

#include <ara/com/e2exf/config.h>
#include <ara/com/e2exf/types.h>

#include "ara/core/string.h"

namespace ara
{
namespace com
{
namespace e2exf
{

Config LoadE2EConfiguration(const ara::core::String& filePath, ConfigurationFormat format);

ara::core::Map<std::tuple<std::uint16_t, std::uint16_t, std::uint16_t>, DataIdentifier> LoadE2EDataIdMapping(
    const ara::core::String& filePath,
    ConfigurationFormat format);

ara::core::Map<ara::com::e2exf::DataIdentifier, std::shared_ptr<ara::com::e2e::StateMachine>> LoadE2EStateMachines(
    const ara::core::String& filePath,
    ConfigurationFormat format);

}  // namespace e2exf
}  // namespace com
}  // namespace ara

#endif  // ARA_COM_LIBE2EXF_CONFIG_READER_H
