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

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include "ara/exec/internal/state_change_handler.h"
#include "ara/exec/internal/process.h"
#include "process_mock.h"

namespace test
{
using namespace ara::exec::internal;
using testing::Return;
using testing::ReturnRef;
using testing::NiceMock;
using testing::Contains;
using testing::Not;
using testing::Invoke;
using testing::Sequence;

class StateChangeHandlerTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        functionGroupHandler_.InitializeFunctionGroups({{testFGName, testStates}}, {});
    }

    ara::core::String testFGName{"TestFG"};
    ara::core::String stateA{"A"};
    ara::core::String stateB{"B"};
    ara::core::String stateC{"C"};
    std::vector<config::State> testStates{config::State{stateA}, config::State{stateB}, config::State{stateC}};
    FunctionGroupHandler functionGroupHandler_{};
    std::set<std::shared_ptr<ara::exec::internal::Process>> executedProcesses_{};
    ara::core::Vector<int> listOfSystemComponentPids_{};
    ProcessCommunicator processCommunicator_{executedProcesses_, listOfSystemComponentPids_};
};

// Tests a state change from Off to a state with five running processes.
TEST_F(StateChangeHandlerTest, SetCompleteStateWithoutDependencies)
{
    std::shared_ptr<ProcessMock> process1 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process2 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process3 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process4 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process5 = std::make_shared<NiceMock<ProcessMock>>();

    EXPECT_CALL(*process1, Start).WillOnce(Return(true));
    EXPECT_CALL(*process2, Start).WillOnce(Return(true));
    EXPECT_CALL(*process3, Start).WillOnce(Return(true));
    EXPECT_CALL(*process4, Start).WillOnce(Return(true));
    EXPECT_CALL(*process5, Start).WillOnce(Return(true));
    ON_CALL(*process1, GetName).WillByDefault(Return("process1"));
    ON_CALL(*process2, GetName).WillByDefault(Return("process2"));
    ON_CALL(*process3, GetName).WillByDefault(Return("process3"));
    ON_CALL(*process4, GetName).WillByDefault(Return("process4"));
    ON_CALL(*process5, GetName).WillByDefault(Return("process5"));
    Process::DependencyCollectionType emptyDependencies;
    ON_CALL(*process1, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));
    ON_CALL(*process2, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));
    ON_CALL(*process3, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));
    ON_CALL(*process4, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));
    ON_CALL(*process5, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));

    ON_CALL(*process1, GetState).WillByDefault(Return(ProcessState::kRunning));
    ON_CALL(*process2, GetState).WillByDefault(Return(ProcessState::kRunning));
    ON_CALL(*process3, GetState).WillByDefault(Return(ProcessState::kRunning));
    ON_CALL(*process4, GetState).WillByDefault(Return(ProcessState::kRunning));
    ON_CALL(*process5, GetState).WillByDefault(Return(ProcessState::kRunning));

    FunctionGroup& testFG = functionGroupHandler_.GetFunctionGroups().at(testFGName);
    testFG.AddProcess(stateA, process1);
    testFG.AddProcess(stateA, process2);
    testFG.AddProcess(stateA, process3);
    testFG.AddProcess(stateA, process4);
    testFG.AddProcess(stateA, process5);

    ASSERT_EQ(testFG.GetCurrentStateName(), "Off");

    StateChangeHandler stateChangeHandler(functionGroupHandler_, executedProcesses_, processCommunicator_);
    ProcessedSetStateRequest request = ProcessedSetStateRequest(testFGName, stateA);
    ASSERT_EQ(stateChangeHandler.SetCompleteState(request), StateClientImpl::SetStateResponse::Status::kSuccess);
    ASSERT_THAT(executedProcesses_, Contains(process1));
    ASSERT_THAT(executedProcesses_, Contains(process2));
    ASSERT_THAT(executedProcesses_, Contains(process3));
    ASSERT_THAT(executedProcesses_, Contains(process4));
    ASSERT_THAT(executedProcesses_, Contains(process5));
    ASSERT_EQ(testFG.GetCurrentStateName(), stateA);
}

// Tests a state change from Off to a state with two running processes.
// One process should be started when the other process runs.
TEST_F(StateChangeHandlerTest, SetCompleteStateRunningDependency)
{
    std::shared_ptr<ProcessMock> process1 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process2 = std::make_shared<NiceMock<ProcessMock>>();

    ON_CALL(*process1, GetName).WillByDefault(Return("process1"));
    ON_CALL(*process2, GetName).WillByDefault(Return("process2"));

    Process::DependencyCollectionType emptyDependencies;
    ON_CALL(*process1, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));
    Process::DependencyCollectionType runningDependency;
    runningDependency.insert({"process1", ProcessState::kRunning});
    ON_CALL(*process2, GetDependencies).WillByDefault(ReturnRef(runningDependency));

    Sequence startingSequence;
    EXPECT_CALL(*process1, Start).InSequence(startingSequence).WillOnce(Return(true));
    EXPECT_CALL(*process2, Start).InSequence(startingSequence).WillOnce(Return(true));

    ON_CALL(*process1, GetState).WillByDefault(Return(ProcessState::kRunning));
    ON_CALL(*process2, GetState).WillByDefault(Return(ProcessState::kRunning));

    FunctionGroup& testFG = functionGroupHandler_.GetFunctionGroups().at(testFGName);
    testFG.AddProcess(stateA, process1);
    testFG.AddProcess(stateA, process2);

    ASSERT_EQ(testFG.GetCurrentStateName(), "Off");

    StateChangeHandler stateChangeHandler(functionGroupHandler_, executedProcesses_, processCommunicator_);
    ProcessedSetStateRequest request = ProcessedSetStateRequest(testFGName, stateA);
    ASSERT_EQ(stateChangeHandler.SetCompleteState(request), StateClientImpl::SetStateResponse::Status::kSuccess);
    ASSERT_THAT(executedProcesses_, Contains(process1));
    ASSERT_THAT(executedProcesses_, Contains(process2));
    ASSERT_EQ(testFG.GetCurrentStateName(), stateA);
}

// Tests a state change from Off to a state with two processes.
// One process should be started when the other process terminated.
TEST_F(StateChangeHandlerTest, SetCompleteStateTerminatedDependency)
{
    std::shared_ptr<ProcessMock> process1 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process2 = std::make_shared<NiceMock<ProcessMock>>();

    ON_CALL(*process1, GetName).WillByDefault(Return("process1"));
    ON_CALL(*process2, GetName).WillByDefault(Return("process2"));

    Process::DependencyCollectionType emptyDependencies;
    ON_CALL(*process1, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));
    Process::DependencyCollectionType runningDependency;
    runningDependency.insert({"process1", ProcessState::kTerminated});
    ON_CALL(*process2, GetDependencies).WillByDefault(ReturnRef(runningDependency));

    Sequence startingSequence;
    EXPECT_CALL(*process1, Start).InSequence(startingSequence).WillOnce(Return(true));
    EXPECT_CALL(*process2, Start).InSequence(startingSequence).WillOnce(Return(true));

    EXPECT_CALL(*process1, GetState)
        .WillOnce(Return(ProcessState::kRunning))
        .WillRepeatedly(Return(ProcessState::kTerminated));
    ON_CALL(*process2, GetState).WillByDefault(Return(ProcessState::kRunning));

    FunctionGroup& testFG = functionGroupHandler_.GetFunctionGroups().at(testFGName);
    testFG.AddProcess(stateA, process1);
    testFG.AddProcess(stateA, process2);

    ASSERT_EQ(testFG.GetCurrentStateName(), "Off");

    StateChangeHandler stateChangeHandler(functionGroupHandler_, executedProcesses_, processCommunicator_);
    ProcessedSetStateRequest request = ProcessedSetStateRequest(testFGName, stateA);
    ASSERT_EQ(stateChangeHandler.SetCompleteState(request), StateClientImpl::SetStateResponse::Status::kSuccess);
    ASSERT_THAT(executedProcesses_, Not(Contains(process1)));
    ASSERT_THAT(executedProcesses_, Contains(process2));
    ASSERT_EQ(testFG.GetCurrentStateName(), stateA);
}

// Tests a state change from Off to a state with six processes, followed by the change to Off again.
// The processes have involved execution dependencies on each other and must be started in the correct order
// and terminated in reverse order.
TEST_F(StateChangeHandlerTest, SetCompleteStateComplexDependency)
{
    std::shared_ptr<ProcessMock> process1 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process2 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process3 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process4 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process5 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process6 = std::make_shared<NiceMock<ProcessMock>>();

    ON_CALL(*process1, GetName).WillByDefault(Return("process1"));
    ON_CALL(*process2, GetName).WillByDefault(Return("process2"));
    ON_CALL(*process3, GetName).WillByDefault(Return("process3"));
    ON_CALL(*process4, GetName).WillByDefault(Return("process4"));
    ON_CALL(*process5, GetName).WillByDefault(Return("process5"));
    ON_CALL(*process6, GetName).WillByDefault(Return("process6"));
    Process::DependencyCollectionType dependency1;
    Process::DependencyCollectionType dependency2;
    dependency2.insert({"process1", ProcessState::kRunning});
    Process::DependencyCollectionType dependency3;
    dependency3.insert({"process2", ProcessState::kRunning});
    Process::DependencyCollectionType dependency5;
    dependency5.insert({"process4", ProcessState::kRunning});
    Process::DependencyCollectionType dependency6;
    dependency6.insert({"process4", ProcessState::kRunning});
    dependency6.insert({"process5", ProcessState::kTerminated});
    ON_CALL(*process1, GetDependencies).WillByDefault(ReturnRef(dependency1));
    ON_CALL(*process2, GetDependencies).WillByDefault(ReturnRef(dependency2));
    ON_CALL(*process3, GetDependencies).WillByDefault(ReturnRef(dependency3));
    ON_CALL(*process4, GetDependencies).WillByDefault(ReturnRef(dependency2));
    ON_CALL(*process5, GetDependencies).WillByDefault(ReturnRef(dependency5));
    ON_CALL(*process6, GetDependencies).WillByDefault(ReturnRef(dependency6));

    ProcessState processState1 = ProcessState::kIdle;
    ProcessState processState2 = ProcessState::kIdle;
    ProcessState processState3 = ProcessState::kIdle;
    ProcessState processState4 = ProcessState::kIdle;
    ProcessState processState5 = ProcessState::kIdle;
    ProcessState processState6 = ProcessState::kIdle;

    ON_CALL(*process1, GetState).WillByDefault(Invoke([&processState1]() { return processState1; }));
    ON_CALL(*process2, GetState).WillByDefault(Invoke([&processState2]() { return processState2; }));
    ON_CALL(*process3, GetState).WillByDefault(Invoke([&processState3]() { return processState3; }));
    ON_CALL(*process4, GetState).WillByDefault(Invoke([&processState4]() { return processState4; }));
    EXPECT_CALL(*process5, GetState)
        .WillOnce(Return(ProcessState::kRunning))
        .WillRepeatedly(Return(ProcessState::kTerminated));
    ON_CALL(*process6, GetState).WillByDefault(Invoke([&processState6]() { return processState6; }));

    Sequence startingSequence123;
    Sequence startingSequence1456;
    EXPECT_CALL(*process1, Start)
        .InSequence(startingSequence123)
        .InSequence(startingSequence1456)
        .WillOnce(Invoke([&processState1]() {
            processState1 = ProcessState::kRunning;
            return true;
        }));
    EXPECT_CALL(*process2, Start).InSequence(startingSequence123).WillOnce(Invoke([&processState2]() {
        processState2 = ProcessState::kRunning;
        return true;
    }));
    EXPECT_CALL(*process3, Start).InSequence(startingSequence123).WillOnce(Invoke([&processState3]() {
        processState3 = ProcessState::kRunning;
        return true;
    }));
    EXPECT_CALL(*process4, Start).InSequence(startingSequence1456).WillOnce(Invoke([&processState4]() {
        processState4 = ProcessState::kRunning;
        return true;
    }));
    EXPECT_CALL(*process5, Start).InSequence(startingSequence1456).WillOnce(Invoke([&processState5]() {
        processState5 = ProcessState::kRunning;
        return true;
    }));
    EXPECT_CALL(*process6, Start).InSequence(startingSequence1456).WillOnce(Invoke([&processState6]() {
        processState6 = ProcessState::kRunning;
        return true;
    }));

    Sequence terminatingSequence321;
    Sequence terminatingSequence641;

    EXPECT_CALL(*process6, Term).InSequence(terminatingSequence641).WillOnce(Invoke([&processState6]() {
        processState6 = ProcessState::kTerminated;
        return true;
    }));
    EXPECT_CALL(*process4, Term).InSequence(terminatingSequence641).WillOnce(Invoke([&processState4]() {
        processState4 = ProcessState::kTerminated;
        return true;
    }));
    EXPECT_CALL(*process3, Term).InSequence(terminatingSequence321).WillOnce(Invoke([&processState3]() {
        processState3 = ProcessState::kTerminated;
        return true;
    }));
    EXPECT_CALL(*process2, Term).InSequence(terminatingSequence321).WillOnce(Invoke([&processState2]() {
        processState2 = ProcessState::kTerminated;
        return true;
    }));
    EXPECT_CALL(*process1, Term)
        .InSequence(terminatingSequence641)
        .InSequence(terminatingSequence321)
        .WillOnce(Invoke([&processState1]() {
            processState1 = ProcessState::kTerminated;
            return true;
        }));

    FunctionGroup& testFG = functionGroupHandler_.GetFunctionGroups().at(testFGName);
    testFG.AddProcess(stateA, process1);
    testFG.AddProcess(stateA, process2);
    testFG.AddProcess(stateA, process3);
    testFG.AddProcess(stateA, process4);
    testFG.AddProcess(stateA, process5);
    testFG.AddProcess(stateA, process6);

    ASSERT_EQ(testFG.GetCurrentStateName(), "Off");

    StateChangeHandler stateChangeHandler(functionGroupHandler_, executedProcesses_, processCommunicator_);
    ProcessedSetStateRequest request = ProcessedSetStateRequest(testFGName, stateA);
    ASSERT_EQ(stateChangeHandler.SetCompleteState(request), StateClientImpl::SetStateResponse::Status::kSuccess);
    ASSERT_THAT(executedProcesses_, Contains(process1));
    ASSERT_THAT(executedProcesses_, Contains(process2));
    ASSERT_THAT(executedProcesses_, Contains(process3));
    ASSERT_THAT(executedProcesses_, Contains(process4));
    ASSERT_THAT(executedProcesses_, Not(Contains(process5)));
    ASSERT_THAT(executedProcesses_, Contains(process6));
    ASSERT_EQ(testFG.GetCurrentStateName(), stateA);

    ProcessedSetStateRequest request2 = ProcessedSetStateRequest(testFGName, stateB);
    ASSERT_EQ(stateChangeHandler.SetCompleteState(request2), StateClientImpl::SetStateResponse::Status::kSuccess);
    ASSERT_THAT(executedProcesses_, Not(Contains(process1)));
    ASSERT_THAT(executedProcesses_, Not(Contains(process2)));
    ASSERT_THAT(executedProcesses_, Not(Contains(process3)));
    ASSERT_THAT(executedProcesses_, Not(Contains(process4)));
    ASSERT_THAT(executedProcesses_, Not(Contains(process5)));
    ASSERT_THAT(executedProcesses_, Not(Contains(process6)));
    ASSERT_EQ(testFG.GetCurrentStateName(), stateB);
}

// Tests that a state change fails if a process violates its enter timeout.
TEST_F(StateChangeHandlerTest, EnterTimeoutSingleProcess)
{
    std::shared_ptr<ProcessMock> process = std::make_shared<NiceMock<ProcessMock>>();

    ProcessState processState = ProcessState::kIdle;
    EXPECT_CALL(*process, Start).WillOnce(Invoke([&processState]() {
        processState = ProcessState::kStarting;
        return true;
    }));
    EXPECT_CALL(*process, Kill).WillOnce(Invoke([&processState]() {
        processState = ProcessState::kTerminated;
        return true;
    }));
    ON_CALL(*process, GetState).WillByDefault(Invoke([&processState]() { return processState; }));

    ON_CALL(*process, GetName).WillByDefault(Return("process"));
    Process::DependencyCollectionType emptyDependencies;
    ON_CALL(*process, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));
    ON_CALL(*process, IsEnterTimeoutOver).WillByDefault(Return(true));

    FunctionGroup& testFG = functionGroupHandler_.GetFunctionGroups().at(testFGName);
    testFG.AddProcess(stateA, process);

    ASSERT_EQ(testFG.GetCurrentStateName(), "Off");

    StateChangeHandler stateChangeHandler(functionGroupHandler_, executedProcesses_, processCommunicator_);
    ProcessedSetStateRequest request = ProcessedSetStateRequest(testFGName, stateA);
    ASSERT_EQ(stateChangeHandler.SetCompleteState(request), StateClientImpl::SetStateResponse::Status::kFailed);
    ASSERT_THAT(executedProcesses_, Not(Contains(process)));
    ASSERT_EQ(testFG.GetCurrentStateName(), "Undefined");
}

// Tests that a state change fails if a process violates its enter timeout, even if other processes start successfully.
TEST_F(StateChangeHandlerTest, EnterTimeoutMultipleProcesses)
{
    std::shared_ptr<ProcessMock> process1 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process2 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process3 = std::make_shared<NiceMock<ProcessMock>>();

    ProcessState process2State = ProcessState::kIdle;
    EXPECT_CALL(*process2, Start).WillOnce(Invoke([&process2State]() {
        process2State = ProcessState::kStarting;
        return true;
    }));
    EXPECT_CALL(*process2, Kill).WillOnce(Invoke([&process2State]() {
        process2State = ProcessState::kTerminated;
        return true;
    }));
    ON_CALL(*process1, Start).WillByDefault(Return(true));
    ON_CALL(*process3, Start).WillByDefault(Return(true));

    ON_CALL(*process2, GetState).WillByDefault(Invoke([&process2State]() { return process2State; }));
    ON_CALL(*process1, GetState).WillByDefault(Return(ProcessState::kRunning));
    ON_CALL(*process3, GetState).WillByDefault(Return(ProcessState::kRunning));

    ON_CALL(*process2, GetName).WillByDefault(Return("process2"));
    ON_CALL(*process1, GetName).WillByDefault(Return("process1"));
    ON_CALL(*process3, GetName).WillByDefault(Return("process3"));
    Process::DependencyCollectionType emptyDependencies;
    ON_CALL(*process2, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));
    ON_CALL(*process1, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));
    ON_CALL(*process3, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));

    ON_CALL(*process2, IsEnterTimeoutOver).WillByDefault(Return(true));

    FunctionGroup& testFG = functionGroupHandler_.GetFunctionGroups().at(testFGName);
    testFG.AddProcess(stateA, process2);
    testFG.AddProcess(stateA, process1);
    testFG.AddProcess(stateA, process3);

    ASSERT_EQ(testFG.GetCurrentStateName(), "Off");

    StateChangeHandler stateChangeHandler(functionGroupHandler_, executedProcesses_, processCommunicator_);
    ProcessedSetStateRequest request = ProcessedSetStateRequest(testFGName, stateA);
    ASSERT_EQ(stateChangeHandler.SetCompleteState(request), StateClientImpl::SetStateResponse::Status::kFailed);
    ASSERT_THAT(executedProcesses_, Not(Contains(process2)));
    ASSERT_EQ(testFG.GetCurrentStateName(), "Undefined");
}

// Tests that a state change succeeds by killing a process that violated its exit timeout.
TEST_F(StateChangeHandlerTest, ExitTimeoutSingleProcess)
{
    std::shared_ptr<ProcessMock> process1 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process2 = std::make_shared<NiceMock<ProcessMock>>();

    ProcessState process1State = ProcessState::kIdle;
    EXPECT_CALL(*process1, Start).WillOnce(Invoke([&process1State]() {
        process1State = ProcessState::kRunning;
        return true;
    }));
    EXPECT_CALL(*process1, Term).WillOnce(Invoke([&process1State]() {
        process1State = ProcessState::kRunning;
        return true;
    }));
    EXPECT_CALL(*process1, Kill).WillOnce(Invoke([&process1State]() {
        process1State = ProcessState::kTerminated;
        return true;
    }));
    ON_CALL(*process2, Start).WillByDefault(Return(true));

    ON_CALL(*process1, GetState).WillByDefault(Invoke([&process1State]() { return process1State; }));
    ON_CALL(*process2, GetState).WillByDefault(Return(ProcessState::kRunning));

    ON_CALL(*process1, GetName).WillByDefault(Return("process1"));
    ON_CALL(*process2, GetName).WillByDefault(Return("process2"));
    Process::DependencyCollectionType emptyDependencies;
    ON_CALL(*process1, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));
    ON_CALL(*process2, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));

    ON_CALL(*process1, IsExitTimeoutOver).WillByDefault(Return(true));

    FunctionGroup& testFG = functionGroupHandler_.GetFunctionGroups().at(testFGName);
    testFG.AddProcess(stateA, process1);
    testFG.AddProcess(stateB, process2);

    ASSERT_EQ(testFG.GetCurrentStateName(), "Off");

    StateChangeHandler stateChangeHandler(functionGroupHandler_, executedProcesses_, processCommunicator_);
    ProcessedSetStateRequest request = ProcessedSetStateRequest(testFGName, stateA);
    ASSERT_EQ(stateChangeHandler.SetCompleteState(request), StateClientImpl::SetStateResponse::Status::kSuccess);
    ASSERT_THAT(executedProcesses_, Contains(process1));
    ASSERT_THAT(executedProcesses_, Not(Contains(process2)));
    ASSERT_EQ(testFG.GetCurrentStateName(), stateA);

    ProcessedSetStateRequest request2 = ProcessedSetStateRequest(testFGName, stateB);
    ASSERT_EQ(stateChangeHandler.SetCompleteState(request2), StateClientImpl::SetStateResponse::Status::kSuccess);

    ASSERT_THAT(executedProcesses_, Not(Contains(process1)));
    ASSERT_THAT(executedProcesses_, Contains(process2));
    ASSERT_EQ(testFG.GetCurrentStateName(), stateB);
}

// Tests switching a FunctionGroup from Off through multiple states.
TEST_F(StateChangeHandlerTest, SetCompleteStateMultipleStates)
{
    std::shared_ptr<ProcessMock> process1 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process2 = std::make_shared<NiceMock<ProcessMock>>();
    std::shared_ptr<ProcessMock> process3 = std::make_shared<NiceMock<ProcessMock>>();

    ON_CALL(*process1, GetName).WillByDefault(Return("process1"));
    ON_CALL(*process2, GetName).WillByDefault(Return("process2"));
    ON_CALL(*process3, GetName).WillByDefault(Return("process3"));

    Process::DependencyCollectionType emptyDependencies;
    ON_CALL(*process1, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));
    ON_CALL(*process2, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));
    ON_CALL(*process3, GetDependencies).WillByDefault(ReturnRef(emptyDependencies));

    ProcessState processState1 = ProcessState::kIdle;
    ProcessState processState2 = ProcessState::kIdle;
    ProcessState processState3 = ProcessState::kIdle;

    ON_CALL(*process1, GetState).WillByDefault(Invoke([&processState1]() { return processState1; }));
    ON_CALL(*process2, GetState).WillByDefault(Invoke([&processState2]() { return processState2; }));
    ON_CALL(*process3, GetState).WillByDefault(Invoke([&processState3]() { return processState3; }));

    ON_CALL(*process1, Start).WillByDefault(Invoke([&processState1]() {
        processState1 = ProcessState::kRunning;
        return true;
    }));
    ON_CALL(*process2, Start).WillByDefault(Invoke([&processState2]() {
        processState2 = ProcessState::kRunning;
        return true;
    }));
    ON_CALL(*process3, Start).WillByDefault(Invoke([&processState3]() {
        processState3 = ProcessState::kRunning;
        return true;
    }));

    ON_CALL(*process3, Term).WillByDefault(Invoke([&processState3]() {
        processState3 = ProcessState::kTerminated;
        return true;
    }));
    ON_CALL(*process2, Term).WillByDefault(Invoke([&processState2]() {
        processState2 = ProcessState::kTerminated;
        return true;
    }));
    ON_CALL(*process1, Term).WillByDefault(Invoke([&processState1]() {
        processState1 = ProcessState::kTerminated;
        return true;
    }));

    FunctionGroup& testFG = functionGroupHandler_.GetFunctionGroups().at(testFGName);
    testFG.AddProcess(stateA, process1);
    testFG.AddProcess(stateA, process2);
    testFG.AddProcess(stateB, process1);
    testFG.AddProcess(stateB, process3);
    testFG.AddProcess(stateC, process2);
    testFG.AddProcess(stateC, process3);

    ASSERT_EQ(testFG.GetCurrentStateName(), "Off");

    StateChangeHandler stateChangeHandler(functionGroupHandler_, executedProcesses_, processCommunicator_);
    ProcessedSetStateRequest request = ProcessedSetStateRequest(testFGName, stateA);
    ASSERT_EQ(stateChangeHandler.SetCompleteState(request), StateClientImpl::SetStateResponse::Status::kSuccess);
    ASSERT_THAT(executedProcesses_, Contains(process1));
    ASSERT_THAT(executedProcesses_, Contains(process2));
    ASSERT_THAT(executedProcesses_, Not(Contains(process3)));
    ASSERT_EQ(testFG.GetCurrentStateName(), stateA);

    ProcessedSetStateRequest request2 = ProcessedSetStateRequest(testFGName, stateB);
    ASSERT_EQ(stateChangeHandler.SetCompleteState(request2), StateClientImpl::SetStateResponse::Status::kSuccess);
    ASSERT_THAT(executedProcesses_, Contains(process1));
    ASSERT_THAT(executedProcesses_, Not(Contains(process2)));
    ASSERT_THAT(executedProcesses_, Contains(process3));
    ASSERT_EQ(testFG.GetCurrentStateName(), stateB);

    ProcessedSetStateRequest request3 = ProcessedSetStateRequest(testFGName, stateC);
    ASSERT_EQ(stateChangeHandler.SetCompleteState(request3), StateClientImpl::SetStateResponse::Status::kSuccess);
    ASSERT_THAT(executedProcesses_, Not(Contains(process1)));
    ASSERT_THAT(executedProcesses_, Contains(process2));
    ASSERT_THAT(executedProcesses_, Contains(process3));
    ASSERT_EQ(testFG.GetCurrentStateName(), stateC);
}

}  // namespace test
