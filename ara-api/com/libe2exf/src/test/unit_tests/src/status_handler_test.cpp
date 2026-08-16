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

#include "ara/com/e2exf/status_handler.h"
#include "ara/com/e2exf/types.h"
#include "ara/com/e2e/e2e_types.h"
#include "boost/filesystem.hpp"
#include <iostream>
#include <gtest/gtest.h>

namespace fs = boost::filesystem;
namespace e2e = ara::com::e2e;
namespace e2exf = ara::com::e2exf;

namespace
{

TEST(StatusHandlerCheck, E2EProtectionDisabled)
{
    auto checkResult = e2exf::StatusHandler::HandleCheckStatus(99, 19, 1, e2e::ProfileCheckStatus::kNotAvailable);
    EXPECT_EQ(checkResult.smState, e2e::SMState::kStateMDisabled);
    EXPECT_EQ(checkResult.profileCheckStatus, e2e::ProfileCheckStatus::kCheckDisabled);
}

TEST(StatusHandlerCheck, StateMNoDataToInit)
{
    const fs::path thisDir = fs::canonical("/proc/self/exe").parent_path();
    const fs::path absDataIdMappingPath = thisDir / JSON_DATAID_MAPPING_CONFIG;
    const fs::path absConfigPath = thisDir / JSON_P04_CONFIG;

    ara::com::e2exf::StatusHandler::Configure(absDataIdMappingPath.c_str(),
        ara::com::e2exf::ConfigurationFormat::JSON,
        absConfigPath.c_str(),
        ara::com::e2exf::ConfigurationFormat::JSON);
    auto checkResult = e2exf::StatusHandler::HandleCheckStatus(99, 19, 1, e2e::ProfileCheckStatus::kOk);
    ASSERT_EQ(checkResult.smState, e2e::SMState::kInit);
    ASSERT_EQ(checkResult.profileCheckStatus, e2e::ProfileCheckStatus::kOk);
}

TEST(StatusHandlerCheck, StateMInitToInit)
{
    auto checkResult = e2exf::StatusHandler::HandleCheckStatus(99, 19, 1, e2e::ProfileCheckStatus::kNoNewData);
    ASSERT_EQ(checkResult.smState, e2e::SMState::kInit);
    ASSERT_EQ(checkResult.profileCheckStatus, e2e::ProfileCheckStatus::kNoNewData);
}

TEST(StatusHandlerCheck, StateMInitToValid)
{
    auto checkResult = e2exf::StatusHandler::HandleCheckStatus(99, 19, 1, e2e::ProfileCheckStatus::kOk);
    ASSERT_EQ(checkResult.smState, e2e::SMState::kValid);
    ASSERT_EQ(checkResult.profileCheckStatus, e2e::ProfileCheckStatus::kOk);
}

TEST(StatusHandlerCheck, StateMValidToInValid)
{
    auto checkResult = e2exf::StatusHandler::HandleCheckStatus(99, 19, 1, e2e::ProfileCheckStatus::kError);
    ASSERT_EQ(checkResult.smState, e2e::SMState::kInvalid);
    ASSERT_EQ(checkResult.profileCheckStatus, e2e::ProfileCheckStatus::kError);
}

TEST(StatusHandlerCheck, StateMInValidToValid)
{
    auto checkResult = e2exf::StatusHandler::HandleCheckStatus(99, 19, 1, e2e::ProfileCheckStatus::kOk);
    ASSERT_EQ(checkResult.smState, e2e::SMState::kValid);
    ASSERT_EQ(checkResult.profileCheckStatus, e2e::ProfileCheckStatus::kOk);
}

}  // namespace
