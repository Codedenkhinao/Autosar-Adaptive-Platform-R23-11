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

#ifndef LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_RUNTIME_H_
#define LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_RUNTIME_H_

#include <cstdint>
#include <map>
#include <memory>

#include <crypto/crypt/signer.h>
#include <crypto/crypt/verifier.h>
#include <crypto/span.h>
#include <wrsomeip/wrsomeip.h>
#include "data_id.h"
#include "freshness_source.h"
#include "pdu_context.h"
#include "channel_context.h"
#include "protocol.h"

namespace ara
{
namespace com
{
namespace secoc
{

/**
 * \brief Central access point for using the SecOC library.
 */
class Runtime
{

public:
    ~Runtime();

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

    using ChannelContextPointer = std::shared_ptr<ChannelContext>;

    using ChannelContextMap = std::multimap<uint32_t, ChannelContextPointer>;

    /**
     * \brief Provides access to the protocol engine which performs the core protocol operations.
     * \return Shared ownership pointer to the runtime instance.
     */
    static RuntimePointer GetRuntime();

    /**
     * \brief Provides access to the protocol engine which performs the core protocol operations.
     * \return Shared ownership pointer to the protocol instance.
     */
    ProtocolPointer GetProtocol() const;

    /**
     * \Provides previously created pdu context. Desinged for usage during the authentication and verification
     * \return Shared ownership pointer to the protocol instance.
     */
    PduContextPointer GetPduContext(uint32_t msgId) const;

    /**
     * \brief Creates a new PDU context.
     *
     * \details The PDU context acts as a data container providing all necessary information about one particular
     *          secured PDU and is therefore uniquely identifiable by the PDUs data id. The actual protocol operations
     *          will perform their tasks based on the information given with the respective context.
     *
     * \param data_id The data id of the PDU this context belongs to.
     * \param signer The signer to be used for authenticating PDUs.
     * \param verifier The verifier to be used for verifying the authenticity of PDUs.
     * \param freshness_source The freshness source to be used with this PDU.
     * \param mac_workspace Scratchpad memory to be use as a workspace for MAC generation. The client needs to make sure
     *          to provide enough memory to fit the complete MAC depending on the actual algorithm.
     * \param authenticator_transmit_length The length in bit of the authenticator to be transmitted.
     * \param freshness_transmit_length The length in bit of the freshness value to be transmitted.
     * \param max_verify_attempts The maximum number of verify attempts to be performed for this secured PDU.
     *
     * \return A shared pointer to the newly created PDU context.
     */
    PduContextPointer CreatePduContext(uint32_t msgId,
        DataId data_id,
        ara::crypto::crypt::Signer& signer,
        ara::crypto::crypt::Verifier& verifier,
        std::unique_ptr<FreshnessSource> freshness,
        uint16_t authenticator_length,
        uint16_t authenticator_transmit_length,
        uint8_t freshness_transmit_length = 64,
        uint16_t max_verify_attempts = 0);

    void Initialize(SERVICE_APPLICATION* App);

    void DeInitialize();

    bool IsMsgSecured(uint16_t serviceId, uint16_t eventId, uint32_t commPort);

    void AddChannelContext(uint32_t commPort,
        uint16_t authenticatorLength,
        uint16_t authTxLength,
        uint16_t freshnessLength,
        uint8_t freshnessTxLength);

    uint32_t GetSecOcHeaderSize(const uint16_t serviceId, const uint16_t eventId) const;

private:
    /**
     * \brief The one and only runtime pointer.
     */
    static RuntimePointer runtimePtr;

    /**
     * \brief Map holding all the protocol pointers.
     */
    std::map<uint64_t, PduContextPointer> contextPointers_;

    ChannelContextMap ChannelContextPtrs_;
};

/**
 * \brief Allow dynamic loading using dlopen by providing access to the runtime.
 */
extern "C" ara::com::secoc::Runtime::RuntimePointer GetRuntime();

}  // namespace secoc
}  // namespace com
}  // namespace ara

#endif  // LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_RUNTIME_H_
