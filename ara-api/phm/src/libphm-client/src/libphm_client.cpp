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

#include "ara/phm/phm.h"
#include "ara/phm/named_pipe.h"
#include "ara/phm/recovery_action.h"
#include "ara/phm/handler.h"

using namespace ara::phm::internal;

namespace ara
{
namespace phm
{

NamedPipe pipeObjectServer(serverFIFO);
NamedPipe pipeObjectClient(clientFIFO);
ProcessId pid = getpid();

PHM::PHM()
{
    pipeObjectServer.NamedPipeOpen(serverFIFO, NamedPipe::Direction::WRITE);
    pipeObjectClient.NamedPipeOpen(clientFIFO, NamedPipe::Direction::READ);
}

void PHM::SupervisedEntityInstance(const ara::core::InstanceSpecifier& instance)
{
    ara::core::StringView str = instance.ToString();
    PHM::ProcessData buff;
    buff.processMethodId = PHM::instanceSpecifierSE;
    str.copy(buff.data, str.size());
    buff.data[str.size()] = '\0';
    pipeObjectServer.NamedPipeWrite(static_cast<void*>(&buff), sizeof(buff));
}

void PHM::HealthChannelInstance(ara::core::InstanceSpecifier const& instance)
{
    ara::core::StringView str = instance.ToString();
    PHM::ProcessData buff;
    buff.processMethodId = PHM::instanceSpecifierHC;
    str.copy(buff.data, str.size());
    buff.data[str.size()] = '\0';
    pipeObjectServer.NamedPipeWrite(static_cast<void*>(&buff), sizeof(buff));
}

void PHM::ReportCheckpoint(Checkpoint checkpointId) noexcept
{
    PHM::ProcessData buff[] = {PHM::reportCheckpoint, "", pid, checkpointId};
    pipeObjectServer.NamedPipeWrite(static_cast<void*>(buff), sizeof(buff));
}

void PHM::ReportHealthStatus(HealthStatus healthStatusId) noexcept
{
    PHM::ProcessData buff[] = {PHM::reportHealthStatus, "", pid, healthStatusId};
    pipeObjectServer.NamedPipeWrite(static_cast<void*>(buff), sizeof(buff));
}

void Handler::RegisterHandler(const std::string& rHandler)
{
    PHM::ProcessData buff;
    buff.processMethodId = PHM::registerHandler;
    rHandler.copy(buff.data, rHandler.size() + 1);
    pipeObjectServer.NamedPipeOpen(serverFIFO, NamedPipe::Direction::WRITE);
    pipeObjectServer.NamedPipeWrite(static_cast<void*>(&buff), sizeof(buff));
}

ara::core::Result<void> Handler::Offer()
{
    PHM::ProcessData buff = {PHM::offer, "HandlerEnable", 0, 0};

    // Handler_Enable or Handler_Disable
    pipeObjectServer.NamedPipeWrite(static_cast<void*>(&buff), sizeof(buff));
    return ara::core::Result<void>::FromValue();
}

void Handler::StopOffer()
{
    PHM::ProcessData buff = {PHM::stopOffer, "HandlerDisable", 0, 0};
    pipeObjectServer.NamedPipeWrite(static_cast<void*>(&buff), sizeof(buff));
}

void Handler::SendMessageToPhm(const std::string& responseStatus)
{
    PHM::ProcessData buff;
    buff.processMethodId = PHM::responseStatus;
    responseStatus.copy(buff.data, responseStatus.size());
    buff.data[responseStatus.size()] = '\0';
    pipeObjectServer.NamedPipeOpen(serverFIFO, NamedPipe::Direction::WRITE);
    pipeObjectServer.NamedPipeWrite(static_cast<void*>(&buff), sizeof(buff));
}

}  // namespace phm
}  // namespace ara
