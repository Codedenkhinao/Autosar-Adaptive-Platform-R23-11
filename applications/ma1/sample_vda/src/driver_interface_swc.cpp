#include "driver_interface_swc.h"

DriverInterfaceSwc::DriverInterfaceSwc(std::shared_ptr<ara::vucm::proxy::VehicleDriverApplicationInterfaceProxy>& proxy)
    : proxy_(proxy)
{
    EstablishSubscriptions();
}

DriverInterfaceSwc::~DriverInterfaceSwc()
{
}

bool DriverInterfaceSwc::RespondApprovalRequest(bool driverResponse)
{
    const auto result = proxy_->DriverApproval(driverResponse).GetResult();
    if (result.HasValue()) {
        logger_.LogInfo() << "Driver response has been acknowledged";
        return true;
    }
    return false;
}

bool DriverInterfaceSwc::RequestSwPackageDescriptions()
{
    using namespace std::string_literals;
    // Logging the info, they shall be redirected to the hmi
    int index = 0;

    auto swPackageDescVec = proxy_->GetSwPackageDescription().get().packages;
    {
        std::lock_guard<std::mutex> lck(ara_software_update_mutex_);
        updateInfo_.swPackageDescVec = swPackageDescVec;
    }
    ara_software_update_cond_.notify_one();

    if (updateInfo_.swPackageDescVec.empty()) {
        logger_.LogWarn() << "No SwPackages";
        return false;
    }

    for (auto desc : updateInfo_.swPackageDescVec) {
        logger_.LogDebug() << "Package-" << ++index << "SwInfoName: " << desc.swDesc.name;
        logger_.LogDebug() << "            "
                           << "Version: " << desc.swDesc.version;
        logger_.LogDebug() << "            "
                           << "Duration: " << desc.duration;
        logger_.LogDebug() << "            "
                           << "Action: "
                           << "TODO";
    }

    return true;
}

bool DriverInterfaceSwc::RequestSwClusterDescriptions()
{
    // Logging the info, they shall be reidirected to the hmi
    int index = 0;

    auto swClusterInfoVec = proxy_->GetSwClusterInfo().get().swInfo;
    {
        std::lock_guard<std::mutex> lck(ara_software_update_mutex_);
        updateInfo_.swClusterInfoVec = swClusterInfoVec;
    }
    ara_software_update_cond_.notify_one();

    if (updateInfo_.swClusterInfoVec.empty()) {
        logger_.LogWarn() << "No SwClusters installed";
        return false;
    }

    for (auto desc : updateInfo_.swClusterInfoVec) {
        logger_.LogDebug() << "Cluster-" << ++index << "SwInfoName: " << desc.name;
        logger_.LogDebug() << "            "
                           << "Version: " << desc.version;
        logger_.LogDebug() << "            "
                           << "State "
                           << "TODO";
        logger_.LogDebug() << "            "
                           << "Size: " << desc.size;
    }

    return true;
}

bool DriverInterfaceSwc::RequestProgressInformation()
{
    const auto result = proxy_->GetSwProcessProgress().GetResult();

    if (!result.HasValue()) {
        logger_.LogError() << "Error in retrieving the process progress information";
        return false;
    }

    const auto processProgress = result.Value().progress;

    if (processProgress == 255) {
        logger_.LogInfo() << "No information available";
        return true;
    }

    logger_.LogInfo() << "Progress of campaign processing:" << processProgress;
    return true;
}

bool DriverInterfaceSwc::RequestTransferInformation()
{
    const auto result = proxy_->GetSwTransferToUCMMasterProgress().GetResult();

    if (!result.HasValue()) {
        logger_.LogError() << "Error in retrieving the transfer progress information";
        return false;
    }

    const auto transferProgress = result.Value().progress;

    if (transferProgress == 255) {
        logger_.LogInfo() << "No information available";
        return true;
    }

    logger_.LogInfo() << "Progress of campaign transferring:" << transferProgress;
    return true;
}

ara::vucm::proxy::VehicleDriverApplicationInterfaceProxy& DriverInterfaceSwc::GetAppProxy()
{
    return *proxy_;
}

bool DriverInterfaceSwc::GetApprovalRequired() const
{
    return updateInfo_.approvalRequired_;
}

void DriverInterfaceSwc::SetApprovalRequired(bool approvalRequired)
{
    updateInfo_.approvalRequired_ = approvalRequired;
}

bool DriverInterfaceSwc::IsCorrectCampaignState(const ara::vucm::CampaignStateType askedStatus) const
{
    if (updateInfo_.campaignState_ != askedStatus) {
        // logger_.LogError() << "Current status" << CampaignStateToString(updateInfo_.campaignState_)
        //                    << "incorrect; should be" << CampaignStateToString(askedStatus);
        return false;
    }
    return true;
}

void DriverInterfaceSwc::OnApprovalRequiredChanged()
{
    proxy_->ApprovalRequired.GetNewSamples(
        [this](auto sample) {
            logger_.LogInfo() << "ApprovalRequired transition notification :" << updateInfo_.approvalRequired_;

            {
                std::lock_guard<std::mutex> lck(ara_software_update_mutex_);
                updateInfo_.approvalRequired_ = *sample;
            }
            ara_software_update_cond_.notify_one();
        },
        1);
}

void DriverInterfaceSwc::OnCampaignStatusChanged()
{
    proxy_->CampaignState.GetNewSamples(
        [this](auto sample) {
            // const auto campaignStateString = CampaignStateToString(updateInfo_.campaignState_);
            // if (campaignStateString.size() > 0) {
            //     logger_.LogInfo() << "Campaign state transition notification :" << campaignStateString;
            // } else {
            //     logger_.LogError() << "Empty status field.";
            //     return;
            // }

            {
                std::lock_guard<std::mutex> lck(ara_software_update_mutex_);
                updateInfo_.campaignState_ = *sample;
            }
            ara_software_update_cond_.notify_one();
        },
        1);
}

void DriverInterfaceSwc::EstablishSubscriptions()
{
    // initial update
    {
        std::lock_guard<std::mutex> guard(ara_software_update_mutex_);
        updateInfo_.vehicleConditions_ = proxy_->VehicleConditionCollection.Get().get();
        updateInfo_.campaignState_ = proxy_->CampaignState.Get().get();
        updateInfo_.approvalRequired_ = proxy_->ApprovalRequired.Get().get();
        updateInfo_.approvalId_ = 0;
    }

    RequestSwPackageDescriptions();
    RequestSwClusterDescriptions();

    proxy_->ApprovalRequired.SetReceiveHandler([this]() {
        logger_.LogInfo() << "Approval Required Receive Handler";
        OnApprovalRequiredChanged();
    });

    proxy_->CampaignState.SetReceiveHandler([this]() {
        logger_.LogInfo() << "Campaign State Receive Handler";
        OnCampaignStatusChanged();
    });

    proxy_->VehicleConditionCollection.SetReceiveHandler([this] {
        logger_.LogInfo() << "Safety Conditions Receive Handler";
        const auto result = proxy_->VehicleConditionCollection.GetNewSamples([this](auto sample) {
            std::lock_guard<std::mutex> lck(ara_software_update_mutex_);
            updateInfo_.vehicleConditions_ = *sample;
        });

        if (!result) {
            logger_.LogError() << "Could not retrieve the new vehicle conditions";
        }
        ara::vucm::VehicleConditionCollectionType unsupportedSafetyConditions;
        ara::vucm::VehicleConditionCollectionType::const_iterator vehicleConditionsIt;

        for (vehicleConditionsIt = updateInfo_.vehicleConditions_.begin();
             vehicleConditionsIt != updateInfo_.vehicleConditions_.end();
             ++vehicleConditionsIt) {
            if (vehicleConditionsIt->state == ara::vucm::SafetyStateType::NotSupported) {
                unsupportedSafetyConditions.push_back(
                    updateInfo_.vehicleConditions_[vehicleConditionsIt - updateInfo_.vehicleConditions_.begin()]);
            }
        }

        if (!unsupportedSafetyConditions.empty()) {
            proxy_->ReportUnsupportedSafetyConditions(unsupportedSafetyConditions);
            logger_.LogInfo() << "Sent unsupported safety conditions!";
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

    proxy_->ApprovalRequired.SetSubscriptionStateChangeHandler([&](ara::com::SubscriptionState substate) {
        switch (substate) {
        case ara::com::SubscriptionState::kNotSubscribed: {
            logger_.LogInfo() << "Approval required field is not subscribed";
            break;
        }
        case ara::com::SubscriptionState::kSubscriptionPending: {
            logger_.LogInfo() << "Approval required field subscription pending...";
            break;
        }
        case ara::com::SubscriptionState::kSubscribed: {
            logger_.LogInfo() << "Approval required field subscribed!";
            break;
        }

        default:
            break;
        }
    });

    proxy_->VehicleConditionCollection.SetSubscriptionStateChangeHandler([&](ara::com::SubscriptionState substate) {
        switch (substate) {
        case ara::com::SubscriptionState::kNotSubscribed: {
            logger_.LogInfo() << "Vehicle conditions field is not subscribed";
            break;
        }
        case ara::com::SubscriptionState::kSubscriptionPending: {
            logger_.LogInfo() << "Vehicle conditions field subscription pending...";
            break;
        }
        case ara::com::SubscriptionState::kSubscribed: {
            logger_.LogInfo() << "Vehicle conditions field subscribed!";
            break;
        }

        default:
            break;
        }
    });

    proxy_->VehicleConditionCollection.Subscribe(1);
    proxy_->ApprovalRequired.Subscribe(1);
    proxy_->CampaignState.Subscribe(1);
}

