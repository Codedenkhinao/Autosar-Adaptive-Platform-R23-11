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

#include <chrono>
#include <thread>
#include <cassert>
#include <boost/algorithm/string.hpp>
#include <vector>
#include "ara/phm/phm.h"
#include <ara/log/logger.h>
#include "ara/phm/types.h"
#include "ara/phm/named_pipe.h"
#include "ara/phm/global_supervision_status.h"
#include "ara/phm/global_supervision_status_state_machine.h"

using namespace ara::phm::internal;

namespace ara
{
namespace phm
{

NamedPipe pipeObjectServer(serverFIFO);
NamedPipe pipeObjectClient(clientFIFO);
NamedPipe pipeObjectRecoveryServer(recoveryFIFO);
ara::core::Map<LocalSupervisionIdentifier, std::shared_ptr<LocalSupervision> > RecoveryAction::s_localSupervisions;
ara::core::Map<InterfaceType, LocalSupervisionStatusStateMachine> RecoveryAction::s_localSupervisionStates;
std::unique_ptr<GlobalSupervisionStatusStateMachine> RecoveryAction::s_globalSupervisionState;
InterfaceType supervisedEntityId_;

PHM::PHM()
{
    pipeObjectServer.NamedPipeOpen(serverFIFO, NamedPipe::Direction::READ);
    pipeObjectClient.NamedPipeOpen(clientFIFO, NamedPipe::Direction::WRITE);
    pipeObjectRecoveryServer.NamedPipeOpen(recoveryFIFO, NamedPipe::Direction::READ);
    pipeObjectRecoveryServer.NamedPipeOpen(recoveryFIFO, NamedPipe::Direction::WRITE);

    // This environment variable contains path of json file
    parser_.DoParse(std::getenv("PHM_CONFIGURATION"), logger_);

    ara::core::Vector<AliveSupervisionData> aliveSupervisionDataVector = parser_.GetAliveSupervisionData();
    for (auto& asData : aliveSupervisionDataVector) {
        recObj_->s_localSupervisions[asData.identifier_] = std::make_shared<AliveSupervision>(logger_,
            asData.referenceCycle_,
            asData.expectedIndications_,
            asData.maxMargin_,
            asData.minMargin_,
            asData.checkpoint_);
    }

    ara::core::Vector<DeadlineSupervisionData> deadlineSupervisionDataVector = parser_.GetDeadlineSupervisionData();
    for (auto& dsData : deadlineSupervisionDataVector) {
        recObj_->s_localSupervisions[dsData.identifier_] = std::make_shared<DeadlineSupervision>(
            logger_, dsData.maxTime_, dsData.minTime_, dsData.source_, dsData.target_);
    }

    ara::core::Vector<LogicalSupervisionData> logicalSupervisionDataVector = parser_.GetLogicalSupervisionData();
    for (auto& lsData : logicalSupervisionDataVector) {
        recObj_->s_localSupervisions[lsData.identifier_] = std::make_shared<LogicalSupervision>(
            logger_, lsData.initialCheckpoints_, lsData.finalCheckpoints_, lsData.transitions_);
    }

    // @uptrace{SWS_HM_00387}
    std::uint32_t supervisionCycle = parser_.GetSupervisionCycle();
    std::uint32_t expiredSupervisionTolerance = parser_.GetExpiredSupervisionTolerance();

    if (recObj_->s_globalSupervisionState == nullptr)
        recObj_->s_globalSupervisionState
            = std::make_unique<GlobalSupervisionStatusStateMachine>(supervisionCycle, expiredSupervisionTolerance);
}

void PHM::ReportCheckpoint(Checkpoint checkpointId) noexcept
{
    SupervisionCheckpoint suCheckpoint = SupervisionCheckpoint(supervisedEntityId_, prototypeId_, checkpointId);

    // Accessing parsed failedSupervisionTolerance parameter
    std::uint32_t tolerance;
    auto itr = parser_.GetLocalSupervisionTolerance().find(supervisedEntityId_);
    if (itr != parser_.GetLocalSupervisionTolerance().end())
        tolerance = itr->second;

    for (auto const& element : recObj_->s_localSupervisions) {
        if (element.second->NextCheckpointReached(suCheckpoint, pid_)) {
            auto success = recObj_->s_localSupervisionStates.insert(std::make_pair(
                supervisedEntityId_, LocalSupervisionStatusStateMachine(supervisedEntityId_, tolerance)));
            if (!success.second) {
                success.first->second.UpdateLocalSupervisionStatus(
                    element.first.supervisionType_, element.second->GetSupervisionStatus());
            }
        }
    }
}

void PHM::ReportHealthStatus(HealthStatus healthStatusId) noexcept
{
    logger_.LogInfo() << "  Received health status. "
                      << "Health channel:" << healthChannelId_ << " Prototype:" << prototypeId_
                      << " Health status:" << static_cast<int>(healthStatusId);
}

ara::core::Result<LocalSupervisionStatus> RecoveryAction::GetLocalSupervisionStatus(
    ara::phm::InterfaceType const& supervisedEntityID) const
{
    ara::core::Result<LocalSupervisionStatus> status = LocalSupervisionStatus::kOK;
    auto search = s_localSupervisionStates.find(supervisedEntityID);
    if (search != s_localSupervisionStates.end()) {
        status = (search->second).GetLocalSupervisionStatus();
    } else {
        status = LocalSupervisionStatus::kDeactivated;
    }
    return status;
}

ara::core::Result<GlobalSupervisionStatus> RecoveryAction::GetGlobalSupervisionStatus() const
{
    ara::core::Result<GlobalSupervisionStatus> status = GlobalSupervisionStatus::kDeactivated;

    std::uint32_t localStatusCounterOK = 0;
    std::uint32_t localStatusCounterDEACTIVATED = 0;
    std::uint32_t localStatusCounterFAILED = 0;
    std::uint32_t localStatusCounterEXPIRED = 0;

    for (auto const& element : s_localSupervisionStates) {
        ara::core::Result<LocalSupervisionStatus> localSupervisionStatus = GetLocalSupervisionStatus(element.first);

        LocalSupervisionStatus new_status = localSupervisionStatus.Value();
        switch (new_status) {
        case LocalSupervisionStatus::kDeactivated:
            localStatusCounterDEACTIVATED++;
            break;
        case LocalSupervisionStatus::kOK:
            localStatusCounterOK++;
            break;
        case LocalSupervisionStatus::kFailed:
            localStatusCounterFAILED++;
            break;
        case LocalSupervisionStatus::kExpired:
            localStatusCounterEXPIRED++;
            break;
        default:
            // undefined state, should never happen
            break;
        }
    }

    status
        = s_globalSupervisionState->UpdateGlobalSupervisionStatus(localStatusCounterFAILED, localStatusCounterEXPIRED);

    return status;
}

void PHM::ProcessCheckpoint(ProcessData checkpoint)
{
    Interface processMethodId = checkpoint.processMethodId;
    char* instance = checkpoint.data;
    std::string handler(checkpoint.data);
    pid_ = checkpoint.pid;
    Checkpoint checkpointId = checkpoint.checkpointId;
    ara::core::StringView str = ara::core::StringView(instance);
    logger_.LogInfo() << "Processing checkpoint from process:" << pid_;

    switch (processMethodId) {
    case registerHandler:
        hanObj_.RegisterHandler(handler);
        break;

    case offer:
        if (handler == "HandlerEnable")
            hanObj_.Offer();
        break;

    case responseStatus:
        hanObj_.SendMessageToPhm(handler);
        break;

    case stopOffer:
        if (handler == "HandlerDisable")
            hanObj_.StopOffer();
        break;

    case instanceSpecifierSE: {
        std::string se = {str.begin(), str.end()};
        std::vector<std::string> result;
        boost::split(result, se, boost::is_any_of("/"));
        assert(result.size());
        for (size_t i = 0; i < result.size(); i++) {
            if (i == (result.size() - 2)) {
                prototypeId_ = result[i];
            } else if (i == (result.size() - 1)) {
                supervisedEntityId_ = result[i];
            }
        }
    } break;

    case instanceSpecifierHC: {
        std::string hc = {str.begin(), str.end()};
        std::vector<std::string> result;
        boost::split(result, hc, boost::is_any_of("/"));
        assert(result.size());
        for (size_t i = 0; i < result.size(); i++) {
            if (i == (result.size() - 2)) {
                prototypeId_ = result[i];
            } else if (i == (result.size() - 1)) {
                healthChannelId_ = result[i];
            }
        }
    } break;

    case reportCheckpoint: {
        ReportCheckpoint(checkpointId);
    } break;

    case reportHealthStatus: {
        std::uint32_t healthStatusId = checkpointId;
        ReportHealthStatus(healthStatusId);
    } break;

    default:
        std::abort();
    }
}

void PHM::ReadCheckpoint()
{
    ProcessData data{};
    std::size_t bytesRead{pipeObjectServer.NamedPipeRead(&data, sizeof(data))};

    if (bytesRead > 0) {
        logger_.LogDebug() << "Received new checkpoint.";
        unhandledCheckpoints_.push(data);
    }
}

void PHM::RunLoopRoutine()
{
    ReadCheckpoint();

    if (unhandledCheckpoints_.empty()) {
        return;
    }

    ProcessCheckpoint(unhandledCheckpoints_.front());
    unhandledCheckpoints_.pop();

    ara::core::Result<GlobalSupervisionStatus> status = recObj_->GetGlobalSupervisionStatus();
    if (status == GlobalSupervisionStatus::kFailed || status == GlobalSupervisionStatus::kExpired) {
        if (hanObj_.GetHandlerEnableStatus() == true) {
            const std::string kRegHandler = "SupervisionFailed";
            pipeObjectRecoveryServer.NamedPipeWrite(static_cast<const void*>(kRegHandler.c_str()), kRegHandler.size());
            auto responseCheck = std::chrono::system_clock::now();
            while ((std::chrono::system_clock::now() - responseCheck) < std::chrono::seconds(hanObj_.GetKTimeout())) {
                if (hanObj_.GetResponseStatus() == "kSuccess") {
                    logger_.LogInfo() << "Response received from SM";
                    break;
                } else {
                    logger_.LogInfo() << "Response is not received from SM";
                    std::this_thread::sleep_for(std::chrono::seconds(4));
                    // TODO
                    // Implementation of Watchdog
                }
            }
        } else {
            logger_.LogInfo() << "Recovery Handler is not enabled";
        }
    }
}

}  // namespace phm
}  // namespace ara
