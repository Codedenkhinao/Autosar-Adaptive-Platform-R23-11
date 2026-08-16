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

#include <array>
#include <memory>

#include <counter_based_freshness.h>
#include <crypto/crypt/dummysigner.h>
#include <crypto/crypt/dummyverifier.h>
#include <runtime.h>
#include <pdu_context.h>
#include <protocol.h>
#include <wrsomeip/someipLogger.h>

extern "C" {

void secoc_wrapper_init(SERVICE_APPLICATION* App)
{
    auto rt = ara::com::secoc::Runtime::GetRuntime();
    rt->Initialize(App);
    return;
}

bool secoc_is_msg_secured(uint16_t serviceId, uint16_t eventId, uint32_t commPort)
{
    auto rt = ara::com::secoc::Runtime::GetRuntime();
    return rt->IsMsgSecured(serviceId, eventId, commPort);
}

uint32_t secoc_wrapper_getHeaderSize(const uint16_t serviceId, const uint16_t eventId)
{
    auto rt = ara::com::secoc::Runtime::GetRuntime();
    return rt->GetSecOcHeaderSize(serviceId, eventId);
}

bool secoc_wrapper_authenticate(uint16_t serviceId,
    uint16_t eventId,
    uint8_t* pAuthPdu,
    uint32_t authPduLength,
    uint8_t* pSecPdu,
    uint32_t* secPduLength)
{

    SOMEIP_LOG(SOMEIP_LOG_INFO,
        "SECOC |   Authenticating - serviceId %x, eventId %x, Pdu length - %d ",
        serviceId,
        eventId,
        authPduLength);

    bool bAuthStatus = false;

    // create message id
    uint32_t msgId = 0;
    msgId = (serviceId << 15) | eventId;

    auto rt = ara::com::secoc::Runtime::GetRuntime();
    auto context = rt->GetPduContext(msgId);

    if (NULL != context) {
        SOMEIP_LOG(SOMEIP_LOG_INFO, "SECOC |   Authenticating - Pdu context found");
        // Provide container for AuthenticPdu and secured pdu
        ara::com::secoc::Protocol::SecuredPdu secPDU = ara::core::MakeSpan(pSecPdu, (*secPduLength));
        ara::com::secoc::Protocol::AuthenticPdu authPDU = ara::core::MakeSpan(pAuthPdu, authPduLength);

        auto pr = rt->GetProtocol();
        std::error_code error_code = pr->Authenticate(authPDU, *context, secPDU);
        for (int tmpCtr = 0; tmpCtr < secPDU.size(); tmpCtr++) {
            SOMEIP_LOG(SOMEIP_LOG_INFO,
                "SECOC |   Authenticating - Secured pdu Byte number - %d, Byte value %x ",
                tmpCtr,
                secPDU[tmpCtr]);
        }

        if (!error_code) {
            // secPDU is valid
            (*secPduLength) = secPDU.size();
            std::copy(secPDU.begin(), secPDU.end(), pSecPdu);
            SOMEIP_LOG(
                SOMEIP_LOG_INFO, "SECOC |   Authentication successful - Secured Pdu length - %d ", *secPduLength);
            bAuthStatus = true;
        } else {
            SOMEIP_LOG(SOMEIP_LOG_INFO, "SECOC |   Authentication failed - Secured Pdu length - %d", *secPduLength);
            bAuthStatus = false;
        }
    } else {
        SOMEIP_LOG(SOMEIP_LOG_INFO, "SECOC |   PDU Context not found for the message %d", msgId);
        bAuthStatus = true;
    }
    return bAuthStatus;
}

bool secoc_wrapper_verify(uint16_t serviceId,
    uint16_t eventId,
    uint8_t* pSecPdu,
    uint32_t secPduLength,
    uint8_t* pAuthPdu,
    uint32_t* authPduLength)
{
    SOMEIP_LOG(SOMEIP_LOG_INFO,
        "SECOC |   Verifying - serviceId %x, eventId %x, Pdu length - %d ",
        serviceId,
        eventId,
        secPduLength);

    std::shared_ptr<ara::com::secoc::Runtime> rt = ara::com::secoc::Runtime::GetRuntime();
    // create message id
    uint32_t msgId = 0;
    msgId = (serviceId << 15) | eventId;
    std::shared_ptr<ara::com::secoc::PduContext> context = rt->GetPduContext(msgId);

    ara::com::secoc::Protocol::AuthenticPdu authPDU = ara::core::MakeSpan(pAuthPdu, (*authPduLength));
    ara::com::secoc::Protocol::SecuredPdu secPDU = ara::core::MakeSpan(pSecPdu, secPduLength);

    std::shared_ptr<ara::com::secoc::Protocol> pr = rt->GetProtocol();
    std::error_code error_code = pr->Verify(secPDU, *context, authPDU);

    if (!error_code) {
        (*authPduLength) = authPDU.size();
        std::copy(authPDU.begin(), authPDU.end(), pAuthPdu);
        SOMEIP_LOG(SOMEIP_LOG_INFO, "SECOC |   Verified successfully - AuthPdu length - %d", *authPduLength);
        return true;
    } else {
        SOMEIP_LOG(SOMEIP_LOG_INFO, "SECOC |   Verification failed - AuthPdu length - %d", *authPduLength);
        return false;
    }
}

void secoc_wrapper_deinit()
{
    auto rt = ara::com::secoc::Runtime::GetRuntime();
    rt->DeInitialize();
    return;
}
}
