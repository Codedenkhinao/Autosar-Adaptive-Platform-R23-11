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

#ifndef ARA_PER_TEST_HELPERS_MANIFEST_DATA_H_
#define ARA_PER_TEST_HELPERS_MANIFEST_DATA_H_

#include "ara/core/string.h"
#include "ara/core/instance_specifier.h"
#include "ara/per/manifestaccess/manifest_helper.h"

namespace ara
{
namespace per
{

struct ManifestData
{
    // TODOAP: this invalid specifier is a workaround because empty path is not valid and will lead to crush
    ManifestData()
        : specifier_("invalid")
    { }
    ManifestData(ara::core::InstanceSpecifier specifier,
        bool isReadOnly,
        ara::core::String name,
        ara::core::String uri,
        std::uint32_t minSize,
        std::uint32_t maxSize,
        std::uint32_t updateStrategy,
        ara::core::String keyValuePairs,
        ara::core::Vector<FileInitData> fileInitialData,
        bool useRedundancy,
        bool useCrc,
        std::uint32_t redundancyTotal,
        std::uint32_t redundancyMinimal,
        ara::core::String executableVersion,
        ara::core::String softwareClusterVersion,
        ara::core::String perDataRequiredComSpec,
        ara::core::String cypherParameters)
        : specifier_(specifier)
        , isReadOnly_(isReadOnly)
        , name_(name)
        , uri_(uri)
        , minSize_(minSize)
        , maxSize_(maxSize)
        , updateStrategy_(updateStrategy)
        , keyValuePairs_(keyValuePairs)
        , fileInitialData_(fileInitialData)
        , useRedundancy_(useRedundancy)
        , useCrc_(useCrc)
        , redundancyTotal_(redundancyTotal)
        , redundancyMinimal_(redundancyMinimal)
        , executableVersion_(executableVersion)
        , softwareClusterVersion_(softwareClusterVersion)
        , perDataRequiredComSpec_(perDataRequiredComSpec)
        , cypherParameters_(cypherParameters)
    { }

    ara::core::InstanceSpecifier specifier_;
    bool isReadOnly_;
    ara::core::String name_;
    ara::core::String uri_;
    std::uint32_t minSize_;
    std::uint32_t maxSize_;
    std::uint32_t updateStrategy_;
    ara::core::String keyValuePairs_;
    ara::core::Vector<FileInitData> fileInitialData_;
    bool useRedundancy_;
    bool useCrc_;
    std::uint32_t redundancyTotal_;
    std::uint32_t redundancyMinimal_;
    ara::core::String executableVersion_;
    ara::core::String softwareClusterVersion_;
    ara::core::String perDataRequiredComSpec_;
    ara::core::String cypherParameters_;
};

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_TEST_HELPERS_MANIFEST_DATA_H_
