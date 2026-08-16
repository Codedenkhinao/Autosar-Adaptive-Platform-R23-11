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

#include <memory>
using std::unique_ptr;

#include "gmock/gmock.h"
using ::testing::_;
using ::testing::AnyNumber;
using ::testing::Invoke;
#include "gtest/gtest.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"

#include "service/processors/0x27_security_access.h"
using ara::diag::KeyCompareResultType;
using ara::diag::MetaInfoType;
using ara::diag::dcm::service::SecurityAccess;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "dcm/conversation/conversation_manager.h"
using ara::diag::dcm::conversation::ConversationManager;
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "ara/diag/diagnostic_manager/securityaccess_proxy.h"

using ara::core::Future;

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

// Service "under test"
constexpr auto SERVICE_UT = UdsServices::kSecurityAccess;
static const uint16_t g_SA = 0xCAFE;  // source address (address of tester)
static const uint16_t g_TA = 0xAFFE;  // target address (address of ECU / DM)

class SecurityAccessNoService : public SecurityAccess
{
    using Proxy = ara::diag::diagnostic_manager::proxy::SecurityAccessProxy;

public:
    using SecurityAccess::SecurityAccess;
    unique_ptr<Proxy> GetProxyFor(const ara::core::Optional<ara::com::InstanceIdentifier> /*id*/) override
    {
        return {};
    }
};

class SecurityAccessFake : public SecurityAccess
{
    using Proxy = ara::diag::diagnostic_manager::proxy::SecurityAccessProxy;

public:
    using SecurityAccess::SecurityAccess;
    unique_ptr<Proxy> GetProxyFor(const ara::core::Optional<ara::com::InstanceIdentifier> /*id*/) override
    {
        return {};
    }

    bool IsServiceAvailable(const unique_ptr<Proxy>& /*proxy*/) override
    {
        return true;
    }

    bool IsLocked()
    {
        return !m_unlockedLevel;
    }

    auto GetSeed(const unique_ptr<Proxy>& proxy,
        const ByteVectorType& securityAccessDataRecord,
        const MetaInfoType& metaInfo) -> decltype(proxy->GetSeed(securityAccessDataRecord, metaInfo)) override
    {
        decltype(proxy->GetSeed(securityAccessDataRecord, metaInfo)) result;
        decltype(result)::PromiseType promise;

        decltype(result)::ValueType value{{'t', 'e', 's', 't'}};
        promise.set_value(value);
        return promise.get_future();
    }

    auto CompareKey(const unique_ptr<Proxy>& proxy, const ByteVectorType& securityKey, const MetaInfoType& metaInfo)
        -> decltype(proxy->CompareKey(securityKey, metaInfo)) override
    {
        decltype(proxy->CompareKey(securityKey, metaInfo)) result;
        decltype(result)::PromiseType promise;

        decltype(securityKey) expected{'p', 'a', 's', 's', 'e', 'd'};
        decltype(result)::ValueType value{
            securityKey == expected ? KeyCompareResultType::kKeyValid : KeyCompareResultType::kKeyInvalid};
        promise.set_value(value);
        return promise.get_future();
    }

    auto Cancel(const unique_ptr<Proxy>& proxy, const MetaInfoType& metaInfo)
        -> decltype(proxy->Cancel(metaInfo)) override
    {
        decltype(proxy->Cancel(metaInfo)) result;
        decltype(result)::PromiseType promise;

        promise.set_value();
        return promise.get_future();
    }
};

class SecurityAccessMock
    : public SecurityAccessFake
    , ara::diag::diagnostic_manager::SecurityAccess
{
    using Proxy = ara::diag::diagnostic_manager::proxy::SecurityAccessProxy;

public:
    using SecurityAccessFake::SecurityAccessFake;

    using ara::diag::diagnostic_manager::SecurityAccess::GetSeedOutput;
    MOCK_METHOD3(GetSeed,
        Future<GetSeedOutput>(const unique_ptr<Proxy>& proxy,
            const ByteVectorType& securityAccessDataRecord,
            const MetaInfoType& metaInfo));
    MOCK_METHOD3(CompareKey,
        Future<CompareKeyOutput>(const unique_ptr<Proxy>& proxy,
            const ByteVectorType& securityKey,
            const MetaInfoType& metaInfo));
    MOCK_METHOD2(Cancel, Future<void>(const unique_ptr<Proxy>& proxy, const MetaInfoType& metaInfo));
};

static auto g_config = common::StringToPropertyTree(R"..({
  "SID": 39,
  "class": "builtin_SecurityAccess",
  "allowedSessions": [ 2, 3 ],
  "keySize": 6,
  "numFailedSecurityAccess": 3,
  "securityDelayTime": 60,
  "seedSize": 4,
  "instances": [
    {
      "instanceId": 11,
      "requestSeedId": 1
    },
    {
      "instanceId": 12,
      "requestSeedId": 3,
      "securityLevel": {
        "staticSeed": true
      }
    },
    {
      "instanceId": 13,
      "requestSeedId": 5,
      "securityLevel": {
        "accessDataRecordSize": 16
      }
    },
    {
      "instanceId": 12,
      "requestSeedId": 7,
      "securityLevel": {
        "staticSeed": true
      }
    }
  ],
  "subFunctions": [
    {
      "id": 5,
      "allowedSessions": [ 2 ]
    }
  ]
})..");

struct SecurityAccessFixture : ara::diag::internal::test::DiagBaseTest
{
    SecurityAccessFake fake_processor_;
    SecurityAccessMock mock_processor_;
    Conversation conversation_;

    SecurityAccessFixture()
        : fake_processor_(g_config)
        , mock_processor_(g_config)
        , conversation_(ConversationManager::Ptr(), nullptr, g_SA, g_TA, 0)
    {
        ON_CALL(mock_processor_, GetSeed(_, _, _))
            .WillByDefault(Invoke(&fake_processor_, &SecurityAccessFake::GetSeed));
        ON_CALL(mock_processor_, CompareKey(_, _, _))
            .WillByDefault(Invoke(&fake_processor_, &SecurityAccessFake::CompareKey));
        ON_CALL(mock_processor_, Cancel(_, _)).WillByDefault(Invoke(&fake_processor_, &SecurityAccessFake::Cancel));

        conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
    }

    template <typename T>
    void SetSeedExpectation(const T& obj)
    {
        EXPECT_CALL(mock_processor_, GetSeed(_, _, _)).Times(obj);
    }

    template <typename T>
    void SetKeyExpectation(const T& obj)
    {
        EXPECT_CALL(mock_processor_, CompareKey(_, _, _)).Times(obj);
    }
};

TEST_F(SecurityAccessFixture, HandleMessage_WrongSID)
{
    ByteVector request_payload{{UdsServices::kTesterPresent, 0x00}};
    UdsMessageExt request_message{g_SA, g_TA, request_payload};

    ServiceProcessor::Response result{false, UdsMessageExt(0xDEAD, 0xBEEF)};
    EXPECT_THROW(result = fake_processor_.CheckAndHandleMessage(request_message, conversation_), std::runtime_error);
}

TEST_F(SecurityAccessFixture, GetName)
{
    EXPECT_EQ("SecurityAccess", fake_processor_.GetName());
}

static const uint8_t g_nonStaticSeedId = 0x1;
static const uint8_t g_staticSeedId = 0x3;
static const uint8_t g_restrictedSeedId = 0x5;
static const uint8_t g_staticSeedId2 = 0x7;
static const uint8_t g_missingSeedId = 0x41;
static const uint8_t g_attCntLimit = 3;

enum class MsgType
{
    RequestSeed,
    SendKey
};
/* Created a UDS message for SecurityAccess request.
 * type - type of request
 * subfunction - either a subfunction or none to generate incorrect length message (too short)
 * data - extra data, e.g. key or some garbage to generate incorrent length message (too long)
 */
static UdsMessageExt SecurityAccessRequest(const MsgType type,
    const ara::core::Optional<uint8_t> subfunction,
    const ByteVector data = {})
{
    ByteVector payload{{SERVICE_UT}};

    if (subfunction) {
        uint8_t id{*subfunction};
        switch (type) {
        case MsgType::RequestSeed:
            if (*subfunction % 2 != 1) {
                // request seed id is expected to be odd
                // if it's even, then there is a chance we've been passed send key id,
                // deduce request seed id from that
                id -= 1;
            }
            break;
        case MsgType::SendKey:
            if (*subfunction % 2 != 0) {
                // send key id is expected to be even
                // if it's odd, then most likely we've been passed request seed id
                // deduce send key id from that
                id += 1;
            }
            break;
        default:
            break;
        }
        payload.push_back(id);
        if (data.size() > 0) {
            payload.insert(payload.end(), data.cbegin(), data.cend());
        }
    } else {
        // no subfunction => short message requested, nothing to append
    }

    return {g_SA, g_TA, payload};
}

TEST(SecurityAccessRequest, TooShort)
{
    ByteVector expectedPayload{{SERVICE_UT}};
    UdsMessageExt expectedMsg{g_SA, g_TA, expectedPayload};

    auto msg = SecurityAccessRequest(MsgType::RequestSeed, {}, {});
    EXPECT_EQ(msg, expectedMsg);

    msg = SecurityAccessRequest(MsgType::SendKey, {}, {});
    EXPECT_EQ(msg, expectedMsg);
}

TEST(SecurityAccessRequest, NormalIds)
{
    ByteVector expectedPayload1{{SERVICE_UT, 1}};
    UdsMessageExt expectedMsg1{g_SA, g_TA, expectedPayload1};
    ByteVector expectedPayload2{{SERVICE_UT, 2}};
    UdsMessageExt expectedMsg2{g_SA, g_TA, expectedPayload2};
    ByteVector expectedPayload3{{SERVICE_UT, 3}};
    UdsMessageExt expectedMsg3{g_SA, g_TA, expectedPayload3};
    ByteVector expectedPayload4{{SERVICE_UT, 4}};
    UdsMessageExt expectedMsg4{g_SA, g_TA, expectedPayload4};

    auto msg = SecurityAccessRequest(MsgType::RequestSeed, 1, {});
    EXPECT_EQ(msg, expectedMsg1);

    msg = SecurityAccessRequest(MsgType::SendKey, 2, {});
    EXPECT_EQ(msg, expectedMsg2);

    msg = SecurityAccessRequest(MsgType::RequestSeed, 3, {});
    EXPECT_EQ(msg, expectedMsg3);

    msg = SecurityAccessRequest(MsgType::SendKey, 4, {});
    EXPECT_EQ(msg, expectedMsg4);
}

TEST(SecurityAccessRequest, MixedIds)
{
    ByteVector expectedPayload1{{SERVICE_UT, 1}};
    UdsMessageExt expectedMsg1{g_SA, g_TA, expectedPayload1};
    ByteVector expectedPayload2{{SERVICE_UT, 2}};
    UdsMessageExt expectedMsg2{g_SA, g_TA, expectedPayload2};
    ByteVector expectedPayload3{{SERVICE_UT, 3}};
    UdsMessageExt expectedMsg3{g_SA, g_TA, expectedPayload3};
    ByteVector expectedPayload4{{SERVICE_UT, 4}};
    UdsMessageExt expectedMsg4{g_SA, g_TA, expectedPayload4};

    auto msg = SecurityAccessRequest(MsgType::RequestSeed, 2, {});
    EXPECT_EQ(msg, expectedMsg1);

    msg = SecurityAccessRequest(MsgType::SendKey, 1, {});
    EXPECT_EQ(msg, expectedMsg2);

    msg = SecurityAccessRequest(MsgType::RequestSeed, 4, {});
    EXPECT_EQ(msg, expectedMsg3);

    msg = SecurityAccessRequest(MsgType::SendKey, 3, {});
    EXPECT_EQ(msg, expectedMsg4);
}

TEST(SecurityAccessRequest, WithData)
{
    ByteVector expectedPayload1{{SERVICE_UT, 1, 't', 'e', 's', 't'}};
    UdsMessageExt expectedMsg1{g_SA, g_TA, expectedPayload1};
    ByteVector expectedPayload2{{SERVICE_UT, 2, 'p', 'a', 's', 's', 'e', 'd'}};
    UdsMessageExt expectedMsg2{g_SA, g_TA, expectedPayload2};

    auto msg = SecurityAccessRequest(MsgType::RequestSeed, 1, {'t', 'e', 's', 't'});
    EXPECT_EQ(msg, expectedMsg1);

    msg = SecurityAccessRequest(MsgType::SendKey, 2, {'p', 'a', 's', 's', 'e', 'd'});
    EXPECT_EQ(msg, expectedMsg2);
}

/* Generate key based on the provided seed.
 */
static ByteVector GenerateKey(const ByteVector /*seed*/ = {})
{
    return {'p', 'a', 's', 's', 'e', 'd'};
}

static ByteVector GenerateInvalidKey(const ByteVector /*seed*/ = {})
{
    return {'g', 'a', 'r', 'b', 'a', 'g'};
}

static void RequestWithNRCExpected(SecurityAccessFixture& fixture,
    const UdsMessageExt& request,
    const uint8_t expectedNRC)
{
    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    // Perform request
    EXPECT_NO_THROW(result = fixture.mock_processor_.CheckAndHandleMessage(request, fixture.conversation_));
    EXPECT_TRUE(result.send_response);
    // NRC expected
    EXPECT_TRUE(result.response_message.IsNegativeResponseMessage());
    EXPECT_EQ(result.response_message.GetRequestSid().value_or(0), SERVICE_UT);
    EXPECT_EQ(result.response_message.GetNrc(), expectedNRC);
}

static ByteVector RequestSuccessExpected(SecurityAccessFixture& fixture, const UdsMessageExt& request)
{
    ServiceProcessor::Response result{false, {0xDEAD, 0xBEEF}};

    // Perform request
    EXPECT_NO_THROW(result = fixture.mock_processor_.CheckAndHandleMessage(request, fixture.conversation_));
    EXPECT_TRUE(result.send_response);
    // Positive response expected
    EXPECT_TRUE(result.response_message.IsPositiveResponseMessage());
    EXPECT_EQ(result.response_message.GetRequestSid().value_or(0), SERVICE_UT);
    EXPECT_EQ(result.response_message.GetSubFunction().value_or(0), request.GetSubFunction().value_or(0xFF));

    // Return the user data (in case if caller needs it, e.g. seed)
    const auto& payload = result.response_message.GetPayload();
    return {payload.begin() + 2, payload.end()};
}

static void WaitDelayTimer()
{
    // TODO: Will be added under AP-4144 (Security delay on boot)
}

// ISO14229-1 prescribes 2 actions here:
// * Initialize Att_Cnt (if applicable)
// * Start Delay_Timer (if required on start up)
static void I_1(SecurityAccessFixture& /*fixture*/)
{
    // Nothing to test:
    // Att_Cnt is not public (internal details)
    // Delay_Timer itself is also private and it will also be tested
    // implicitly in one of state transition 4 cases below.
}

TEST_F(SecurityAccessFixture, I_1_Test)
{
    SCOPED_TRACE("I_1_Test");
    EXPECT_NO_FATAL_FAILURE(I_1(*this));
}

// Starting point for all cases of transition 2:
// All security levels locked. No active seed (end of transition 1).
static void I_2_Start(SecurityAccessFixture& fixture, const bool /*staticCase*/)
{
    SCOPED_TRACE("I_2_Start");
    EXPECT_NO_FATAL_FAILURE(I_1(fixture));
}

// As per ISO14229-1:
// if Static_Seed == True then generate and store Seed
// for the requested securityAccessType (if not
// previously generated and stored during the current
// ECU operating cycle). If Static_Seed = False, then
// generate new Seed.
// Save sub-function: xx = securityAccess Type
// Transmit SecurityAccess positive response on
// requestSeed request with Seed as active for the
// requested securityAccessType.

// Not checking "save sub-function" part explicitly.
// Internal details, there's no external API for that.
// But it will be checked implicitly in other test cases.
static ByteVector I_2(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_2");
    EXPECT_NO_FATAL_FAILURE(I_2_Start(fixture, staticCase));
    WaitDelayTimer();
    const auto id = staticCase ? g_staticSeedId : g_nonStaticSeedId;
    ByteVector seed{};
    const auto msg = SecurityAccessRequest(MsgType::RequestSeed, id);
    fixture.SetSeedExpectation(1);
    EXPECT_NO_FATAL_FAILURE({ seed = RequestSuccessExpected(fixture, msg); });
    return seed;
}

TEST_F(SecurityAccessFixture, I_2_Static)
{
    SCOPED_TRACE("I_2_Static");
    EXPECT_NO_FATAL_FAILURE(I_2(*this, true));
}

TEST_F(SecurityAccessFixture, I_2_NonStatic)
{
    SCOPED_TRACE("I_2_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_2(*this, false));
}

// Starting point for all cases of transition 3:
// All security levels locked. Seed sent. Waiting for key (end of transition 2).
static ByteVector I_3_Start(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_3_Start");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_2(fixture, staticCase); });
    return seed;
}

// As per ISO14229-1:
// Att_Cnt = 0 for subfunction xx (if applicable)
// Store Att_Cnt in non-volatile memory (if applicable)
// Unlock security level for subfunction xx.
// If Static_Seed = True then clear generated seed for
// subfunction xx.
// Transmit SecurityAccess positive response on
// sendKey request.

// Not checking for internal details (e.g. Att_Cnt)
// Check for security level unlock will be a part of Security checks
static void General_KeyOk(SecurityAccessFixture& fixture, const bool staticCase, const ByteVector& seed)
{
    SCOPED_TRACE("General_KeyOk");
    const auto id = staticCase ? g_staticSeedId : g_nonStaticSeedId;
    const auto key = GenerateKey(seed);
    const auto msg = SecurityAccessRequest(MsgType::SendKey, id, key);
    fixture.SetKeyExpectation(1);
    EXPECT_NO_FATAL_FAILURE(RequestSuccessExpected(fixture, msg));
    // TODO: check that security level has been unlocked will be added under AP-4499 (Security checks implementation)
}

static void I_3(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_3");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_3_Start(fixture, staticCase); });
    EXPECT_NO_FATAL_FAILURE(General_KeyOk(fixture, staticCase, seed));
}

TEST_F(SecurityAccessFixture, I_3_Static)
{
    SCOPED_TRACE("I_3_Static");
    EXPECT_NO_FATAL_FAILURE(I_3(*this, true));
}

TEST_F(SecurityAccessFixture, I_3_NonStatic)
{
    SCOPED_TRACE("I_3_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_3(*this, false));
}

// Starting point for all cases of transition 4:
// All security levels locked. No active seed (end of transition 1).
static void I_4_Start(SecurityAccessFixture& fixture)
{
    SCOPED_TRACE("I_4_Start");
    EXPECT_NO_FATAL_FAILURE(I_1(fixture));
}

// requestSeed with Message Length NOK
// should result in NRC 0x13
static void General_WrongLength_Seed(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("General_WrongLength_Seed");
    const auto id = staticCase ? g_staticSeedId : g_nonStaticSeedId;
    const auto msg = SecurityAccessRequest(MsgType::RequestSeed, id, {'z'});
    const auto nrc = 0x13;
    EXPECT_NO_FATAL_FAILURE(RequestWithNRCExpected(fixture, msg, nrc));
}

static void I_4_1_NRC13(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_4_1_NRC13");
    EXPECT_NO_FATAL_FAILURE(I_4_Start(fixture));
    EXPECT_NO_FATAL_FAILURE(General_WrongLength_Seed(fixture, staticCase));
}

TEST_F(SecurityAccessFixture, I_4_1_Static_NRC13)
{
    SCOPED_TRACE("I_4_1_NonStatic_NRC13");
    EXPECT_NO_FATAL_FAILURE(I_4_1_NRC13(*this, true));
}

TEST_F(SecurityAccessFixture, I_4_1_NonStatic_NRC13)
{
    SCOPED_TRACE("I_4_1_NonStatic_NRC13");
    EXPECT_NO_FATAL_FAILURE(I_4_1_NRC13(*this, false));
}

// SecurityAccess sendKey received out of order (before seed request)
// should result in NRC 0x24
static void General_OutOfOrder_SendKey(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("General_OutOfOrder_SendKey");
    const auto id = staticCase ? g_staticSeedId : g_nonStaticSeedId;
    const auto msg = SecurityAccessRequest(MsgType::SendKey, id, GenerateKey());
    const auto nrc = 0x24;
    EXPECT_NO_FATAL_FAILURE(RequestWithNRCExpected(fixture, msg, nrc));
}

TEST_F(SecurityAccessFixture, I_4_2_Static_NRC24)
{
    SCOPED_TRACE("I_4_2_Static_NRC24");
    EXPECT_NO_FATAL_FAILURE(I_4_Start(*this));
    EXPECT_NO_FATAL_FAILURE(General_OutOfOrder_SendKey(*this, true));
}

TEST_F(SecurityAccessFixture, I_4_2_NonStatic_NRC24)
{
    SCOPED_TRACE("I_4_2_NonStatic_NRC24");
    EXPECT_NO_FATAL_FAILURE(I_4_Start(*this));
    EXPECT_NO_FATAL_FAILURE(General_OutOfOrder_SendKey(*this, false));
}

// requestSeed with Message Length OK, but Optional pre-conditions NOT fulfilled
// should result in NRC 0x22
// According to ISO ISO14229-1:
// Customer specific precondition can be checked (e.g. fingerprint written in this driving cycle,
// engine not running, and vehicle not moving).
TEST_F(SecurityAccessFixture, I_4_3_NRC22)
{
    SCOPED_TRACE("I_4_3_NRC22");
    EXPECT_NO_FATAL_FAILURE(I_4_Start(*this));
    // NOT supported by demonstrator at the moment, nothing to test
}

// requestSeed with Message Length OK, but Delay NOT expired
// should result in NRC 0x37
TEST_F(SecurityAccessFixture, I_4_4_NRC37)
{
    SCOPED_TRACE("I_4_4_NRC37");
    EXPECT_NO_FATAL_FAILURE(I_4_Start(*this));
    // TODO: Will be added under AP-4144 (Security delay on boot)
}

// 5. general negative response code verification
// (e.g. minimum length, sub-function supported) according to section 7.5
// 5.1 ISO_14229-1, 7.5.2: General server response behaviour (mandatory only)
// 5.1.1 SID supported? Not applicable
// 5.1.2 SID supported in active session? if not => NRC 0x7F
static void General_7_5_NRC7F(SecurityAccessFixture& fixture)
{
    SCOPED_TRACE("General_7_5_NRC7F");
    fixture.conversation_.ChangeSession(SessionType::kDefault);
    const auto msg = SecurityAccessRequest(MsgType::RequestSeed, g_staticSeedId);
    const auto nrc = 0x7F;
    EXPECT_NO_FATAL_FAILURE(RequestWithNRCExpected(fixture, msg, nrc));
    fixture.conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
}

TEST_F(SecurityAccessFixture, I_4_5_GeneralNRC7F)
{
    SCOPED_TRACE("I_4_5_GeneralNRC7F");
    EXPECT_NO_FATAL_FAILURE(I_4_Start(*this));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC7F(*this));
}

// 5.2 ISO_14229-1, 7.5.3.1: General server response behaviour for
// request messages with sub-function parameter (mandatory only)
// 5.2.1 minimum length check (at least 2) => NRC 0x13
static void General_7_5_NRC13(SecurityAccessFixture& fixture)
{
    SCOPED_TRACE("General_7_5_NRC13");
    const auto msg = SecurityAccessRequest(MsgType::RequestSeed, {});
    const auto nrc = 0x13;
    EXPECT_NO_FATAL_FAILURE(RequestWithNRCExpected(fixture, msg, nrc));
}

TEST_F(SecurityAccessFixture, I_4_5_GeneralNRC13)
{
    SCOPED_TRACE("I_4_5_GeneralNRC13");
    EXPECT_NO_FATAL_FAILURE(I_4_Start(*this));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC13(*this));
}

// 5.2.2 sub-function supported ever for the SID? if not => NRC 0x12
static void General_7_5_NRC12(SecurityAccessFixture& fixture)
{
    SCOPED_TRACE("General_7_5_NRC12");
    const auto msg = SecurityAccessRequest(MsgType::RequestSeed, g_missingSeedId);
    const auto nrc = 0x12;
    EXPECT_NO_FATAL_FAILURE(RequestWithNRCExpected(fixture, msg, nrc));
}

TEST_F(SecurityAccessFixture, I_4_5_GeneralNRC12)
{
    SCOPED_TRACE("I_4_5_GeneralNRC12");
    EXPECT_NO_FATAL_FAILURE(I_4_Start(*this));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC12(*this));
}

// 5.2.3 sub-function supported in active session for SID? if not => NRC 0x7E
static void General_7_5_NRC7E(SecurityAccessFixture& fixture)
{
    SCOPED_TRACE("General_7_5_NRC7E");
    const auto msg = SecurityAccessRequest(MsgType::RequestSeed, g_restrictedSeedId);
    const auto nrc = 0x7E;
    EXPECT_NO_FATAL_FAILURE(RequestWithNRCExpected(fixture, msg, nrc));
}

TEST_F(SecurityAccessFixture, I_4_5_GeneralNRC7E)
{
    SCOPED_TRACE("I_4_5_GeneralNRC7E");
    EXPECT_NO_FATAL_FAILURE(I_4_Start(*this));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC7E(*this));
}

// Starting point for all cases of transition 5:
// All security levels locked. Seed sent. Waiting for key (end of transition 2).
static void I_5_Start(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_5_Start");
    EXPECT_NO_FATAL_FAILURE(I_2(fixture, staticCase));
}

TEST_F(SecurityAccessFixture, I_5_1_NonStaticAfterStatic)
{
    SCOPED_TRACE("I_5_1_NonStaticAfterStatic");
    EXPECT_NO_FATAL_FAILURE(I_5_Start(*this, true));
    SetSeedExpectation(1);
    const auto msg = SecurityAccessRequest(MsgType::RequestSeed, g_nonStaticSeedId);
    EXPECT_NO_FATAL_FAILURE(RequestSuccessExpected(*this, msg));
}

TEST_F(SecurityAccessFixture, I_5_1_NonStaticAfterNonStatic)
{
    SCOPED_TRACE("I_5_1_NonStaticAfterNonStatic");
    EXPECT_NO_FATAL_FAILURE(I_5_Start(*this, false));
    SetSeedExpectation(1);
    const auto msg = SecurityAccessRequest(MsgType::RequestSeed, g_nonStaticSeedId);
    EXPECT_NO_FATAL_FAILURE(RequestSuccessExpected(*this, msg));
}

TEST_F(SecurityAccessFixture, I_5_2_StaticStored)
{
    SCOPED_TRACE("I_5_2_StaticStored");
    EXPECT_NO_FATAL_FAILURE(I_5_Start(*this, true));
    SetSeedExpectation(0);
    const auto msg = SecurityAccessRequest(MsgType::RequestSeed, g_staticSeedId);
    EXPECT_NO_FATAL_FAILURE(RequestSuccessExpected(*this, msg));
}

TEST_F(SecurityAccessFixture, I_5_2_StaticNonStored)
{
    SCOPED_TRACE("I_5_2_StaticNonStored");
    EXPECT_NO_FATAL_FAILURE(I_5_Start(*this, true));
    SetSeedExpectation(1);
    const auto msg = SecurityAccessRequest(MsgType::RequestSeed, g_staticSeedId2);
    EXPECT_NO_FATAL_FAILURE(RequestSuccessExpected(*this, msg));
}

// Starting point for all cases of transition 6:
// One security level unlocked. No active seed (end of transition 3).
static void I_6_Start(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_6_Start");
    EXPECT_NO_FATAL_FAILURE(I_3(fixture, staticCase));
}

// When DiagnosticSessionControl accepted or session timeout occurs
// => Start appropriate diagnostic session (out of scope)
// => Lock ECU
static void General_SessionChange(SecurityAccessFixture& fixture, const bool /*staticCase*/)
{
    SCOPED_TRACE("General_SessionChange");
    fixture.conversation_.ChangeSession(SessionType::kDefault);
    EXPECT_TRUE(fixture.mock_processor_.IsLocked());
    fixture.conversation_.ChangeSession(SessionType::kExtendedDiagnostic);
}

TEST_F(SecurityAccessFixture, I_6_Static)
{
    SCOPED_TRACE("I_6_Static");
    EXPECT_NO_FATAL_FAILURE(I_6_Start(*this, true));
    EXPECT_FALSE(mock_processor_.IsLocked());
    EXPECT_NO_FATAL_FAILURE(General_SessionChange(*this, true));
}

TEST_F(SecurityAccessFixture, I_6_NonStatic)
{
    SCOPED_TRACE("I_6_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_6_Start(*this, false));
    EXPECT_FALSE(mock_processor_.IsLocked());
    EXPECT_NO_FATAL_FAILURE(General_SessionChange(*this, false));
}

// Starting point for all cases of transition 7:
// One security level unlocked. No active seed (end of transition 3).
static void I_7_Start(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_7_Start");
    EXPECT_NO_FATAL_FAILURE(I_3(fixture, staticCase));
}

// sendKey received
// => NRC 0x24
static void I_7_1_NRC24(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_7_1_NRC24");
    EXPECT_NO_FATAL_FAILURE(I_7_Start(fixture, staticCase));
    EXPECT_NO_FATAL_FAILURE(General_OutOfOrder_SendKey(fixture, staticCase));
}

TEST_F(SecurityAccessFixture, I_7_1_Static)
{
    SCOPED_TRACE("I_7_1_Static");
    EXPECT_NO_FATAL_FAILURE(I_7_1_NRC24(*this, true));
}

TEST_F(SecurityAccessFixture, I_7_1_NonStatic)
{
    SCOPED_TRACE("I_7_1_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_7_1_NRC24(*this, false));
}

// requestSeed received and requested level is unlocked
// => positive response with zero seed
static void General_SeedRequestUnlocked(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("General_SeedRequestUnlocked");
    const auto id = staticCase ? g_staticSeedId : g_nonStaticSeedId;
    const auto msg = SecurityAccessRequest(MsgType::RequestSeed, id);
    const ByteVector expectedSeed{{0, 0, 0, 0}};
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = RequestSuccessExpected(fixture, msg); });
    EXPECT_EQ(seed, expectedSeed);
}

TEST_F(SecurityAccessFixture, I_7_2_Static)
{
    SCOPED_TRACE("I_7_2_Static");
    EXPECT_NO_FATAL_FAILURE(I_7_Start(*this, true));
    EXPECT_NO_FATAL_FAILURE(General_SeedRequestUnlocked(*this, true));
}

TEST_F(SecurityAccessFixture, I_7_2_NonStatic)
{
    SCOPED_TRACE("I_7_2_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_7_Start(*this, false));
    EXPECT_NO_FATAL_FAILURE(General_SeedRequestUnlocked(*this, false));
}

// general negative response code
// similar to case I_4_5 above, but the starting point is different
TEST_F(SecurityAccessFixture, I_7_3_GeneralNRC7F_Static)
{
    SCOPED_TRACE("I_7_3_GeneralNRC7F_Static");
    EXPECT_NO_FATAL_FAILURE(I_7_Start(*this, true));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC7F(*this));
}

TEST_F(SecurityAccessFixture, I_7_3_GeneralNRC7F_NonStatic)
{
    SCOPED_TRACE("I_7_3_GeneralNRC7F_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_7_Start(*this, false));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC7F(*this));
}

TEST_F(SecurityAccessFixture, I_7_3_GeneralNRC13_Static)
{
    SCOPED_TRACE("I_7_3_GeneralNRC13_Static");
    EXPECT_NO_FATAL_FAILURE(I_7_Start(*this, true));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC13(*this));
}

TEST_F(SecurityAccessFixture, I_7_3_GeneralNRC13_NonStatic)
{
    SCOPED_TRACE("I_7_3_GeneralNRC13_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_7_Start(*this, false));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC13(*this));
}

TEST_F(SecurityAccessFixture, I_7_3_GeneralNRC12_Static)
{
    SCOPED_TRACE("I_7_3_GeneralNRC12_Static");
    EXPECT_NO_FATAL_FAILURE(I_7_Start(*this, true));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC12(*this));
}

TEST_F(SecurityAccessFixture, I_7_3_GeneralNRC12_NonStatic)
{
    SCOPED_TRACE("I_7_3_GeneralNRC12_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_7_Start(*this, false));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC12(*this));
}

TEST_F(SecurityAccessFixture, I_7_3_GeneralNRC7E_Static)
{
    SCOPED_TRACE("I_7_3_GeneralNRC7E_Static");
    EXPECT_NO_FATAL_FAILURE(I_7_Start(*this, true));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC7E(*this));
}

TEST_F(SecurityAccessFixture, I_7_3_GeneralNRC7E_NonStatic)
{
    SCOPED_TRACE("I_7_3_GeneralNRC7E_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_7_Start(*this, false));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC7E(*this));
}

// Starting point for all cases of transition 8:
// One security level unlocked. No active seed (end of transition 3).
static void I_8_Start(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_8_Start");
    EXPECT_NO_FATAL_FAILURE(I_3(fixture, staticCase));
}

// requestSeed received
// Similar to case I_2 above, but the starting point is different
static ByteVector I_8(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_8");
    // first, unlock one level (end state of transition 3)
    // we should unlock a different level here
    // (not the one we are about to request seed for)
    EXPECT_NO_FATAL_FAILURE(I_8_Start(fixture, staticCase));
    // now request a seed (similar to transition 2), but
    // request for a different level (not the one unlocked)
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_2(fixture, !staticCase); });
    return seed;
}

TEST_F(SecurityAccessFixture, I_8_Static)
{
    SCOPED_TRACE("I_8_Static");
    EXPECT_NO_FATAL_FAILURE(I_8(*this, true));
}

TEST_F(SecurityAccessFixture, I_8_NonStatic)
{
    SCOPED_TRACE("I_8_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_8(*this, false));
}

// Starting point for all cases of transition 9:
// All security levels locked. Seed sent (end of transition 2).
static ByteVector I_9_Start(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_9_Start");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_2(fixture, staticCase); });
    return seed;
}

// sendKey received, message length OK, key NOK
// Att_Cnt+1 < Att_Cnt_Limit (if applicable)
// => NRC 0x35
static void General_KeyNok_UnderLimit(SecurityAccessFixture& fixture, const bool staticCase, const ByteVector& seed)
{
    SCOPED_TRACE("General_KeyNok_UnderLimit");
    const auto id = staticCase ? g_staticSeedId : g_nonStaticSeedId;
    const auto key = GenerateInvalidKey(seed);
    const auto msg = SecurityAccessRequest(MsgType::SendKey, id, key);
    const auto nrc = 0x35;
    for (auto i = 0; i + 1 != g_attCntLimit; i++) {
        fixture.SetKeyExpectation(1);
        EXPECT_NO_FATAL_FAILURE(RequestWithNRCExpected(fixture, msg, nrc));
    }
}

static ByteVector I_9_1_NRC35(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_9_1_NRC35");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_9_Start(fixture, staticCase); });
    EXPECT_NO_FATAL_FAILURE(General_KeyNok_UnderLimit(fixture, staticCase, seed));
    return seed;
}

TEST_F(SecurityAccessFixture, I_9_1_NRC35_Static)
{
    SCOPED_TRACE("I_9_1_NRC35_Static");
    EXPECT_NO_FATAL_FAILURE(I_9_1_NRC35(*this, true));
}

TEST_F(SecurityAccessFixture, I_9_1_NRC35_NonStatic)
{
    SCOPED_TRACE("I_9_1_NRC35_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_9_1_NRC35(*this, false));
}

// sendKey received, message length OK, key NOK
// Att_Cnt+1 >= Att_Cnt_Limit (if applicable)
// => NRC 0x36
static void General_KeyNok_OverLimit(SecurityAccessFixture& fixture, const bool staticCase, const ByteVector& seed)
{
    SCOPED_TRACE("General_KeyNok_OverLimit");
    const auto id = staticCase ? g_staticSeedId : g_nonStaticSeedId;
    const auto key = GenerateInvalidKey(seed);
    const auto msg = SecurityAccessRequest(MsgType::SendKey, id, key);
    const auto nrc = 0x36;
    fixture.SetKeyExpectation(1);
    EXPECT_NO_FATAL_FAILURE(RequestWithNRCExpected(fixture, msg, nrc));
}

TEST_F(SecurityAccessFixture, I_9_2_NRC36_Static)
{
    SCOPED_TRACE("I_9_2_NRC36_Static");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_9_1_NRC35(*this, true); });
    EXPECT_NO_FATAL_FAILURE(General_KeyNok_OverLimit(*this, true, seed));
}

TEST_F(SecurityAccessFixture, I_9_2_NRC36_NonStatic)
{
    SCOPED_TRACE("I_9_2_NRC36_NonStatic");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_9_1_NRC35(*this, false); });
    EXPECT_NO_FATAL_FAILURE(General_KeyNok_OverLimit(*this, false, seed));
}

// sendKey received, sub-function doesn't match seedRequest (yy <> xx+1)
// => NRC 0x24, Att_Cnt++ for sub-function xx (seedRequest)
static void General_WrongId_SendKey(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("General_WrongId_SendKey");
    // sub-function doesn't match seedRequest
    const auto id = !staticCase ? g_staticSeedId : g_nonStaticSeedId;
    const auto key = GenerateKey();
    const auto msg = SecurityAccessRequest(MsgType::SendKey, id, key);
    const auto nrc = 0x24;
    for (auto i = 0; i + 1 != g_attCntLimit; i++) {
        EXPECT_NO_FATAL_FAILURE(RequestWithNRCExpected(fixture, msg, nrc));
    }
}

static ByteVector I_9_3_NRC24(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_9_3_NRC24");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_9_Start(fixture, staticCase); });
    EXPECT_NO_FATAL_FAILURE(General_WrongId_SendKey(fixture, staticCase));
    return seed;
}

TEST_F(SecurityAccessFixture, I_9_3_NRC24_Static)
{
    SCOPED_TRACE("I_9_3_NRC24_Static");
    EXPECT_NO_FATAL_FAILURE(I_9_3_NRC24(*this, true));
}

TEST_F(SecurityAccessFixture, I_9_3_NRC24_NonStatic)
{
    SCOPED_TRACE("I_9_3_NRC24_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_9_3_NRC24(*this, false));
}

TEST_F(SecurityAccessFixture, I_9_2_NRC24_NRC36_Static)
{
    SCOPED_TRACE("I_9_2_NRC24_NRC36_Static");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_9_3_NRC24(*this, true); });
    EXPECT_NO_FATAL_FAILURE(General_KeyNok_OverLimit(*this, true, seed));
}

TEST_F(SecurityAccessFixture, I_9_2_NRC24_NRC36_NonStatic)
{
    SCOPED_TRACE("I_9_2_NRC24_NRC36_NonStatic");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_9_3_NRC24(*this, false); });
    EXPECT_NO_FATAL_FAILURE(General_KeyNok_OverLimit(*this, false, seed));
}

// sendKey received, message length NOK
// => NRC 0x13, Att_Cnt++ for sub-function xx (seedRequest)
static void General_WrongLength_Key(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("General_WrongLength_Key");
    // message length NOK
    const auto id = staticCase ? g_staticSeedId : g_nonStaticSeedId;
    const auto msg = SecurityAccessRequest(MsgType::SendKey, id, {'z'});
    const auto nrc = 0x13;
    for (auto i = 0; i + 1 != g_attCntLimit; i++) {
        EXPECT_NO_FATAL_FAILURE(RequestWithNRCExpected(fixture, msg, nrc));
    }
}

static ByteVector I_9_4_NRC13(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_9_4_NRC13");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_9_Start(fixture, staticCase); });
    EXPECT_NO_FATAL_FAILURE(General_WrongLength_Key(fixture, staticCase));

    return seed;
}

TEST_F(SecurityAccessFixture, I_9_4_NRC13_Static)
{
    SCOPED_TRACE("I_9_4_NRC13_Static");
    EXPECT_NO_FATAL_FAILURE(I_9_4_NRC13(*this, true));
}

TEST_F(SecurityAccessFixture, I_9_4_NRC13_NonStatic)
{
    SCOPED_TRACE("I_9_4_NRC13_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_9_4_NRC13(*this, false));
}

TEST_F(SecurityAccessFixture, I_9_2_NRC13_NRC36_Static)
{
    SCOPED_TRACE("I_9_2_NRC13_NRC36_Static");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_9_4_NRC13(*this, true); });
    EXPECT_NO_FATAL_FAILURE(General_KeyNok_OverLimit(*this, true, seed));
}

TEST_F(SecurityAccessFixture, I_9_2_NRC13_NRC36_NonStatic)
{
    SCOPED_TRACE("I_9_2_NRC13_NRC36_NonStatic");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_9_4_NRC13(*this, false); });
    EXPECT_NO_FATAL_FAILURE(General_KeyNok_OverLimit(*this, false, seed));
}

// DiagnosticSessionControl accepted or session timeout occurs
// => Start appropriate diagnostic session.
static void I_9_5_SessionChange(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_9_5_SessionChange");
    EXPECT_NO_FATAL_FAILURE(I_9_Start(fixture, staticCase));
    EXPECT_TRUE(fixture.mock_processor_.IsLocked());
    EXPECT_NO_FATAL_FAILURE(General_SessionChange(fixture, staticCase));
}

TEST_F(SecurityAccessFixture, I_9_5_Static)
{
    SCOPED_TRACE("I_9_5_Static");
    EXPECT_NO_FATAL_FAILURE(I_9_5_SessionChange(*this, true));
}

TEST_F(SecurityAccessFixture, I_9_5_NonStatic)
{
    SCOPED_TRACE("I_9_5_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_9_5_SessionChange(*this, false));
}

// general negative response code
// similar to case I_4_5 above, but the starting point is different
TEST_F(SecurityAccessFixture, I_9_6_GeneralNRC7F_Static)
{
    SCOPED_TRACE("I_9_6_GeneralNRC7F_Static");
    EXPECT_NO_FATAL_FAILURE(I_9_Start(*this, true));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC7F(*this));
}

TEST_F(SecurityAccessFixture, I_9_6_GeneralNRC7F_NonStatic)
{
    SCOPED_TRACE("I_9_6_GeneralNRC7F_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_9_Start(*this, false));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC7F(*this));
}

TEST_F(SecurityAccessFixture, I_9_6_GeneralNRC13_Static)
{
    SCOPED_TRACE("I_9_6_GeneralNRC13_Static");
    EXPECT_NO_FATAL_FAILURE(I_9_Start(*this, true));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC13(*this));
}

TEST_F(SecurityAccessFixture, I_9_6_GeneralNRC13_NonStatic)
{
    SCOPED_TRACE("I_9_6_GeneralNRC13_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_9_Start(*this, false));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC13(*this));
}

TEST_F(SecurityAccessFixture, I_9_6_GeneralNRC12_Static)
{
    SCOPED_TRACE("I_9_6_GeneralNRC12_Static");
    EXPECT_NO_FATAL_FAILURE(I_9_Start(*this, true));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC12(*this));
}

TEST_F(SecurityAccessFixture, I_9_6_GeneralNRC12_NonStatic)
{
    SCOPED_TRACE("I_9_6_GeneralNRC12_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_9_Start(*this, false));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC12(*this));
}

TEST_F(SecurityAccessFixture, I_9_6_GeneralNRC7E_Static)
{
    SCOPED_TRACE("I_9_6_GeneralNRC7E_Static");
    EXPECT_NO_FATAL_FAILURE(I_9_Start(*this, true));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC7E(*this));
}

TEST_F(SecurityAccessFixture, I_9_6_GeneralNRC7E_NonStatic)
{
    SCOPED_TRACE("I_9_6_GeneralNRC7E_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_9_Start(*this, false));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC7E(*this));
}

// Starting point for all cases of transition 10:
// One security level unlocked. Seed sent, waiting for key (end of transition 8).
static ByteVector I_10_Start(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_10_Start");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_8(fixture, staticCase); });
    return seed;
}

// requestSeed received, requested level is unlocked.
// => positive response with zero seed
TEST_F(SecurityAccessFixture, I_10_1_Static)
{
    SCOPED_TRACE("I_10_1_Static");
    EXPECT_NO_FATAL_FAILURE(I_10_Start(*this, true));
    EXPECT_NO_FATAL_FAILURE(General_SeedRequestUnlocked(*this, true));
}

TEST_F(SecurityAccessFixture, I_10_1_NonStatic)
{
    SCOPED_TRACE("I_10_1_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_10_Start(*this, false));
    EXPECT_NO_FATAL_FAILURE(General_SeedRequestUnlocked(*this, false));
}

// sendKey received, everything OK
// => Att_Cnt = 0 (if applicable)
// => Lock currently unlocked security level
// => Unlock security level for subfunction xx (newly requested)
// => If Static_Seed == True then clear generated seed
// => Transmit positive response
static void I_10_2(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_10_2");
    ByteVector seed{};
    // the other way around here, because second argument of I_10_Start
    // specifies which level is currently unlocked already
    // so if we are about to unlock static, then it shouldn't be unlocked already
    EXPECT_NO_FATAL_FAILURE({ seed = I_10_Start(fixture, !staticCase); });
    // try unlocking new level
    EXPECT_NO_FATAL_FAILURE(General_KeyOk(fixture, staticCase, seed));
}

TEST_F(SecurityAccessFixture, I_10_2_Static)
{
    SCOPED_TRACE("I_10_2_Static");
    EXPECT_NO_FATAL_FAILURE(I_10_2(*this, true));
}

TEST_F(SecurityAccessFixture, I_10_2_NonStatic)
{
    SCOPED_TRACE("I_10_2_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_10_2(*this, false));
}

// sendKey received, key NOK, Att_Cnt+1<Att_Cnt_Limit
// => NRC 0x35
static ByteVector I_10_3_NRC35(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_10_3_NRC35");
    ByteVector seed{};
    // the other way around here, because unlocked level shouldn't be
    // the same as we are about to unlock
    EXPECT_NO_FATAL_FAILURE({ seed = I_10_Start(fixture, !staticCase); });
    // try unlocking new level
    EXPECT_NO_FATAL_FAILURE(General_KeyNok_UnderLimit(fixture, staticCase, seed));
    return seed;
}

TEST_F(SecurityAccessFixture, I_10_3_Static)
{
    SCOPED_TRACE("I_10_3_Static");
    EXPECT_NO_FATAL_FAILURE(I_10_3_NRC35(*this, true));
}

TEST_F(SecurityAccessFixture, I_10_3_NonStatic)
{
    SCOPED_TRACE("I_10_3_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_10_3_NRC35(*this, false));
}

// sendKey received, key NOK, Att_Cnt+1>=Att_Cnt_Limit
// => NRC 0x36
static void I_10_4_NRC36(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_10_4_NRC36");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_10_3_NRC35(fixture, staticCase); });
    EXPECT_NO_FATAL_FAILURE(General_KeyNok_OverLimit(fixture, staticCase, seed));
}

TEST_F(SecurityAccessFixture, I_10_4_Static)
{
    SCOPED_TRACE("I_10_4_Static");
    EXPECT_NO_FATAL_FAILURE(I_10_4_NRC36(*this, true));
}

TEST_F(SecurityAccessFixture, I_10_4_NonStatic)
{
    SCOPED_TRACE("I_10_4_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_10_4_NRC36(*this, false));
}

// sendKey received, wrong sub-function (yy <> xx+1)
// => NRC 0x24
static ByteVector I_10_5_NRC24(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_10_5_NRC24");
    ByteVector seed{};
    // the other way around here, because unlocked level shouldn't be
    // the same as we are about to unlock
    EXPECT_NO_FATAL_FAILURE({ seed = I_10_Start(fixture, !staticCase); });
    // try unlocking with wrong id
    EXPECT_NO_FATAL_FAILURE(General_WrongId_SendKey(fixture, staticCase));
    return seed;
}

TEST_F(SecurityAccessFixture, I_10_5_Static)
{
    SCOPED_TRACE("I_10_5_Static");
    EXPECT_NO_FATAL_FAILURE(I_10_5_NRC24(*this, true));
}

TEST_F(SecurityAccessFixture, I_10_5_NonStatic)
{
    SCOPED_TRACE("I_10_5_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_10_5_NRC24(*this, false));
}

static void I_10_4_NRC24_NRC36(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_10_4_NRC24_NRC36");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_10_5_NRC24(fixture, staticCase); });
    EXPECT_NO_FATAL_FAILURE(General_KeyNok_OverLimit(fixture, staticCase, seed));
}

TEST_F(SecurityAccessFixture, I_10_4_NRC24_NRC36_Static)
{
    SCOPED_TRACE("I_10_4_NRC24_NRC36_Static");
    EXPECT_NO_FATAL_FAILURE(I_10_4_NRC24_NRC36(*this, true));
}

TEST_F(SecurityAccessFixture, I_10_4_NRC24_NRC36_NonStatic)
{
    SCOPED_TRACE("I_10_4_NRC24_NRC36_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_10_4_NRC24_NRC36(*this, false));
}

// sendKey received, message length NOK
// => NRC 0x13
static ByteVector I_10_6_NRC13(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_10_6_NRC13");
    ByteVector seed{};
    // the other way around here, because unlocked level shouldn't be
    // the same as we are about to unlock
    EXPECT_NO_FATAL_FAILURE({ seed = I_10_Start(fixture, !staticCase); });
    // try unlocking
    EXPECT_NO_FATAL_FAILURE(General_WrongLength_Key(fixture, staticCase));
    return seed;
}

TEST_F(SecurityAccessFixture, I_10_6_Static)
{
    SCOPED_TRACE("I_10_6_Static");
    EXPECT_NO_FATAL_FAILURE(I_10_6_NRC13(*this, true));
}

TEST_F(SecurityAccessFixture, I_10_6_NonStatic)
{
    SCOPED_TRACE("I_10_6_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_10_6_NRC13(*this, false));
}

static void I_10_4_NRC13_NRC36(SecurityAccessFixture& fixture, const bool staticCase)
{
    SCOPED_TRACE("I_10_4_NRC13_NRC36");
    ByteVector seed{};
    EXPECT_NO_FATAL_FAILURE({ seed = I_10_6_NRC13(fixture, staticCase); });
    EXPECT_NO_FATAL_FAILURE(General_KeyNok_OverLimit(fixture, staticCase, seed));
}

TEST_F(SecurityAccessFixture, I_10_4_NRC13_NRC36_Static)
{
    SCOPED_TRACE("I_10_4_NRC13_NRC36_Static");
    EXPECT_NO_FATAL_FAILURE(I_10_4_NRC13_NRC36(*this, true));
}

TEST_F(SecurityAccessFixture, I_10_4_NRC13_NRC36_NonStatic)
{
    SCOPED_TRACE("I_10_4_NRC13_NRC36_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_10_4_NRC13_NRC36(*this, false));
}

// general negative response code
TEST_F(SecurityAccessFixture, I_10_7_GeneralNRC7F_Static)
{
    SCOPED_TRACE("I_10_7_GeneralNRC7F_Static");
    EXPECT_NO_FATAL_FAILURE(I_10_Start(*this, true));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC7F(*this));
}

TEST_F(SecurityAccessFixture, I_10_7_GeneralNRC7F_NonStatic)
{
    SCOPED_TRACE("I_10_7_GeneralNRC7F_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_10_Start(*this, false));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC7F(*this));
}

TEST_F(SecurityAccessFixture, I_10_7_GeneralNRC13_Static)
{
    SCOPED_TRACE("I_10_7_GeneralNRC13_Static");
    EXPECT_NO_FATAL_FAILURE(I_10_Start(*this, true));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC13(*this));
}

TEST_F(SecurityAccessFixture, I_10_7_GeneralNRC13_NonStatic)
{
    SCOPED_TRACE("I_10_7_GeneralNRC13_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_10_Start(*this, false));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC13(*this));
}

TEST_F(SecurityAccessFixture, I_10_7_GeneralNRC12_Static)
{
    SCOPED_TRACE("I_10_7_GeneralNRC12_Static");
    EXPECT_NO_FATAL_FAILURE(I_10_Start(*this, true));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC12(*this));
}

TEST_F(SecurityAccessFixture, I_10_7_GeneralNRC12_NonStatic)
{
    SCOPED_TRACE("I_10_7_GeneralNRC12_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_10_Start(*this, false));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC12(*this));
}

TEST_F(SecurityAccessFixture, I_10_7_GeneralNRC7E_Static)
{
    SCOPED_TRACE("I_10_7_GeneralNRC7E_Static");
    EXPECT_NO_FATAL_FAILURE(I_10_Start(*this, true));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC7E(*this));
}

TEST_F(SecurityAccessFixture, I_10_7_GeneralNRC7E_NonStatic)
{
    SCOPED_TRACE("I_10_7_GeneralNRC7E_NonStatic");
    EXPECT_NO_FATAL_FAILURE(I_10_Start(*this, false));
    EXPECT_NO_FATAL_FAILURE(General_7_5_NRC7E(*this));
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
