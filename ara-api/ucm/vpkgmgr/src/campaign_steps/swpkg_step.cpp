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

#include <boost/range/adaptor/reversed.hpp>

#include "ara/log/logger.h"
#include "campaign_steps/constants.h"
#include "swpkg_step.h"
#include "vehicle_package.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{
thread_local int32_t SwpStep::swpStepCount_{0};

constexpr static const char* const kActivationDesc = "activation;";
constexpr static const char* const kActivationTrue = "true";
constexpr static const char* const kProcessingDesc = "processing;";
constexpr static const char* const kTransferDesc = "transfer;";
constexpr static const char* const kInitializedDesc = "initialized";

SwpStep::SwpStep(const boost::property_tree::ptree& swpStepTree)
    : swpStepTree_(swpStepTree)
{
    // Initialize a Software Package Step based on its owned ptree
    // The major output of this initialization is the actionStepVector_ that holds all ActionSteps of this particular
    // Software Package Step

    ara::core::String actions;
    const auto transfersTag = swpStepTree_.get_child_optional(arxml::kTransfersTag);
    if (transfersTag) {
        const auto softwarePackageStoringTag = (*transfersTag).get_child(arxml::kSoftwarePackageStoringTag);
        const auto transferRefsTag = softwarePackageStoringTag.get_child_optional(arxml::kTransferRefsTag);
        if (transferRefsTag) {
            for (const auto& transferRef : (*transferRefsTag)) {
                TransferStep TransferStepObject(transferRef.second.data());
                actionStepVector_.emplace_back(TransferStepObject);
                actions += kTransferDesc;
            }
        }
    }

    const auto processRefTag = swpStepTree_.get_child_optional(arxml::kProcessRefTag);
    if (processRefTag) {
        const ara::core::String currentNode = (*processRefTag).data();
        const ProcessStep ProcessStepObject(currentNode);
        actionStepVector_.emplace_back(ProcessStepObject);
        actions += kProcessingDesc;
    }


    //ACTIVATION-SWITCH is no longer specified or used in R23
    const auto activationSwitch = "true";

    if (activationSwitch == kActivationTrue) {
        ActivationStep ActivationStepObject;
        actionStepVector_.emplace_back(ActivationStepObject);
        actions += kActivationDesc;
    }

    swpStepName_ = swpStepTree_.get_child(arxml::kShortNameTag).data();
    log_.LogDebug() << swpStepName_ + ":" << actions << kInitializedDesc;
    swpStepCount_++;
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
