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
#include <string>
#include <mutex>
#include <thread>

#include <runtime.h>
#include <protocol_impl.h>
#include <utils/utils.h>
#include <ConfigReader.h>
#include <wrsomeip/someipLogger.h>

namespace ara
{
namespace com
{
namespace secoc
{

/**
 * \brief Runtime pointer type
 */
using RuntimePointer = std::shared_ptr<Runtime>;

/**
 * \brief Protocol pointer type
 */
using ProtocolPointer = std::shared_ptr<Protocol>;

/**
 * \brief PduContext pointer type
 */
using PduContextPointer = std::shared_ptr<PduContext>;

RuntimePointer Runtime::runtimePtr;

static std::mutex instance_mutex;

Runtime::~Runtime()
{
    for (auto x : contextPointers_) {
        x.second.reset();
    }
    contextPointers_.clear();
    runtimePtr.reset();
}

RuntimePointer Runtime::GetRuntime()
{
    if (!runtimePtr) {
        TRACE("Runtime::GetRuntime() called");
        std::unique_lock<std::mutex> instance_lock{instance_mutex};
        if (runtimePtr) {
            // Another thread was quicker
            return runtimePtr;
        }
        runtimePtr = std::make_shared<Runtime>();
        instance_lock.unlock();
    }
    TRACE("runtimeptr: " << runtimePtr.get());
    return runtimePtr;
}

ProtocolPointer Runtime::GetProtocol() const
{
    TRACE("Runtime::GetProtocol() called");
    return std::shared_ptr<Protocol>(new ProtocolImpl);
}

PduContextPointer Runtime::CreatePduContext(uint32_t msgId,
    DataId data_id,
    ara::crypto::crypt::Signer& signer,
    ara::crypto::crypt::Verifier& verifier,
    std::unique_ptr<FreshnessSource> freshness_source,
    uint16_t authenticator_length,
    uint16_t authenticator_transmit_length,
    uint8_t freshness_transmit_length /*=64*/,
    std::uint16_t max_verify_attempts /*=0*/)
{
    TRACE("Runtime::CreatePduContext() called");

    auto iterator = contextPointers_.find(data_id.value);
    if (iterator != contextPointers_.end()) {
        return iterator->second;
    }

    auto pdu_context_ptr = std::make_shared<PduContext>(data_id,
        signer,
        verifier,
        std::move(freshness_source),
        authenticator_length,
        authenticator_transmit_length,
        freshness_transmit_length,
        max_verify_attempts);
    contextPointers_.insert(std::make_pair(msgId, pdu_context_ptr));
    return pdu_context_ptr;
}

PduContextPointer Runtime::GetPduContext(uint32_t msgId) const
{
    auto iterator = contextPointers_.find(msgId);
    if (iterator != contextPointers_.end()) {
        return iterator->second;
    } else {
        return nullptr;
    }
}

void Runtime::Initialize(SERVICE_APPLICATION* App)
{
    // Read configurations for Secoc
    SecocConfigurations config;
}

void Runtime::DeInitialize()
{
    // Clear configurations for Secoc
    contextPointers_.clear();
}

bool Runtime::IsMsgSecured(uint16_t serviceId, uint16_t eventId, uint32_t commPort)
{
    uint32_t msgId = 0;
    msgId = (serviceId << 15) | eventId;
    SOMEIP_LOG(SOMEIP_LOG_INFO,
        "SECOC |   Verifying if secoc is configured for msgId - %u serviceid - %x, eventid - %x ",
        msgId,
        serviceId,
        eventId);

    // create message id
    auto context = GetPduContext(msgId);

    if (nullptr != context) {
        SOMEIP_LOG(
            SOMEIP_LOG_INFO, "SECOC |   Secoc is required for service id - %x, eventid - %x ", serviceId, eventId);

        // check if channel has matching secoc configuration
        SOMEIP_LOG(SOMEIP_LOG_INFO, "SECOC |   Searching for channel config %d", commPort);
        auto range = ChannelContextPtrs_.equal_range(commPort);
        auto i = range.first;
        while (i != range.second) {
            // compare parameters
            if (i->second->MatchConfig(context->GetAuthenticatorLength(),
                    context->GetAuthenticatorTransmitLength(),
                    context->GetFreshnessSource().GetFreshnessId(),
                    context->GetFreshnessTransmitLength())) {
                break;
            }
            i++;
        }
        if (i != range.second) {
            return true;
        } else {
            SOMEIP_LOG(SOMEIP_LOG_INFO, "SECOC | configured for Msg but NO matching channel config");
            return false;
        }
    } else {
        SOMEIP_LOG(
            SOMEIP_LOG_INFO, "SECOC |   Secoc NOT required for service id - %x, eventid - %x ", serviceId, eventId);
        return false;
    }
}

void Runtime::AddChannelContext(uint32_t commPort,
    uint16_t authenticatorLength,
    uint16_t authTxLength,
    uint16_t freshnessLength,
    uint8_t freshnessTxLength)
{
    auto channel_context_ptr
        = std::make_shared<ChannelContext>(authenticatorLength, authTxLength, freshnessLength, freshnessTxLength);
    ChannelContextPtrs_.insert(std::make_pair(commPort, channel_context_ptr));
    SOMEIP_LOG(SOMEIP_LOG_INFO,
        "SECOC |   Context pointer added for port - %u Map size - %d",
        commPort,
        ChannelContextPtrs_.size());
    return;
}

uint32_t Runtime::GetSecOcHeaderSize(const uint16_t serviceId, const uint16_t eventId) const
{
    uint32_t msgId = (serviceId << 15) | eventId;
    auto context = GetPduContext(msgId);

    FreshnessSource& context_freshness = context->GetFreshnessSource();
    uint8_t freshness_byte_length = lengthInBitToByte<uint8_t>(context->GetFreshnessTransmitLength());
    uint16_t auth_trans_byte_length = lengthInBitToByte<uint16_t>(context->GetAuthenticatorTransmitLength());
    uint32_t needed_bytes = freshness_byte_length + auth_trans_byte_length;
    return needed_bytes;
}

} /* namespace secoc */
} /* namespace com */
} /* namespace ara */
