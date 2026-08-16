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

#ifndef ARA_COM_E2E_PROFILE_WRAP_H
#define ARA_COM_E2E_PROFILE_WRAP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef int STATUS;

typedef struct e2econfig
{
    bool e2eEnabled;
    uint32_t e2eHeader;
    char* profile;
    uint32_t dataId;
    uint32_t headerOffset;
    uint32_t minDataLength;
    uint32_t maxDetaLength;
    uint32_t maxDeltaCounter;
} E2E_CONFIG;

void e2e_wrapper_protect(uint8_t* pData,
    uint32_t length,
    E2E_CONFIG _config,
    uint8_t* pNewData,
    uint64_t someipHeaderSize);

int e2e_wrapper_check(uint8_t* pData,
    uint32_t length,
    E2E_CONFIG _config,
    uint8_t* pCheckedData,
    uint64_t someipHeaderSize);

#ifdef __cplusplus
}
#endif

#endif
