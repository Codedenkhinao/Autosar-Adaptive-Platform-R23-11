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
using namespace std::literals::chrono_literals;
#include <thread>
#include <functional>

#include "ara/core/optional.h"
#include "boost/any.hpp"
#include "gmock/gmock.h"
using testing::Eq;
#include "gtest/gtest.h"
#include "diag_base_test.h"

#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "common/work_unit.h"
using ara::diag::common::WorkUnit;
#include "common/thread_pool.h"
using ara::diag::common::ThreadPool;
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "uds_transport/protocol_types_priv.h"
using ara::diag::uds_transport::UdsTransportProtocol;
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "dcm/connection/connection.h"
using ara::diag::dcm::connection::Connection;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "ara/diag/uds_transport/uds_message.h"
using ara::diag::uds_transport::UdsMessage;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "dcm/conversation/conversation_manager.h"
using ara::diag::dcm::conversation::ConversationManager;
#include "dcm/service/application_lookup_table.h"
using ara::diag::dcm::service::ApplicationLookupTable;
#include "dcm/service/processors/did_handler.h"
using ara::diag::dcm::service::DidHandler;
#include "dcm/service/service_dispatch_table.h"
using ara::diag::dcm::service::ServiceDispatchTable;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "dcm/service/i_service_validation.h"
using ara::diag::dcm::service::ServiceValidation;
#include "dcm/service/work_unit_service.h"
using ara::diag::dcm::service::WorkUnitService;
#include "test/stub_connection.h"
using ara::diag::test::ConnectionStub;
#include "test/stub_service_processor.h"
using ara::diag::test::ServiceProcessorStub;

namespace
{
class LongTransmitConnection : public Connection
{
public:
    using Connection::Connection;
    virtual ~LongTransmitConnection() = default;

    bool Transmit(const UdsMessageExt&)
    {
        std::this_thread::sleep_for(transmitDuration);
        return true;
    }
    std::chrono::milliseconds transmitDuration{100};
};

class ConnectionMock : public Connection
{
public:
    using Connection::Connection;
    explicit ConnectionMock(ConversationManager& conversation_manager)
        : Connection(1, UdsTransportProtocol::DoIp, conversation_manager)
        , longTransmit_(1, UdsTransportProtocol::DoIp, conversation_manager)
    { }
    virtual ~ConnectionMock() = default;

    // Normal mock method definitions
    MOCK_METHOD1(Transmit, bool(const UdsMessageExt&));

    // Delegates the default actions of the methods to a fake object.
    // This must be called *before* the custom ON_CALL() statements.
    void DelegateToLongTransmit(const std::chrono::milliseconds duration)
    {
        ON_CALL(*this, Transmit(::testing::_)).WillByDefault(::testing::Invoke([&, duration](const UdsMessageExt& msg) {
            longTransmit_.transmitDuration = duration;
            return longTransmit_.Transmit(msg);
        }));
    }

private:
    LongTransmitConnection longTransmit_;
};

class ConversationManagerMock : public ConversationManager
{
public:
    using ConversationManager::ConversationManager;

    MOCK_METHOD0(GetServiceDispatchTable, ServiceDispatchTable&());
    MOCK_METHOD0(GetServiceValidationVector, ServiceValidationVector&());
    MOCK_METHOD0(GetThreadPool, ThreadPool&());

    auto& SessionP2TimeoutMap()
    {
        return session_p2_timeout_map_;
    }
};

class ThreadPoolMock : public ThreadPool
{
public:
    ThreadPoolMock()
        : ThreadPool(0)
    { }
    virtual ~ThreadPoolMock() = default;
    MOCK_METHOD1(SubmitWork, void(WorkUnit::Ptr));
};

class ServiceDispatchTableMock : public ServiceDispatchTable
{
public:
    MOCK_CONST_METHOD1(GetServiceProcessor, ServiceProcessor::Ptr(const UdsServices));
};

class ServiceValidationMock : public ServiceValidation
{
public:
    using ServiceValidation::ServiceValidation;
    virtual ~ServiceValidationMock() = default;

    MOCK_METHOD3(Confirmation,
        void(const SessionType session,
            const ConfirmationStatusType& confirmation_status_type,
            const uint16_t request_handle));
};

const auto g_conversationConfig = StringToPropertyTree(R"..({
  "WorkerThreads": 0,
  "cmwDiagStatusSvcInstId": 100,
  "p2Timings": [{
    "Session": 1,
    "timing": {
      "p2": 50,
      "p2_star": 100
    }
  }]
})..");

class TestConversation : public Conversation
{
public:
    using Conversation::Conversation;
    virtual ~TestConversation() = default;

    using Conversation::HandleP2Timer;
    template <class T>
    void SetCurrentWorkUnit(T& workunit)
    {
        current_work_unit_ = workunit;
    }
    auto& P2Timer()
    {
        return p2_timer_;
    }
    auto IsCancelled() const
    {
        return is_canceled_;
    }
    void ForceCancel()
    {
        is_canceled_ = true;
    }
};

struct ConversationTestFixture : ara::diag::internal::test::DiagBaseTest
{
    std::shared_ptr<WorkUnitService> m_workunit;
    std::shared_ptr<ServiceValidationMock> m_notificationProcessor;
    ConversationManager::ServiceValidationVector m_notificationDispatchList;

    const UdsMessage::Address sourceAddress_ = 0x1;
    const UdsMessage::Address sourceAddress2_ = 0x2;
    const UdsMessage::Address targetAddress_ = 0x800E;
    const uint8_t serviceId_ = UdsServices::kReadDataByIdentifier;
    std::shared_ptr<::ConversationManagerMock> conversation_manager_;
    std::shared_ptr<ConnectionMock> connection_;
    ApplicationLookupTable<DidHandler> did_lookup_table_;
    std::shared_ptr<TestConversation> conversation_;

    ConversationTestFixture()
        : conversation_manager_(new ::ConversationManagerMock(g_conversationConfig))
    {
        Conversation::P2Timings timings{std::chrono::milliseconds(50), std::chrono::milliseconds(100)};
        conversation_manager_->SessionP2TimeoutMap().emplace(SessionType::kDefault, timings);
        conversation_manager_->SessionP2TimeoutMap().emplace(SessionType::kExtendedDiagnostic, timings);
        conversation_manager_->SessionP2TimeoutMap().emplace(SessionType::kProgramming, timings);
        conversation_manager_->SessionP2TimeoutMap().emplace(SessionType::kSafetySystemDiagnostic, timings);

        connection_ = std::make_shared<ConnectionMock>(*conversation_manager_);
        conversation_ = std::make_shared<TestConversation>(conversation_manager_, connection_, 100, 200, 0);
    }

    void SetupDummyWorkUnit(const UdsMessageExt& msg)
    {
        m_workunit = std::make_shared<WorkUnitService>(nullptr, conversation_, msg, 0);
        conversation_->SetCurrentWorkUnit(m_workunit);
    }

    using ConfirmationStatusType = ServiceValidation::ConfirmationStatusType;
    void SetupDummyNotificationList(ara::core::Optional<ConfirmationStatusType> expectedResponse = ara::core::nullopt)
    {
        // set up the notification service processor and mock array
        m_notificationProcessor = std::make_shared<ServiceValidationMock>("dummy");
        m_notificationDispatchList.clear();
        m_notificationDispatchList.push_back(m_notificationProcessor);

        EXPECT_CALL(*conversation_manager_, GetServiceValidationVector())
            .Times(1)
            .WillRepeatedly(::testing::ReturnRef(m_notificationDispatchList));

        if (expectedResponse) {
            EXPECT_CALL(*m_notificationProcessor,
                Confirmation(conversation_->GetCurrentSession(), *expectedResponse, ::testing::_))
                .Times(1);
        } else {
            EXPECT_CALL(
                *m_notificationProcessor, Confirmation(conversation_->GetCurrentSession(), ::testing::_, ::testing::_))
                .Times(1);
        }
    }
};
}  // namespace

TEST_F(ConversationTestFixture, ctor_ConnectionNonNull)
{
    EXPECT_NE(nullptr, conversation_->GetConnection());
    EXPECT_EQ(connection_, conversation_->GetConnection());
}

TEST_F(ConversationTestFixture, ctor_ConnectionNull)
{
    Conversation conversation{ConversationManager::Ptr(), nullptr, 100, 200, 0};
    EXPECT_EQ(nullptr, conversation.GetConnection());
}

TEST_F(ConversationTestFixture, UpdateConnection)
{
    EXPECT_NE(nullptr, conversation_->GetConnection());

    EXPECT_NO_THROW(conversation_->UpdateConnection(nullptr));
    EXPECT_EQ(nullptr, conversation_->GetConnection());

    auto connection_2 = std::make_shared<ConnectionStub>(*conversation_manager_);

    EXPECT_NO_THROW(conversation_->UpdateConnection(connection_));
    EXPECT_NE(nullptr, conversation_->GetConnection());
    EXPECT_EQ(connection_, conversation_->GetConnection());
    EXPECT_NE(connection_2, conversation_->GetConnection());

    EXPECT_NO_THROW(conversation_->UpdateConnection(connection_2));
    EXPECT_NE(nullptr, conversation_->GetConnection());
    EXPECT_NE(connection_, conversation_->GetConnection());
    EXPECT_EQ(connection_2, conversation_->GetConnection());

    EXPECT_NO_THROW(conversation_->UpdateConnection(nullptr));
    EXPECT_EQ(nullptr, conversation_->GetConnection());
}

TEST_F(ConversationTestFixture, NoTimingData)
{
    conversation_manager_->SessionP2TimeoutMap().clear();
    EXPECT_EQ(conversation_manager_->SessionP2TimeoutMap().size(), 0u);
    EXPECT_THROW(conversation_->GetP2TimingForSession(), std::range_error);
}

TEST_F(ConversationTestFixture, WrongTimingData)
{
    conversation_manager_->SessionP2TimeoutMap().erase(conversation_->GetCurrentSession());
    EXPECT_EQ(conversation_manager_->SessionP2TimeoutMap().end(),
        conversation_manager_->SessionP2TimeoutMap().find(conversation_->GetCurrentSession()));
    EXPECT_THROW(conversation_->GetP2TimingForSession(), std::range_error);
}

MATCHER_P4(WorkUnitServiceMatcher, service_processor_ptr, conversation, message, handle_id, "")
{
    auto work_unit_service = std::dynamic_pointer_cast<WorkUnitService>(arg);
    if (work_unit_service.get() == nullptr) {
        return false;
    }
    // Workaround for implicit typing stuff of MATCHER_*
    UdsMessageExt message_copy{message};

    WorkUnitService expected_work_unit{service_processor_ptr, conversation, message_copy, handle_id};

    return expected_work_unit.MemberCompare(*(work_unit_service.get()));
}

TEST_F(ConversationTestFixture, HandleMessage_ReadDid)
{
    const ByteVector payload{serviceId_, 0x55, 0x66};
    const UdsMessageExt test_message{sourceAddress_, targetAddress_, payload};

    auto service_processor_ptr = std::make_shared<ServiceProcessorStub>();

    ServiceDispatchTableMock service_dispatch_table;
    EXPECT_CALL(service_dispatch_table, GetServiceProcessor(UdsServices::kReadDataByIdentifier))
        .WillOnce(::testing::Return(service_processor_ptr));
    EXPECT_CALL(*conversation_manager_, GetServiceDispatchTable())
        .WillOnce(::testing::ReturnRef(service_dispatch_table));

    ::ThreadPoolMock thread_pool;
    UdsMessageExt test_message_copy{test_message};
    EXPECT_CALL(
        thread_pool, SubmitWork(WorkUnitServiceMatcher(service_processor_ptr, conversation_, test_message_copy, 1u)))
        .Times(1);
    EXPECT_CALL(*conversation_manager_, GetThreadPool()).WillOnce(::testing::ReturnRef(thread_pool));

    EXPECT_NO_THROW(conversation_->HandleMessage(test_message));
}

TEST_F(ConversationTestFixture, HandleMessage_whilePending)
{
    const ByteVector payload{serviceId_, 0x55, 0x66};
    const UdsMessageExt test_message{sourceAddress_, targetAddress_, payload};
    const auto& expected_response = test_message.CreateNack(UdsNegativeResponseCode::kBusyRepeatRequest);

    auto service_processor_ptr = std::make_shared<ServiceProcessorStub>();

    ServiceDispatchTableMock service_dispatch_table;
    EXPECT_CALL(service_dispatch_table, GetServiceProcessor(UdsServices::kReadDataByIdentifier))
        .Times(1)
        .WillRepeatedly(::testing::Return(service_processor_ptr));
    EXPECT_CALL(*conversation_manager_, GetServiceDispatchTable())
        .WillOnce(::testing::ReturnRef(service_dispatch_table));

    WorkUnit::Ptr submitted_work_unit;
    ::ThreadPoolMock thread_pool;
    UdsMessageExt test_message_copy{test_message};
    EXPECT_CALL(
        thread_pool, SubmitWork(WorkUnitServiceMatcher(service_processor_ptr, conversation_, test_message_copy, 1u)))
        .Times(1)
        .WillOnce(::testing::SaveArg<0>(&submitted_work_unit));
    EXPECT_CALL(*conversation_manager_, GetThreadPool()).WillOnce(::testing::ReturnRef(thread_pool));

    EXPECT_CALL(*connection_, Transmit(expected_response));

    EXPECT_NO_THROW(conversation_->HandleMessage(test_message));
    EXPECT_NO_THROW(conversation_->HandleMessage(test_message));
}

TEST_F(ConversationTestFixture, HandleMessage_conversationSessionIsElevated)
{
    // Setup
    const ByteVector payload{serviceId_, 0x55, 0x66};
    const UdsMessageExt m1{sourceAddress_, targetAddress_, payload};
    auto c1 = conversation_manager_->FindOrCreateConversation(m1, connection_);
    const ByteVector payload2{serviceId_, 0x77, 0x88};
    const UdsMessageExt m2{sourceAddress2_, targetAddress_, payload2};
    auto c2 = conversation_manager_->FindOrCreateConversation(m2, connection_);
    c2->ChangeSession(SessionType::kExtendedDiagnostic);

    // Testing busyRepeatRequest returned when other conversation is elevated
    auto resp_m1 = m1.CreateNack(UdsNegativeResponseCode::kBusyRepeatRequest);
    EXPECT_CALL(*connection_, Transmit(resp_m1));
    EXPECT_NO_THROW(c1->HandleMessage(m1));

    // Testing that for the elevated conversation the request goes through still
    auto service_processor_ptr = std::make_shared<ServiceProcessorStub>();

    ServiceDispatchTableMock service_dispatch_table;
    EXPECT_CALL(service_dispatch_table, GetServiceProcessor(UdsServices::kReadDataByIdentifier))
        .WillOnce(::testing::Return(service_processor_ptr));
    EXPECT_CALL(*conversation_manager_, GetServiceDispatchTable())
        .WillOnce(::testing::ReturnRef(service_dispatch_table));

    ::ThreadPoolMock thread_pool;
    EXPECT_CALL(thread_pool, SubmitWork(WorkUnitServiceMatcher(service_processor_ptr, c2, m2, 1u))).Times(1);
    EXPECT_CALL(*conversation_manager_, GetThreadPool()).WillOnce(::testing::ReturnRef(thread_pool));

    EXPECT_NO_THROW(c2->HandleMessage(m2));
}

TEST_F(ConversationTestFixture, transmit_withoutPending)
{
    const ByteVector payload{serviceId_, 0x55, 0x66};
    const UdsMessageExt test_message{sourceAddress_, targetAddress_, payload};

    EXPECT_THROW(conversation_->Transmit(true, test_message, 0), std::runtime_error);
}

TEST_F(ConversationTestFixture, P2Timer_handle_NoRequest)
{
    EXPECT_THROW(conversation_->HandleP2Timer(0u), std::runtime_error);
}

TEST_F(ConversationTestFixture, P2Timer)
{
    const ByteVector payload{serviceId_, 0x55, 0x66};
    const UdsMessageExt test_message{sourceAddress_, targetAddress_, payload};

    const auto& request_pending_message
        = test_message.CreateNack(UdsNegativeResponseCode::kRequestCorrectlyReceived_responsePending);

    // Actual contents do not matter
    ByteVector responsePayload{0x55, 0x66, 0x66};
    auto response_message = test_message.CreatePositiveResponse(responsePayload);

    auto service_processor_ptr = std::make_shared<ServiceProcessorStub>();

    ServiceDispatchTableMock service_dispatch_table;
    EXPECT_CALL(service_dispatch_table, GetServiceProcessor(UdsServices::kReadDataByIdentifier))
        .WillOnce(::testing::Return(service_processor_ptr));
    EXPECT_CALL(*conversation_manager_, GetServiceDispatchTable())
        .WillOnce(::testing::ReturnRef(service_dispatch_table));
    EXPECT_CALL(*connection_, Transmit(Eq(request_pending_message))).Times(5);
    EXPECT_CALL(*connection_, Transmit(Eq(response_message))).Times(1);

    // Keep the work unit around so that Transmit() can find it
    WorkUnit::Ptr submitted_work_unit;
    ::ThreadPoolMock thread_pool;
    UdsMessageExt test_message_copy{test_message};
    EXPECT_CALL(
        thread_pool, SubmitWork(WorkUnitServiceMatcher(service_processor_ptr, conversation_, test_message_copy, 1u)))
        .Times(1)
        .WillOnce(::testing::SaveArg<0>(&submitted_work_unit));
    EXPECT_CALL(*conversation_manager_, GetThreadPool()).WillOnce(::testing::ReturnRef(thread_pool));

    ASSERT_FALSE(submitted_work_unit);

    // Starts the P2 timer
    EXPECT_FALSE(conversation_->P2Timer().IsRunning());
    EXPECT_NO_THROW(conversation_->HandleMessage(test_message));
    EXPECT_TRUE(conversation_->P2Timer().IsRunning());
    ASSERT_TRUE(submitted_work_unit);
    // Wait for just over 5 expiries of the P2 timer
    std::this_thread::sleep_for(std::chrono::milliseconds(55) * 5);

    // Now cause a response transmission and dump out the threadpool
    EXPECT_TRUE(conversation_->P2Timer().IsRunning());
    ASSERT_TRUE(submitted_work_unit);

    SetupDummyNotificationList();
    EXPECT_NO_THROW(conversation_->Transmit(true, response_message, 0));

    EXPECT_FALSE(conversation_->P2Timer().IsRunning());
    // Get rid of the work unit
    submitted_work_unit.reset();
    ASSERT_FALSE(submitted_work_unit);

    // Wait for just over 5 expiries of the P2 timer
    std::this_thread::sleep_for(std::chrono::milliseconds(55) * 5);
    EXPECT_FALSE(conversation_->P2Timer().IsRunning());
}

TEST_F(ConversationTestFixture, negativeResponseNotOK)
{
    const ByteVector payload{serviceId_, 0x55, 0x66};
    const UdsMessageExt test_message{sourceAddress_, targetAddress_, payload};
    const auto& negative_response_message = test_message.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported);

    SetupDummyWorkUnit(negative_response_message);
    EXPECT_CALL(*connection_, Transmit(::testing::_)).Times(1).WillRepeatedly(::testing::Return(false));
    SetupDummyNotificationList();

    EXPECT_NO_THROW(conversation_->Transmit(true, negative_response_message, 0));
}

TEST_F(ConversationTestFixture, confirmationPositiveTrasmitOK)
{
    const ByteVector payload{serviceId_, 0x55, 0x66};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{0x55, 0x66, 0xFE};
    const auto& test_message = request_message.CreatePositiveResponse(responsePayload);

    // this is only necessary so that conversation sees that it's busy doing something
    SetupDummyWorkUnit(test_message);

    // check that connection_->Transmit is called with the same message, return true for successful transmit
    EXPECT_CALL(*connection_, Transmit(Eq(test_message))).Times(1).WillRepeatedly(::testing::Return(true));

    SetupDummyNotificationList(ConfirmationStatusType::positiveResponseOK);

    // set up finished, execute Transmit
    EXPECT_NO_THROW(conversation_->Transmit(true, test_message, 0));
}

TEST_F(ConversationTestFixture, confirmationPositiveTrasmitNotOK)
{
    const ByteVector payload{serviceId_, 0x55, 0x66};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const ByteVector responsePayload{0x55, 0x66, 0xFE};
    const auto& test_message = request_message.CreatePositiveResponse(responsePayload);

    // this is only necessary so that conversation sees that it's busy doing something
    SetupDummyWorkUnit(test_message);

    // check that connection_->Transmit is called with the same message, return false for failed transmit
    EXPECT_CALL(*connection_, Transmit(Eq(test_message))).Times(1).WillRepeatedly(::testing::Return(false));

    SetupDummyNotificationList(ConfirmationStatusType::positiveResponseNotOK);

    // set up finished, execute Transmit
    EXPECT_NO_THROW(conversation_->Transmit(true, test_message, 0));
}

TEST_F(ConversationTestFixture, confirmationNegativeTrasmitOK)
{
    const ByteVector payload{serviceId_, 0x55, 0x66};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& test_message = request_message.CreateNack(UdsNegativeResponseCode::kGeneralReject);

    // this is only necessary so that conversation sees that it's busy doing something
    SetupDummyWorkUnit(test_message);

    // check that connection_->Transmit is called with the same message, return true for successful transmit
    EXPECT_CALL(*connection_, Transmit(Eq(test_message))).Times(1).WillRepeatedly(::testing::Return(true));

    SetupDummyNotificationList(ConfirmationStatusType::negativeResponseOK);

    // set up finished, execute Transmit
    EXPECT_NO_THROW(conversation_->Transmit(true, test_message, 0));
}

TEST_F(ConversationTestFixture, confirmationNegativeTrasmitNotOK)
{
    const ByteVector payload{serviceId_, 0x55, 0x66};
    const UdsMessageExt request_message{sourceAddress_, targetAddress_, payload};
    const auto& test_message = request_message.CreateNack(UdsNegativeResponseCode::kGeneralReject);

    // this is only necessary so that conversation sees that it's busy doing something
    SetupDummyWorkUnit(test_message);

    // check that connection_->Transmit is called with the same message, return false for failed transmit
    EXPECT_CALL(*connection_, Transmit(Eq(test_message))).Times(1).WillRepeatedly(::testing::Return(false));

    SetupDummyNotificationList(ConfirmationStatusType::negativeResponseNotOK);

    // set up finished, execute Transmit
    EXPECT_NO_THROW(conversation_->Transmit(true, test_message, 0));
}

TEST_F(ConversationTestFixture, Cancel)
{
    auto service_processor_ptr = std::make_shared<ServiceProcessorStub>();
    const UdsMessageExt message{sourceAddress_, targetAddress_, {}};
    SetupDummyWorkUnit(message);
    EXPECT_FALSE(conversation_->P2Timer().IsRunning());
    conversation_->P2Timer().StartPeriodicDelayed(std::chrono::milliseconds(10000));
    EXPECT_TRUE(conversation_->P2Timer().IsRunning());
    EXPECT_FALSE(conversation_->IsCancelled());
    EXPECT_NO_THROW(conversation_->Cancel());
    EXPECT_TRUE(conversation_->IsCancelled());
    EXPECT_FALSE(conversation_->P2Timer().IsRunning());
}

TEST_F(ConversationTestFixture, Cancel_NoWorkUnit)
{
    EXPECT_FALSE(conversation_->P2Timer().IsRunning());
    conversation_->P2Timer().StartPeriodicDelayed(std::chrono::milliseconds(10000));
    EXPECT_TRUE(conversation_->P2Timer().IsRunning());
    EXPECT_FALSE(conversation_->IsCancelled());
    EXPECT_NO_THROW(conversation_->Cancel());
    EXPECT_FALSE(conversation_->IsCancelled());
    EXPECT_FALSE(conversation_->P2Timer().IsRunning());
}

TEST_F(ConversationTestFixture, SkipConnectionTransmit)
{
    conversation_->ForceCancel();

    const ByteVector payload{UdsServices::kDiagnosticSessionControl, SessionType::kExtendedDiagnostic};
    const UdsMessageExt message{0xAFFE, 0xCAFE, payload};
    EXPECT_NO_THROW(conversation_->Transmit(true, message, 0));
    EXPECT_FALSE(conversation_->IsCancelled());
}

/* AP-4428 - timing issue in DM */
/* This issue was caused by a race condition:
 * Timer callback and regular processing are both trying to acquire mutex.
 * Race is between Conversation::Transmit() and Conversation::HandleTimer().
 * If both of them are invoked at about the same time and Transmit() acquires
 * the lock first, then there will be no work_unit by the time HandleTimer()
 * gets the lock and it will raise an exception.
 */
static void parallelTransmit(Conversation* conversation_, const UdsMessageExt& msg)
{
    EXPECT_NO_THROW(conversation_->Transmit(true, msg, 0));
}

TEST_F(ConversationTestFixture, AP4428_Regression)
{
    // Test UDS message
    const ByteVector payload{UdsServices::kDiagnosticSessionControl, SessionType::kExtendedDiagnostic};
    const UdsMessageExt testMessage{sourceAddress_, targetAddress_, payload};

    SetupDummyWorkUnit(testMessage);
    SetupDummyNotificationList();

    EXPECT_CALL(*connection_, Transmit(::testing::_)).Times(::testing::AnyNumber());
    // First, emulate timeout by invoking timer callback before Transmit()
    EXPECT_NO_THROW(conversation_->HandleP2Timer(0u));
    // Next, invoke transmit in a parallel thread to simulate the issue
    connection_->DelegateToLongTransmit(150ms);
    std::thread t1(parallelTransmit, conversation_.get(), std::cref(testMessage));
    // make sure parallel thread has had enough time to acquire mutex
    std::this_thread::sleep_for(50ms);
    // Finally invoke timer callback while the mutex is acquired by Transmit()
    EXPECT_NO_THROW(conversation_->HandleP2Timer(0u));
    t1.join();
}
