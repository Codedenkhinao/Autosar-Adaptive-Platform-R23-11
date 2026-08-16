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

#ifndef LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_CONFIG_H_
#define LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_CONFIG_H_

#include <counter_based_freshness.h>
#include <crypto/crypt/dummysigner.h>
#include <crypto/crypt/dummyverifier.h>
#include <runtime.h>
#include <pdu_context.h>
#include <protocol.h>

#include "jansson.h" /* for reading json configuration file */
#include <map>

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

// Secoc Configuration String Literals
constexpr char SERVICES[] = "services";
constexpr char SERVICE[] = "service";
constexpr char AUTHENTICATOR_LENGTH[] = "AuthenticatorLength";
constexpr char AUTH_TX_LENGTH[] = "AuthenticatorTxLength";
constexpr char EVENTS[] = "events";
constexpr char EVENT[] = "event";
constexpr char METHODS[] = "methods";
constexpr char METHOD[] = "method";
constexpr char EVENT_GROUPS[] = "eventgroups";
constexpr char EVENT_GROUP[] = "eventgroup";
constexpr char SECOC_CONFIG[] = "secoc_config";
constexpr char DATAID[] = "dataid";
constexpr char FRESHNESS_LENGTH[] = "FreshnessValueLength";
constexpr char FRESHNESS_TX_LENGTH[] = "FreshnessValueTxLength";
constexpr char FRESHNESS_ID[] = "FreshnessId";
constexpr char CHANNEL_SECOC_CONFIG[] = "channel-secoc-config";
constexpr char COMM_CONNECTORS[] = "comm_connectors";
constexpr char PORT[] = "port";
constexpr char UDP_SECOC_CONFIG[] = "udp-secoc-configs";

class SecocConfigurations
{
    void loadEventInfo(const struct json_t* pJsonRoot);
    void loadChannelInfo(const struct json_t* pJsonRoot);
    uint32_t GetValue(const struct json_t* pJsonObj);
    void ReadSecocConfig(uint16_t serviceId, json_t* pServiceElement);

public:
    SecocConfigurations();
    ~SecocConfigurations();
    void loadConfigurations(const char* pConfigPath);
};

}  // namespace secoc
}  // namespace com
}  // namespace ara

#endif  // LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_CONFIG_H_
