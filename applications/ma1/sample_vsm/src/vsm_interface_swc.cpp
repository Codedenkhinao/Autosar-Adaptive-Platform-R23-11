#include "vsm_interface_swc.h"

#include <fstream>

constexpr static const char* const kNoSafetyConditionsTag = "NONE";

static ara::core::String CampaignStateType2String(const ara::vucm::CampaignStateType campaignState)
{
    switch (campaignState) {
    case ara::vucm::CampaignStateType::kIdle: {
        return "kIdle";
    }
    case ara::vucm::CampaignStateType::kSyncing: {
        return "kSyncing";
    }
    case ara::vucm::CampaignStateType::kVehiclePackageTransferring: {
        return "kVehiclePackageTransferring";
    }
    case ara::vucm::CampaignStateType::kSoftwarePackage_Transferring: {
        return "kSoftwarePackage_Transferring";
    }
    case ara::vucm::CampaignStateType::kProcessing: {
        return "kProcessing";
    }
    case ara::vucm::CampaignStateType::kActivating: {
        return "kActivating";
    }
    case ara::vucm::CampaignStateType::kVehicleChecking: {
        return "kVehicleChecking";
    }
    case ara::vucm::CampaignStateType::kCancelling: {
        return "kCancelling";
    }
    default: {
        return "Unknown campaign state: " + static_cast<std::underlying_type_t<decltype(campaignState)>>(campaignState);
    }
    }
    return ara::core::String{};
}

VsmInterfaceSwc::VsmInterfaceSwc(std::shared_ptr<ara::vucm::proxy::VehicleStateManagerInterfaceProxy>& proxy,
    ara::log::Logger& logger)
    : proxy_(std::move(proxy))
    , logger_{logger}
{
    EstablishSubscriptions();
}

VsmInterfaceSwc::~VsmInterfaceSwc()
{
    logger_.LogInfo() << "Unsubscribing from campaign state field...";
    proxy_->CampaignState.UnsetReceiveHandler();
    proxy_->CampaignState.UnsetSubscriptionStateChangeHandler();
    proxy_->CampaignState.Unsubscribe();

    logger_.LogInfo() << "Unsubscribing from safety conditions field...";
    proxy_->VehicleConditionCollection.UnsetReceiveHandler();
    proxy_->VehicleConditionCollection.UnsetSubscriptionStateChangeHandler();
    proxy_->VehicleConditionCollection.Unsubscribe();
}

void VsmInterfaceSwc::EstablishSubscriptions()
{
    // initial update
    {
        std::lock_guard<std::mutex> guard(mutexSafetyConditions_);
        safetyConditions_ = proxy_->VehicleConditionCollection.Get().get();
    }

    {
        std::lock_guard<std::mutex> guard(mutexCampaignState_);
        campaignState_ = proxy_->CampaignState.Get().get();
    }

    proxy_->VehicleConditionCollection.SetReceiveHandler([this] {
        logger_.LogInfo() << "Safety Conditions Receive Handler";
        const auto result = proxy_->VehicleConditionCollection.GetNewSamples([this](auto sample) {
            std::lock_guard<std::mutex> guard(mutexSafetyConditions_);
            ++rolloutStepNumber_;
            safetyConditions_ = *sample;
        });

        if (!result) {
            logger_.LogError() << "Could not retrieve the new safety conditions";
            return;
        }

        if ((safetyConditions_).empty() || safetyConditions_[0].condition == kNoSafetyConditionsTag) {
            logger_.LogInfo() << "No safety conditions required";
            return;
        }

        std::lock_guard<std::mutex> guard(mutexSafetyConditions_);
        areSafetyConditionsAvailable_ = true;
    });

    proxy_->CampaignState.SetReceiveHandler([this] {
        logger_.LogInfo() << "Campaign State Handler";
        const auto result = proxy_->CampaignState.GetNewSamples([this](auto sample) {
            logger_.LogInfo() << "Campaign state change:" << CampaignStateType2String(campaignState_) << "->"
                              << CampaignStateType2String(*sample);
            std::lock_guard<std::mutex> guard(mutexCampaignState_);
            campaignState_ = *sample;
        });

        if (!result) {
            logger_.LogError() << "Could not retrieve the new campaign state";
        }

        if (campaignState_ == ara::vucm::CampaignStateType::kVehicleChecking) {
            std::lock_guard<std::mutex> guard(mutexCampaignState_);
            isVehCheckResNeeded_ = true;

            /* Solution for OTA Client not transitioning to Idle */
            ara::core::Optional<bool> check = {true};
            proxy_->VehicleCheck(*check);
        }
    });

    proxy_->VehicleConditionCollection.SetSubscriptionStateChangeHandler([&](ara::com::SubscriptionState substate) {
        switch (substate) {
        case ara::com::SubscriptionState::kNotSubscribed: {
            logger_.LogInfo() << "Safety conditions field is not subscribed";
            break;
        }
        case ara::com::SubscriptionState::kSubscriptionPending: {
            logger_.LogInfo() << "Safety conditions field subscription pending...";
            break;
        }
        case ara::com::SubscriptionState::kSubscribed: {
            logger_.LogInfo() << "Safety conditions field subscribed!";
            break;
        }

        default:
            break;
        }
    });

    proxy_->CampaignState.SetSubscriptionStateChangeHandler([&](ara::com::SubscriptionState substate) {
        switch (substate) {
        case ara::com::SubscriptionState::kNotSubscribed: {
            logger_.LogInfo() << "Campaign state field is not subscribed";
            break;
        }
        case ara::com::SubscriptionState::kSubscriptionPending: {
            logger_.LogInfo() << "Campaign state field subscription pending...";
            break;
        }
        case ara::com::SubscriptionState::kSubscribed: {
            logger_.LogInfo() << "Campaign state field subscribed!";
            break;
        }

        default:
            break;
        }
    });

    proxy_->VehicleConditionCollection.Subscribe(1);
    proxy_->CampaignState.Subscribe(1);
}
