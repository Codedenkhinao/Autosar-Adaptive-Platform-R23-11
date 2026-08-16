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

#include "system_call_mocking.h"
#include "ara/exec/execution_client.h"
#include "ara/exec/state_client.h"
#include "boost/interprocess/ipc/message_queue.hpp"
#include <chrono>
#include <sys/types.h>
#include <cstdlib>
#include <thread>

using namespace boost::interprocess;
using namespace ara::core;
using namespace ara::exec;

namespace
{

constexpr int kMaxMessageCount = 50;
constexpr int kMaxMessageSize = 100;
constexpr int kPriority = 0;
constexpr std::chrono::milliseconds kMachineStateDrivingDuration(300);
// Lifespan has to be lower than the duration of the driving state.
constexpr std::chrono::milliseconds kSelfTerminatingProcessLifespan(200);

inline String createMessageQueueName(pid_t pid)
{
    return std::to_string(pid) + "Queue";
}

void removeMessageQueue(pid_t pid)
{
    const String name = createMessageQueueName(pid);
    message_queue::remove(name.c_str());
}

void writeToTestProcess(const String& s)
{
    const String queueName = "executionDependencyTest";
    try {
        message_queue mq(open_or_create, queueName.c_str(), kMaxMessageCount, kMaxMessageSize);
        mq.send(s.data(), s.size(), kPriority);
    } catch (const interprocess_exception& ex) {
        message_queue::remove(queueName.c_str());
    }
}

void orderProcessToTerminate(pid_t pid)
{
    const String queueName = createMessageQueueName(pid);
    try {
        message_queue mq(open_or_create, queueName.c_str(), kMaxMessageCount, sizeof(pid_t));
        mq.send(&pid, sizeof(pid_t), kPriority);
    } catch (const interprocess_exception& ex) {
        message_queue::remove(queueName.c_str());
    }
}

bool processShouldTerminate(pid_t pid)
{
    const String queueName = createMessageQueueName(pid);
    pid_t pidReceived;
    bool receivedAMessage = false;

    try {
        message_queue mq(open_or_create, queueName.c_str(), kMaxMessageCount, sizeof(pid_t));
        unsigned int priority;
        message_queue::size_type recvd_size;
        receivedAMessage = mq.try_receive(&pidReceived, sizeof(pid_t), recvd_size, priority);
    } catch (const interprocess_exception& ex) {
        message_queue::remove(queueName.c_str());
    }

    if (receivedAMessage && pidReceived == pid) {
        message_queue::remove(queueName.c_str());
        return true;
    }

    return false;
}

void setState(StateClient& stateClient, StringView functionGroup, StringView state)
{
    stateClient.SetState(ara::exec::FunctionGroupState(functionGroup, state));
}

void changeMachineStates()
{
    StateClient stateClient([](const ara::exec::ExecutionErrorEvent&) {});
    Future<void> getMachineStateFuture = stateClient.GetInitialMachineStateTransitionResult();
    while (!getMachineStateFuture.GetResult().HasValue()) {
        getMachineStateFuture = stateClient.GetInitialMachineStateTransitionResult();
    }
    setState(stateClient, "MachineFG", "Driving");
    std::this_thread::sleep_for(std::chrono::milliseconds(kMachineStateDrivingDuration));
    setState(stateClient, "MachineFG", "Shutdown");
}

void mockStateClient()
{
    removeMessageQueue(getpid());
    ExecutionClient client;
    client.ReportExecutionState(ExecutionState::kRunning);
    changeMachineStates();

    while (!processShouldTerminate(getpid())) {
        constexpr std::chrono::milliseconds kSleepStep(10);
        std::this_thread::sleep_for(kSleepStep);
    }
}

void mockSelfTerminatingProcess(const String& processName, const String& reportingBehavior)
{
    String processStartedMessage = processName + " started";
    writeToTestProcess(processStartedMessage);

    removeMessageQueue(getpid());

    if (reportingBehavior == "reporting") {
        ExecutionClient client;
        client.ReportExecutionState(ExecutionState::kRunning);
    }

    constexpr std::chrono::milliseconds kSleepStep(200);
    std::this_thread::sleep_for(std::chrono::milliseconds(kSleepStep));

    String processTerminatedMessage = processName + " terminated";
    writeToTestProcess(processTerminatedMessage);
}

void mockProcess(const String& processName, const String& reportingBehavior)
{
    String processStartedMessage = processName + " started";
    writeToTestProcess(processStartedMessage);
    removeMessageQueue(getpid());

    if (reportingBehavior == "reporting") {
        ExecutionClient client;
        client.ReportExecutionState(ExecutionState::kRunning);
    }

    while (!processShouldTerminate(getpid())) {
        constexpr std::chrono::milliseconds kSleepStep(10);
        std::this_thread::sleep_for(kSleepStep);
    }

    String processTerminatedMessage = processName + " terminated";
    writeToTestProcess(processTerminatedMessage);
}

String getProcessName(const String& path)
{
    const size_t processNameIndex = path.find_last_of('/') + 1;
    return path.substr(processNameIndex, path.length() - processNameIndex);
}

}  // namespace

// this is called by EM to start an execution client
// note: this is NOT executed on the process of the test
int mockedExecv(const char* path, char* const argv[])
{
    const String reportingBehavior(argv[1]);

    const String completePath(path);
    const String processName = getProcessName(completePath);

    if (processName == "test-state-player") {
        mockStateClient();
    } else if (processName == "test-process-e") {
        mockSelfTerminatingProcess(processName, reportingBehavior);
    } else {
        mockProcess(processName, reportingBehavior);
    }
    std::quick_exit(EXIT_SUCCESS);
}

// this is called by EM to terminate an execution client
// note: this is executed on the process of the test
int mockedKill(pid_t pid, int sig)
{
    static_cast<void>(sig);
    orderProcessToTerminate(pid);
    return 0;
}
