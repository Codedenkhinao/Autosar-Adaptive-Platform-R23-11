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

#include "0x27_security_access.h"

#include <memory>
using std::make_unique;
using std::unique_ptr;
#include <thread>
using std::this_thread::sleep_for;
#include <chrono>
using namespace std::literals::chrono_literals;

#include "boost/property_tree/ptree.hpp"
using boost::property_tree::ptree;
#include "ara/core/optional.h"

#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "common/service_processor_with_sid.h"
using ara::diag::ServiceProcessorWithSid;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "dcm/conversation/conversation.h"
using ara::diag::dcm::conversation::Conversation;
#include "ara/diag/diagnostic_manager/securityaccess_proxy.h"
using GetSeedOutput = ::ara::diag::diagnostic_manager::SecurityAccess::GetSeedOutput;
using CompareKeyOutput = ::ara::diag::diagnostic_manager::SecurityAccess::CompareKeyOutput;
using ::ara::diag::KeyCompareResultType;
#include "dcm/service/registry/registry_collection.h"
using ara::diag::dcm::service::Registry;

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

SecurityAccess::SecurityAccess(const ptree& config)
    : ServiceProcessorWithSid("SecurityAccess", UdsServices::kSecurityAccess, config, false)
    , m_config(config)
    , m_subscriberId(Registry::Instance().sessions.Subscribe(
          [this](const SessionRegistry::ClientAddress /*addr*/,
              const ara::core::Optional<const SessionType> newSession) { OnSessionChange(newSession); }))
{ }

SecurityAccess::~SecurityAccess()
{
    if (m_subscriberId) {
        Registry::Instance().sessions.Unsubscribe(*m_subscriberId);
    }
}

void SecurityAccess::OnSessionChange(const ara::core::Optional<const SessionType> /*newSession*/)
{
    // DiagnosticSessionControl accepted or session timeout occured.
    // => Lock ECU
    m_unlockedLevel.reset();
}

ServiceProcessor::Response SecurityAccess::HandleMessage(const UdsMessageExt& request_message,
    Conversation& /*conversation*/)
{
    // subFunction optional has already been checked in CheckAndHandleMessage, so we can just use the value
    const auto subFunction = request_message.GetSubFunction().value_or(0);
    if (m_config.IsSubFunctionSupported(subFunction)) {
        auto payload = request_message.GetPayload();
        // skip sid and sub-function
        payload.erase(payload.begin(), payload.begin() + 2);

        if (subFunction % 2 == 1) {
            return HandleRequestSeedMessage(request_message, subFunction, payload);
        } else {
            return HandleSendKeyMessage(request_message, subFunction, payload);
        }
    }

    return {true, request_message.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported)};
}

/*
 * Constraints:
 * The following NRCs are not yet implemented:
 * - 0x22 (conditionsNotCorrect)
 * - 0x31 (requestOutOfRange)
 */
ServiceProcessor::Response SecurityAccess::HandleRequestSeedMessage(const UdsMessageExt& request_message,
    const uint8_t subFunction,
    const ByteVector& securityAccessDataRecord)
{
    auto config = m_config.GetConfigFor(subFunction);
    if (!config) {
        // sub-function (seedRequestId) not defined in config
        return {true, request_message.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported)};
    }
    const auto expectedSize = config->get().accessDataRecordSize.value_or(0);

    // Check Payload Size
    if (securityAccessDataRecord.size() != expectedSize) {
        return {true, request_message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat)};
    }

    // Check delay timer
    if (m_attCnt.load() == config->get().numFailedSecurityAccess.value()) {
        return {true, request_message.CreateNack(UdsNegativeResponseCode::kRequiredTimeDelayNotExpired)};
    }

    // Get proxy handle
    const auto& proxy = GetProxyFor(m_config.GetInstanceIdFor(subFunction));
    if (!IsServiceAvailable(proxy)) {
        return {true, request_message.CreateNack(UdsNegativeResponseCode::kNoResponseFromSubnetComponent)};
    }

    ByteVector payload{};
    payload.reserve(config->get().seedSize.value() + 1);

    const bool useStaticSeed = config->get().useStaticSeed.value();
    if (useStaticSeed && m_staticSeed[subFunction]) {
        for (const auto& e : *m_staticSeed[subFunction])
            payload.push_back(e);
    } else if (m_unlockedLevel && *m_unlockedLevel == subFunction) {
        for (unsigned i = 0; i != config->get().seedSize.value(); i++)
            payload.push_back(0);
    } else {
        // Forward request to the provider (via proxy)
        auto seedFuture = GetSeed(proxy, securityAccessDataRecord, {});
        auto seed = seedFuture.get().seed;
        if (seed.size() != config->get().seedSize.value()) {
            m_log.LogWarn() << "Got seed, which is " << seed.size() << " bytes long. Expected "
                            << config->get().seedSize.value();
        }
        for (const auto& e : seed)
            payload.push_back(e);
        if (useStaticSeed) {
            // remember the seed for follow-up requests
            m_staticSeed[subFunction] = std::move(seed);
        }
        // remember that the seed has been requested for this security level
        m_requestedSeedId = subFunction;
    }

    return {!request_message.ShouldSuppressPositiveResponse(), request_message.CreatePositiveResponse(payload)};
}

/*
 * Constraints:
 * The following NRCs are not yet implemented:
 * - 0x22 (conditionsNotCorrect)
 */
ServiceProcessor::Response SecurityAccess::HandleSendKeyMessage(const UdsMessageExt& request_message,
    const uint8_t subFunction,
    const ByteVector& securityKey)
{
    auto config = m_config.GetConfigFor(subFunction);
    if (!config) {
        // sub-function (seedRequestId) not defined in config
        return {true, request_message.CreateNack(UdsNegativeResponseCode::kSubFunctionNotSupported)};
    }

    // aka ISO "sub-function: yy == xx+1" check
    if (!m_requestedSeedId || (subFunction != *m_requestedSeedId + 1)) {

        // increment Att_Cnt for xx (requestSeed sub-function)
        if (m_requestedSeedId) {
            IncrementAttCnt(config->get().numFailedSecurityAccess.value());
        }
        // "sendKey" sub-function is received without first receiving a "requestSeed" request message.
        return {true, request_message.CreateNack(UdsNegativeResponseCode::kRequestSequenceError)};
    }

    const auto expectedSize = config->get().keySize.value();

    // Check Payload Size
    if (securityKey.size() != expectedSize) {
        IncrementAttCnt(config->get().numFailedSecurityAccess.value());
        return {true, request_message.CreateNack(UdsNegativeResponseCode::kIncorrectMessageLengthOrInvalidFormat)};
    }

    // Check delay timer
    if (m_attCnt.load() == config->get().numFailedSecurityAccess.value()) {
        return {true, request_message.CreateNack(UdsNegativeResponseCode::kRequiredTimeDelayNotExpired)};
    }

    // Get proxy handle
    const auto& proxy = GetProxyFor(m_config.GetInstanceIdFor(subFunction));

    if (!IsServiceAvailable(proxy)) {
        return {true, request_message.CreateNack(UdsNegativeResponseCode::kNoResponseFromSubnetComponent)};
    }

    // Forward request to the provider (via proxy)
    auto comparisonFuture = CompareKey(proxy, securityKey, {});
    auto comparisonResult = comparisonFuture.get().result;

    if (comparisonResult != KeyCompareResultType::kKeyValid) {
        IncrementAttCnt(config->get().numFailedSecurityAccess.value());
        if (m_attCnt.load() == config->get().numFailedSecurityAccess.value()) {
            // TODO: Actual timer will be added under AP-4144 (Security delay on boot)
            return {true, request_message.CreateNack(UdsNegativeResponseCode::kExceededNumberOfAttempts)};
        }

        return {true, request_message.CreateNack(UdsNegativeResponseCode::kInvalidKey)};
    }

    ByteVector payload{};

    m_attCnt = 0;
    m_requestedSeedId.reset();
    m_unlockedLevel = subFunction - 1;

    if (config->get().useStaticSeed.value()) {
        // clear generated seed
        m_staticSeed[subFunction - 1].reset();
    }

    return {!request_message.ShouldSuppressPositiveResponse(), request_message.CreatePositiveResponse(payload)};
}

unique_ptr<SecurityAccess::Proxy> SecurityAccess::GetProxyFor(
    const ara::core::Optional<ara::com::InstanceIdentifier> id)
{
    if (!id)
        return {};

    int attempts = 5;
    auto handles = Proxy::FindService(*id).ValueOrThrow();
    // TODO: Find out why the following workaround is needed.
    // For now: DON'T REMOVE! Everything stops working if the workaround is removed.
    // Probably some hidden bug (in ara::com / vsomeip?).
    while (handles.empty() && --attempts != 0) {
        sleep_for(200ms);
        handles = Proxy::FindService(*id).ValueOrThrow();
    }
    // for (auto it : handles) std::cout << "Instance " << static_cast<uint16_t>(it.GetInstanceId()) << " is
    // available\n";
    if (handles.empty())
        return {};

    return make_unique<Proxy>(handles[0]);
}

void SecurityAccess::IncrementAttCnt(const unsigned limit)
{
    auto curValue = m_attCnt.load();
    if (curValue != limit) {
        auto incValue = curValue + 1;
        if (m_attCnt.compare_exchange_strong(curValue, incValue)) {
            StoreAttCnt();
        }
    }
}

void SecurityAccess::StoreAttCnt()
{
    // Att_Cnt can be saved to NVM here.
    // Demonstrator doesn't support it at the moment though.
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
