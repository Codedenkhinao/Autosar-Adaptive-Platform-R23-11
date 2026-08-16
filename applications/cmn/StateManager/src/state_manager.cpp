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

#include "state_manager.h"
#include "config/calibration_data.h"
#include "constants.h"
#include "config/machine_manifest.h"
#include "ara/log/logger.h"
#include "ara/com/instance_identifier.h"

namespace apd
{
namespace sm
{

namespace
{

ara::log::Logger& Log() noexcept
{
    static ara::log::Logger& logger = ara::log::CreateLogger("SM", "State Manager");
    return logger;
}

}  // namespace

StateManager::StateManager()
    : stateRequestBuffer_(std::make_shared<StateRequestBuffer>())
    , errorHandler_(stateRequestBuffer_)
    , emFacade_(errorHandler_)
    , startupStrategy_(std::make_unique<APDStartupStrategy>())
    , stateRequestProcessor_(nullptr)
    , updateHandler_(std::make_shared<UpdateHandler>(stateRequestBuffer_, emFacade_))
{
    Log().LogInfo() << "Initializing State Manager application.";

    stateRequestProcessor_ = std::make_shared<StateRequestProcessor>(
        emFacade_, stateRequestBuffer_, updateHandler_, listOfGroupsAndStates_);
    updateHandler_->AddStateRequestProcessor(stateRequestProcessor_);

    InitializeServiceInterfaces();

    config::MachineManifest man(kMachineManifestPath);
    listOfGroupsAndStates_ = std::move(man.GetAllGroupsAndStates());

    DeactivateFunctionGroupsFromCalibrationData();

    Log().LogInfo() << "Initialization finished.";
}

void StateManager::Start()
{
    startupStrategy_->Start(emFacade_);
}

bool StateManager::InitializeServiceInterfaces()
{
    ara::com::InstanceIdentifierContainer URinstanceIDs = ara::com::runtime::ResolveInstanceIDs(URportSpecifier);
    ara::com::InstanceIdentifierContainer TIinstanceIDs = ara::com::runtime::ResolveInstanceIDs(TIportSpecifier);
    ara::com::InstanceIdentifierContainer TOinstanceIDs = ara::com::runtime::ResolveInstanceIDs(TOportSpecifier);
    ara::com::InstanceIdentifierContainer RSinstanceIDs = ara::com::runtime::ResolveInstanceIDs(RSportSpecifier);

    if (URinstanceIDs.empty() || TIinstanceIDs.empty() || TOinstanceIDs.empty() || RSinstanceIDs.empty()) {
        Log().LogError()
            << "At least one InstanceIdentifiers not resolved from provided InstanceSpecifier -- Init failed";
        return false;
    }

    // Create services
    UpdateRequestService_ = std::make_unique<UpdateRequestService>(URinstanceIDs[0], updateHandler_);
    TriggerInService_ = std::make_unique<TriggerInService>(TIinstanceIDs[0], stateRequestBuffer_);
    TriggerOutService_ = std::make_shared<TriggerOutService>(TOinstanceIDs[0]);
    diagnosticRoutine_ = std::make_shared<DiagnosticRoutineService>(RSinstanceIDs[0], stateRequestBuffer_);

    if (!UpdateRequestService_) {
        Log().LogError() << "Failed to connect to the Update Request ServiceInterface -- Init failed";
        return false;
    }

    if (!TriggerInService_) {
        Log().LogError() << "Failed to connect to the Trigger In ServiceInterface -- Init failed";
        return false;
    }

    if (!TriggerOutService_) {
        Log().LogError() << "Failed to connect to the Trigger Out ServiceInterface -- Init failed";
        return false;
    }

    Log().LogInfo() << "StateManagementApp::Run() -- start OfferService()";
    UpdateRequestService_->OfferService();
    TriggerInService_->InitializeService();
    TriggerOutService_->InitializeService();
    diagnosticRoutine_->OfferService();

    emFacade_.EnableDiagnosticRoutineService(diagnosticRoutine_);
    emFacade_.EnableTriggerOutService(TriggerOutService_);
    return true;
}

void StateManager::Run()
{
    stateRequestProcessor_->ProcessStateRequest();
    errorHandler_.CheckForRecoveryActions();
}

void StateManager::DeactivateFunctionGroupsFromCalibrationData()
{
    config::CalibrationData calibrationData = config::CalibrationData(kCalibrationDataPath);
    ara::core::Vector<ara::core::String> fGsToDeactivate = calibrationData.GetDeactivatedFunctionGroups();
    for (ara::core::String fGToDeactivate : fGsToDeactivate) {
        auto it = std::find_if(listOfGroupsAndStates_.begin(),
            listOfGroupsAndStates_.end(),
            [&fGToDeactivate](const apd::sm::internal::GroupsAndStates& functionGroup) {
                return fGToDeactivate == functionGroup.GetGroup();
            });
        if (it != std::end(listOfGroupsAndStates_)) {
            Log().LogInfo() << "Deactivating the FunctionGroup" << fGToDeactivate
                            << "because of the given calibration data.";
            it->Deactivate();
        }
    }
}

}  // namespace sm
}  // namespace apd
