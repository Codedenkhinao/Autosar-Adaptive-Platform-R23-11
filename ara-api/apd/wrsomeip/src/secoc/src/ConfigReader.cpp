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

#include <iostream>
#include <fstream>
#include <string>
#include <wrsomeip/someipLogger.h>
#include "ConfigReader.h"

/////////////////////////temporary definitions ... to be replaced with values from json
/*secoc configurations - based on PDU to be secured*/
/* Authentication Algorithm*/
ara::crypto::crypt::DummySigner signer;
ara::crypto::crypt::DummyVerifier verifier;
ara::crypto::crypt::DummySigner signer1;
ara::crypto::crypt::DummyVerifier verifier1;

/* freshness value source */

/* Other information - Data Id and max verify attempts */

std::uint16_t maxVerifyAttempts = 2u;

namespace ara
{
namespace com
{
namespace secoc
{
/// @brief Reads secoc relevant configurations from wrsomeip.json file
///
/// Reads secoc relevant information from the configuration file (wrsomeip.json)
/// and populates instances of PduContext and ChannelContext
///
/// @uptrace{SWS_CM_90108, 0fc875e678e5a954f436816cdbb704d85fc8369c}
/// @uptrace{SWS_CM_90109, 68728c6f41d544102e3bdc535b15513a4254ba84}
/// @uptrace{SWS_CM_90115, 4eeb785ab972517753d1ae018f96ad437078648b}
/// @uptrace{SWS_CM_90116, 684061cdce3c780a27a2e99ddd6754274b55c152}
/// @uptrace{SWS_CM_90110, baf76b02452d767caace6295e2189415e7a1caf6}

SecocConfigurations::SecocConfigurations()
{
    const char* pCfgPath = getenv(WRSOMEIP_ENV_CONFIG_PATH);
    SOMEIP_LOG(SOMEIP_LOG_INFO, "SECOC |   Loading configuration from %s", pCfgPath);
    loadConfigurations(pCfgPath);

    SOMEIP_LOG(SOMEIP_LOG_INFO, "SECOC |   Configuration load complete - new size of mapMsgIdToSecocConfig");
}

SecocConfigurations::~SecocConfigurations()
{ }

void SecocConfigurations::loadConfigurations(const char* pConfigPath)
{
    int fd = open(pConfigPath, O_RDONLY);

    if (fd < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SECOC |   Failed to open file %s !", pConfigPath);
        return;
    }

    size_t initialPosition = lseek(fd, 0, SEEK_CUR);

    if (initialPosition == (off_t)-1) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SECOC |   Failed to seek current position of file %s, errno  !", pConfigPath);
        close(fd);
        return;
    }

    size_t fileSize = lseek(fd, 0, SEEK_END);

    if (fileSize == (off_t)-1) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SECOC |   Failed to acquire size of file %s, errno  !", pConfigPath);
        close(fd);
        return;
    }

    initialPosition = lseek(fd, initialPosition, SEEK_SET);

    if (initialPosition == (off_t)-1) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SECOC |   Failed to seek to beginning of file %s, errno  !", pConfigPath);
        (void)close(fd);
        return;
    }

    char* pJsonContent = static_cast<char*>(malloc((size_t)fileSize));

    if (pJsonContent == nullptr) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SECOC |   Could not alloc memory for json content buffer!");
        (void)close(fd);
        return;
    }

    size_t readStatus = read(fd, pJsonContent, (size_t)fileSize);

    (void)close(fd);

    if (readStatus < fileSize) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SECOC |   Failed to read the file %s with status %lu, errno  !",
            pConfigPath,
            readStatus);
        free(pJsonContent);
        return;
    }

    json_error_t error; /* json error */
    json_t* pJsonRoot = json_loads(pJsonContent, JSON_DISABLE_EOF_CHECK, &error);
    free(pJsonContent);

    if (pJsonRoot == nullptr) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SECOC |   JSON content error: on line %d: %s\n", error.line, error.text);
        return;
    }

    SOMEIP_LOG(SOMEIP_LOG_INFO, "SECOC |   Successfuly loaded someip configuration from %s", pConfigPath);

    if (!json_is_object(pJsonRoot)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SECOC |   JSON content error: root is not an object\n");
        json_decref(pJsonRoot);
        return;
    }

    // load the configurations
    loadEventInfo(pJsonRoot);
    loadChannelInfo(pJsonRoot);

    json_decref(pJsonRoot);
    return;
}

void SecocConfigurations::loadChannelInfo(const struct json_t* pJsonRoot)
{
    json_t* pChannelSecocRoot = json_object_get(pJsonRoot, CHANNEL_SECOC_CONFIG);
    json_t* pChannels = json_object_get(pChannelSecocRoot, COMM_CONNECTORS);
    if (json_is_array(pChannels)) {
        uint32_t nrChannels = json_array_size(pChannels);
        //        SOMEIP_LOG(SOMEIP_LOG_INFO, "SECOC |   Start Loading channel info- number of channels - %d",
        //        nrChannels);
        for (uint16_t i = 0; i < nrChannels; i++) {
            json_t* pChannel = json_array_get(pChannels, i);
            json_t* pPort = json_object_get(pChannel, PORT);
            if (json_is_number(pPort)) {
                uint32_t commPort = json_integer_value(pPort);
                json_t* pSecocCfgs = json_object_get(pChannel, UDP_SECOC_CONFIG);

                if (json_is_array(pSecocCfgs)) {
                    uint32_t nrCfgs = json_array_size(pSecocCfgs);
                    //                    SOMEIP_LOG(SOMEIP_LOG_INFO, "SECOC |   number of secoc configs - %d", nrCfgs);
                    for (uint16_t j = 0; j < nrCfgs; j++) {
                        json_t* pSecoc = json_array_get(pSecocCfgs, j);

                        if (json_is_object(pSecoc)) {
                            json_t* pAuthenticatorLength = json_object_get(pSecoc, AUTHENTICATOR_LENGTH);
                            json_t* pAuthenticatorTxLength = json_object_get(pSecoc, AUTH_TX_LENGTH);
                            json_t* pFreshnessId = json_object_get(pSecoc, FRESHNESS_ID);
                            json_t* pFreshnessTxLength = json_object_get(pSecoc, FRESHNESS_TX_LENGTH);

                            if (json_is_number(pAuthenticatorLength) && json_is_number(pAuthenticatorTxLength)
                                && json_is_number(pFreshnessId) && json_is_number(pFreshnessTxLength)) {
                                uint16_t authenticatorLength = (uint16_t)(json_integer_value(pAuthenticatorLength));
                                uint16_t authTxLength = (uint16_t)json_integer_value(pAuthenticatorTxLength);
                                uint8_t freshnessId = (uint8_t)json_integer_value(pFreshnessId);
                                uint8_t freshnessTxLength = (uint8_t)json_integer_value(pFreshnessTxLength);
                                std::shared_ptr<ara::com::secoc::Runtime> rt = ara::com::secoc::Runtime::GetRuntime();
                                rt->AddChannelContext(
                                    commPort, authenticatorLength, authTxLength, freshnessId, freshnessTxLength);
                                //                                SOMEIP_LOG(SOMEIP_LOG_INFO, "SECOC |   Creating
                                //                                channel context and adding to map");
                            }
                        }
                    }
                }
            }
        }
    }
}

void SecocConfigurations::loadEventInfo(const struct json_t* pJsonRoot)
{
    json_t* pServices;

    pServices = json_object_get(pJsonRoot, SERVICES);
    if (json_is_array(pServices)) {
        uint32_t nrServices = json_array_size(pServices);

        for (size_t i = 0; i < nrServices; i++) {
            uint32_t serviceId = 0;
            json_t* pService = json_object_get(json_array_get(pServices, i), SERVICE);
            if (json_is_string(pService)) {
                serviceId = GetValue(pService);
            } else {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "SECOC |   Failed to parse services !");
                return;
            }

            uint32_t nrEvgr = 0;

            json_t* pEvents = json_object_get(json_array_get(pServices, i), EVENTS);
            json_t* pEventGroups = json_object_get(json_array_get(pServices, i), EVENT_GROUPS);
            json_t* pMethods = json_object_get(json_array_get(pServices, i), METHODS);

            if (json_is_array(pEvents)) {

                /* events */
                uint32_t nrEvents = json_array_size(pEvents);

                for (size_t j = 0; j < nrEvents; j++) {
                    ReadSecocConfig(serviceId, json_array_get(pEvents, j));
                }

            } else {
                if (json_is_array(pEvents)) {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR,
                        "SECOC |   Failed to parse services eventgroups "
                        "multicast port !");
                    return;
                } else if (json_is_array(pEventGroups)) {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR,
                        "SECOC |   Failed to parse services eventgroups "
                        "multicast port !");
                    return;
                } else {
                    /* Everything is ok */
                }
            }
            if (json_is_array(pMethods)) {
                /* for each method */
                uint32_t nrMethods = json_array_size(pMethods);
                for (uint32_t nMethodCtr = 0; nMethodCtr < nrMethods; nMethodCtr++) {
                    // for each method read configurations
                    ReadSecocConfig(serviceId, json_array_get(pMethods, nMethodCtr));
                }
            }
        }
    }
    return;
}

void SecocConfigurations::ReadSecocConfig(uint16_t serviceId, json_t* pServiceElement)
{
    uint32_t elementId;
    json_t* pSecoc;

    // read secoc information for the event
    json_t* pEvent = json_object_get(pServiceElement, EVENT);
    if (json_is_string(pEvent)) {
        elementId = GetValue(pEvent);
    } else {
        json_t* pMethod = json_object_get(pServiceElement, METHOD);
        if (json_is_string(pMethod)) {
            elementId = GetValue(pMethod);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "SECOC | Failed to get event id !");
            return;
        }
    }

    pSecoc = json_object_get(pServiceElement, SECOC_CONFIG);
    if (json_is_object(pSecoc)) {
        json_t* pDataId = json_object_get(pSecoc, DATAID);
        json_t* pAuthenticatorLength = json_object_get(pSecoc, AUTHENTICATOR_LENGTH);
        json_t* pAuthenticatorTxLength = json_object_get(pSecoc, AUTH_TX_LENGTH);
        json_t* pFreshnessLength = json_object_get(pSecoc, FRESHNESS_LENGTH);
        json_t* pFreshnessTxLength = json_object_get(pSecoc, FRESHNESS_TX_LENGTH);

        if (json_is_number(pDataId) && json_is_number(pAuthenticatorLength) && json_is_number(pAuthenticatorTxLength)
            && json_is_number(pFreshnessLength) && json_is_number(pFreshnessTxLength)) {
            // populate data
            uint32_t nDataId = json_integer_value(pDataId);

            // create message id
            uint32_t nMsgId = (serviceId << 15) | elementId;
            // for creating pdu context - buffer
            uint16_t authenticatorLength = (uint16_t)(json_integer_value(pAuthenticatorLength));
            ara::com::secoc::DataId dataID{nDataId, 32u};

            // need to do a get for signer, verifier and freshnesssource before creating PDU context
            std::shared_ptr<ara::com::secoc::Runtime> rt = ara::com::secoc::Runtime::GetRuntime();
            json_t* pFreshnessId = json_object_get(pSecoc, FRESHNESS_ID);

            /*Need to decided which source to be used based on id received in configurations - TBD */
            auto freshness = std::make_unique<ara::com::secoc::CounterBasedFreshness>(json_integer_value(pFreshnessId));
            rt->CreatePduContext(nMsgId,
                dataID,
                signer,
                verifier,
                std::move(freshness),
                authenticatorLength,
                (uint16_t)json_integer_value(pAuthenticatorTxLength),
                (uint8_t)json_integer_value(pFreshnessTxLength),
                (uint16_t)maxVerifyAttempts);

            //            SOMEIP_LOG(SOMEIP_LOG_INFO,
            //                "SECOC |   Pdu context created - MsgId- %u, Service Id - %x, Event id - %x ",
            //                nMsgId,
            //                serviceId,
            //                elementId);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_INFO, "SECOC |   Reading config - Secoc config found is incorrect ");
        }
    } else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SECOC |   No secoc config for this service element ! id - %x ", elementId);
    }
}

uint32_t SecocConfigurations::GetValue(const struct json_t* pJsonObj)
{
    return (uint32_t)strtol(json_string_value(pJsonObj), nullptr, 0);
}

}  // namespace secoc
}  // namespace com
}  // namespace ara
