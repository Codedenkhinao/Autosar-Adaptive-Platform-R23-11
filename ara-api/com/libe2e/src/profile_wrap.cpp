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

#include "ara/com/e2e/protector_04.h"
#include "ara/com/e2e/checker_04.h"
#include "ara/com/e2e/protector_05.h"
#include "ara/com/e2e/checker_05.h"
#include "ara/com/e2e/protector_06.h"
#include "ara/com/e2e/checker_06.h"
#include "ara/com/e2e/protector_07.h"
#include "ara/com/e2e/checker_07.h"
#include "ara/com/e2e/profile_wrap.h"
#include <iostream>
#include <vector>
#include <cstring>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * This function maps E2EProfile to Integer
 * @_mconfig : E2E config structure object
 * return uint8_t e2eProfile
 */
static uint8_t mapE2EProfile(E2E_CONFIG _mconfig)
{
    uint8_t e2eProfile = 0;
    if (!strcmp(_mconfig.profile, "PROFILE04"))
        e2eProfile = 4;
    else if (!strcmp(_mconfig.profile, "PROFILE05"))
        e2eProfile = 5;
    else if (!strcmp(_mconfig.profile, "PROFILE06"))
        e2eProfile = 6;
    else if (!strcmp(_mconfig.profile, "PROFILE07"))
        e2eProfile = 7;
    else if (!strcmp(_mconfig.profile, "PROFILE11"))
        e2eProfile = 11;
    else if (!strcmp(_mconfig.profile, "PROFILE22"))
        e2eProfile = 22;
    return e2eProfile;
}

/**
 * e2e_wrapper_protect act as wrapper between WRSOMEIP and E2E profiles
 * @pData : address of pBuf (PAYLOAD)
 * @length : sizeof(PAYLOAD)
 */
void e2e_wrapper_protect(uint8_t* pData,
    uint32_t length,
    E2E_CONFIG _wconfig,
    uint8_t* pNewData,
    uint64_t someipHeaderSize)
{
    std::vector<std::uint8_t> input_buffer;
    if (_wconfig.headerOffset == 0) {
        input_buffer.assign(pData + someipHeaderSize, pData + length);
        for (int i = 0; i < _wconfig.e2eHeader; i++) {
            input_buffer.insert(input_buffer.begin(), 0);
        }
    } else {
        input_buffer.assign(pData, pData + length);
        for (int i = 0; i < _wconfig.e2eHeader; i++) {
            input_buffer.insert(input_buffer.begin() + someipHeaderSize, 0);
        }
    }

    switch (mapE2EProfile(_wconfig)) {
    case 4: {
        ara::com::profile::profile04::Config conf(_wconfig.dataId,
            _wconfig.headerOffset,
            _wconfig.minDataLength,
            _wconfig.maxDetaLength,
            _wconfig.maxDeltaCounter);
        ara::com::profile::profile04::Protector prot(conf);
        prot.Protect(input_buffer);
        break;
    }
    case 5: {
        ara::com::profile::profile05::Config conf(
            _wconfig.dataId, _wconfig.maxDetaLength, _wconfig.maxDeltaCounter, _wconfig.headerOffset);
        ara::com::profile::profile05::Protector prot(conf);
        prot.Protect(input_buffer);
        break;
    }
    case 6: {
        ara::com::profile::profile06::Config conf(_wconfig.dataId,
            _wconfig.minDataLength,
            _wconfig.maxDetaLength,
            _wconfig.maxDeltaCounter,
            _wconfig.headerOffset);
        ara::com::profile::profile06::Protector prot(conf);
        prot.Protect(input_buffer);
        break;
    }
    case 7: {
        ara::com::profile::profile07::Config conf(_wconfig.dataId,
            _wconfig.maxDetaLength,
            _wconfig.minDataLength,
            _wconfig.maxDeltaCounter,
            _wconfig.headerOffset);
        ara::com::profile::profile07::Protector prot(conf);
        prot.Protect(input_buffer);
        break;
    }
    default:
        break;
    }
    if (_wconfig.headerOffset == 0) {
        std::copy(input_buffer.begin(), input_buffer.end(), pNewData);
    } else {
        std::copy(input_buffer.begin() + someipHeaderSize, input_buffer.end(), pNewData);
    }
}

/**
 * e2e_wrapper_check act as wrapper between WRSOMEIP and E2E profiles
 * @pData : address of payload received
 * @length : sizeof(payload received)
 */
STATUS e2e_wrapper_check(uint8_t* pData,
    uint32_t length,
    E2E_CONFIG _wconfig,
    uint8_t* pCheckedData,
    uint64_t someipHeaderSize)
{
    ara::com::e2e::ProfileCheckStatus chkstatus = ara::com::e2e::ProfileCheckStatus::kError;
    std::vector<std::uint8_t> input_buffer;
    if (_wconfig.headerOffset == 0) {
        input_buffer.assign(pData + someipHeaderSize, pData + length);
    } else {
        input_buffer.assign(pData, pData + length);
    }
    switch (mapE2EProfile(_wconfig)) {
    case 4: {
        ara::com::profile::profile04::Config conf(_wconfig.dataId,
            _wconfig.headerOffset,
            _wconfig.minDataLength,
            _wconfig.maxDetaLength,
            _wconfig.maxDeltaCounter);
        ara::com::profile::profile04::Checker chk(conf);
        chk.Check(input_buffer, chkstatus);
        break;
    }
    case 5: {
        ara::com::profile::profile05::Config conf(
            _wconfig.dataId, _wconfig.maxDetaLength, _wconfig.maxDeltaCounter, _wconfig.headerOffset);
        ara::com::profile::profile05::Checker chk(conf);
        chk.Check(input_buffer, chkstatus);
        break;
    }
    case 6: {
        ara::com::profile::profile06::Config conf(_wconfig.dataId,
            _wconfig.minDataLength,
            _wconfig.maxDetaLength,
            _wconfig.maxDeltaCounter,
            _wconfig.headerOffset);
        ara::com::profile::profile06::Checker chk(conf);
        chk.Check(input_buffer, chkstatus);
        break;
    }
    case 7: {
        ara::com::profile::profile07::Config conf(_wconfig.dataId,
            _wconfig.maxDetaLength,
            _wconfig.minDataLength,
            _wconfig.maxDeltaCounter,
            _wconfig.headerOffset);
        ara::com::profile::profile07::Checker chk(conf);
        chk.Check(input_buffer, chkstatus);
        break;
    }
    default:
        break;
    }
    if (_wconfig.headerOffset == 0) {
        std::copy(input_buffer.begin() + _wconfig.e2eHeader, input_buffer.end(), pCheckedData);
    } else {
        std::copy(input_buffer.begin() + _wconfig.e2eHeader + someipHeaderSize, input_buffer.end(), pCheckedData);
    }
    return static_cast<STATUS>(chkstatus);
}

#ifdef __cplusplus
}
#endif
