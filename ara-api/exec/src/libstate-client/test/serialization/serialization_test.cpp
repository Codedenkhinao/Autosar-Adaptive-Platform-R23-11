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

/**
 * @file
 */

#include "ara/exec/internal/serialization.h"
#include <gtest/gtest.h>

#include "ara/exec/function_group_state.h"

using namespace ara::exec::internal;

TEST(ExecStateClientSerialization, GetExecutionErrorRequest)
{
    ara::core::String packedData;
    StateClientImpl::GetExecutionErrorRequest orgRequest{"Group1", "State1"};

    PackGetExecutionErrorRequest(orgRequest, packedData);

    StateClientImpl::GetExecutionErrorRequest unpackedRequest;
    UnpackGetExecutionErrorRequest(packedData, unpackedRequest);

    EXPECT_EQ(orgRequest.functionGroupName, unpackedRequest.functionGroupName);
    EXPECT_EQ(orgRequest.functionGroupStateName, unpackedRequest.functionGroupStateName);
}

TEST(ExecStateClientSerialization, GetExecutionErrorRequest_Empty)
{
    ara::core::String packedData;

    StateClientImpl::GetExecutionErrorRequest orgRequest{"", ""};
    PackGetExecutionErrorRequest(orgRequest, packedData);

    StateClientImpl::GetExecutionErrorRequest unpackedRequest;
    UnpackGetExecutionErrorRequest(packedData, unpackedRequest);

    EXPECT_EQ(orgRequest.functionGroupName, unpackedRequest.functionGroupName);
    EXPECT_EQ(orgRequest.functionGroupStateName, unpackedRequest.functionGroupStateName);
}

TEST(ExecStateClientSerialization, GetExecutionErrorRequestCopy)
{
    ara::core::String orgGroup = "Group1";
    ara::core::String orgState = "State1";
    StateClientImpl::GetExecutionErrorRequest request{orgGroup, orgState};

    ara::core::String packedData;
    PackGetExecutionErrorRequest(request, packedData);

    // set request data to something different to verify that copies of the data are made
    request = StateClientImpl::GetExecutionErrorRequest{"wrong Group", "wrong State"};
    static_cast<void>(request);  // to use request, so that no cpp check fails
    // although the new request value is never used, this test wants to verify that this is actually
    // the case, that is why this has to be set here and the cpp check failure has to be prevented

    StateClientImpl::GetExecutionErrorRequest unpackedRequest;
    UnpackGetExecutionErrorRequest(packedData, unpackedRequest);
    // set packed data to something different to verify that copies of the data are made
    packedData = "";

    EXPECT_EQ(orgGroup, unpackedRequest.functionGroupName);
    EXPECT_EQ(orgState, unpackedRequest.functionGroupStateName);
}

TEST(ExecStateClientSerialization, SerializeSetStateRequestFromFunctionGroupState)
{
    ara::core::String packedData;
    const std::chrono::time_point<std::chrono::steady_clock> responseTimeout(std::chrono::milliseconds(945315733));

    ara::core::String groupIdentifier = "/path/to/custom/group";
    ara::core::String stateIdentifier = "someRandomState";

    ara::exec::FunctionGroupState state{groupIdentifier, stateIdentifier};

    PackSetStateRequest(state, responseTimeout, packedData);

    StateClientImpl::SetStateRequest unpackedRequest;
    UnpackSetStateRequest(packedData, unpackedRequest);

    EXPECT_STREQ(groupIdentifier.c_str(), unpackedRequest.change.functionGroupName.c_str());
    EXPECT_STREQ(stateIdentifier.c_str(), unpackedRequest.change.newStateName.c_str());
}

TEST(ExecStateClientSerialization, UnpackStateRequest)
{
    const std::chrono::time_point<std::chrono::steady_clock> responseTimeout(std::chrono::milliseconds(945315733));

    StateClientImpl::SetStateRequest expectedRequest{{"Group1", "Group1-State1"}, responseTimeout};
    std::ostringstream os;
    os << expectedRequest.change.functionGroupName << static_cast<char>(3) << expectedRequest.change.newStateName
       << static_cast<char>(3)
       << (std::chrono::duration_cast<std::chrono::milliseconds>(responseTimeout.time_since_epoch())).count();
    ara::core::String requestString = os.str();

    StateClientImpl::SetStateRequest unpackedRequest;
    UnpackSetStateRequest(requestString, unpackedRequest);

    EXPECT_STREQ(expectedRequest.change.functionGroupName.c_str(), unpackedRequest.change.functionGroupName.c_str());
    EXPECT_STREQ(expectedRequest.change.newStateName.c_str(), unpackedRequest.change.newStateName.c_str());

    EXPECT_EQ(expectedRequest.responseTimeout, unpackedRequest.responseTimeout);
}

TEST(ExecStateClientSerialization, SetStateResponse_One)
{
    ara::core::String packedData;

    StateClientImpl::SetStateResponse orgResponse{
        StateClientImpl::SetStateResponse::Status::kFailed, {StateClientImpl::StateChangeStatus::kTimeout}};
    PackSetStateResponse(orgResponse, packedData);

    StateClientImpl::SetStateResponse unpackedResponse;
    UnpackSetStateResponse(packedData, unpackedResponse);

    EXPECT_EQ(orgResponse.status, unpackedResponse.status);
    EXPECT_EQ(orgResponse.requestResult, unpackedResponse.requestResult);
}

TEST(ExecStateClientSerialization, GetExecutionErrorResponse_HasValue)
{
    constexpr ara::exec::ExecutionError errorValue(123456u);
    StateClientImpl::GetExecutionErrorResponse orgResponse{};
    orgResponse.executionError = errorValue;
    orgResponse.status = ara::exec::internal::StateClientImpl::GetExecutionErrorResponse::Status::kSuccess;

    ara::core::String packedData;

    PackGetExecutionErrorResponse(orgResponse, packedData);

    StateClientImpl::GetExecutionErrorResponse unpackedResponse;
    UnpackGetExecutionErrorResponse(packedData, unpackedResponse);

    EXPECT_EQ(orgResponse.status, unpackedResponse.status);
    EXPECT_EQ(orgResponse.executionError, unpackedResponse.executionError);
    EXPECT_EQ(
        unpackedResponse.status, ara::exec::internal::StateClientImpl::GetExecutionErrorResponse::Status::kSuccess);
    EXPECT_EQ(unpackedResponse.executionError, errorValue);
}

TEST(ExecStateClientSerialization, GetExecutionErrorResponse_Empty)
{
    StateClientImpl::GetExecutionErrorResponse orgResponse{};
    orgResponse.status = ara::exec::internal::StateClientImpl::GetExecutionErrorResponse::Status::kFailed;
    ara::core::String packedData;

    PackGetExecutionErrorResponse(orgResponse, packedData);

    StateClientImpl::GetExecutionErrorResponse unpackedResponse;
    UnpackGetExecutionErrorResponse(packedData, unpackedResponse);

    EXPECT_EQ(
        unpackedResponse.status, ara::exec::internal::StateClientImpl::GetExecutionErrorResponse::Status::kFailed);
    EXPECT_EQ(orgResponse.executionError, unpackedResponse.executionError);
}

TEST(ExecStateClientSerialization, GetInitialMachineStateTransitionResponse_RoundTrip)
{
    StateClientImpl::GetInitialMachineStateTransitionResponse successResponse;
    successResponse.status = StateClientImpl::GetInitialMachineStateTransitionResponse::Status::kSuccess;

    ara::core::String packedData;
    PackGetInitialMachineStateTransitionResponse(successResponse, packedData);

    StateClientImpl::GetInitialMachineStateTransitionResponse unpackedSuccessResponse;
    UnpackGetInitialMachineStateTransitionResponse(packedData, unpackedSuccessResponse);

    EXPECT_EQ(successResponse.status, unpackedSuccessResponse.status);
}
