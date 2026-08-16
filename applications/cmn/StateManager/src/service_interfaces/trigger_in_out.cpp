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

#include "service_interfaces/trigger_in_out.h"
#include "service_interfaces/conversion_utils.h"
#include "constants.h"
#include "ara/core/promise.h"
#include "ara/log/logger.h"

namespace apd
{
namespace sm
{
namespace
{
ara::log::Logger& Log() noexcept
{
    static ara::log::Logger& logger{ara::log::CreateLogger("SMIO", "SM_APPL Trigger InOut")};
    return logger;
}
}  // namespace

TriggerInOutService::TriggerInOutService(ara::com::InstanceIdentifier instance_id,
    std::shared_ptr<StateRequestBuffer> stateRequestBuffer)
    : Skeleton(instance_id, ara::com::MethodCallProcessingMode::kEvent)
    , stateRequestBuffer_(stateRequestBuffer)
{ }

ara::core::Future<maaz::sm::FGStateTransition> TriggerInOutService::SetTrigger(maaz::sm::FGStateTransition transition)
{
    Log().LogInfo() << "TriggerInOut Service was called. Processing the request.";

    // processing the FGStateTransition can be avoided by configuring it as a struct of two strings
    ara::core::Vector<ara::core::String> processedTransition = util::SplitStateTransitionString(transition);
    if (processedTransition.size() != kExpectedLength) {
        Log().LogError() << "Invalid parameter for state transition.";
        // TODO: clarify if defining and returning a project specific error code is suited here.
        ara::core::Promise<maaz::sm::FGStateTransition> promise;
        promise.set_value(std::move(transition));
        return promise.get_future();
    }

    std::shared_ptr<StateRequest> stateRequest
        = std::make_shared<StateRequest>(processedTransition[kFgNameIndex], processedTransition[kFgStateIndex]);
    stateRequest->maxNumberOfAttempts = kAdditionalAttempts;
    stateRequestBuffer_->Insert(stateRequest);

    ara::core::Promise<maaz::sm::FGStateTransition> promise;
    promise.set_value(std::move(transition));
    return promise.get_future();
}

void TriggerInOutService::InitializeService()
{
    Trigger.RegisterSetHandler(std::bind(&TriggerInOutService::SetTrigger, this, std::placeholders::_1));

    Log().LogInfo() << "Initialize fields";
    Trigger.Update("");
    Notifier.Update("");

    Log().LogInfo() << "Start offering the service";
    OfferService();
}

}  // namespace sm
}  // namespace apd
