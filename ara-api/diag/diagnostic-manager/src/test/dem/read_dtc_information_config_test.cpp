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

#include "uds_processors/0x19_read_dtc_information_config.h"
using ara::diag::dem::service::ReadDTCInformationConfiguration;

#include "gtest/gtest.h"

#include <memory>
#include "boost/property_tree/ptree.hpp"

#include "ara/core/array.h"
#include "ara/core/string.h"
using namespace std::string_literals;
#include "ara/core/vector.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

namespace
{
constexpr ara::core::Array<uint8_t, 9>
    kSpecifiedSubfunctions{0x01u, 0x02u, 0x04u, 0x06u, 0x07u, 0x14u, 0x17u, 0x18u, 0x19u};
}

struct ReadDTCInformationConfigTest : ara::diag::internal::test::DiagBaseTest
{ };

TEST_F(ReadDTCInformationConfigTest, emptyConfig)
{
    // arrange
    auto emptyConfig = StringToPropertyTree(R"..({
      "SID": 42,
      "class": "builtin_ReadDTCInformation"
    })..");
    ReadDTCInformationConfiguration config(emptyConfig);

    for (const auto& each : kSpecifiedSubfunctions) {
        // act
        bool supported = config.IsSubfunctionSupported(each);
        // assert
        ASSERT_FALSE(supported);
    }
}

TEST_F(ReadDTCInformationConfigTest, twoSubfunctionsSupported)
{
    // arrange
    auto configWithTwoCategories = StringToPropertyTree(R"..({
      "SID": 11,
      "class": "builtin_ReadDTCInformation",
      "categories": [
        {
          "category" : "REPORT_DTC_BY_STATUS_MASK"
        },
        {
          "category" : "REPORT_DTC_SNAPSHOT_RECORD_BY_DTC_NUMBER"
        }
      ]
    })..");
    ReadDTCInformationConfiguration config(configWithTwoCategories);

    for (const auto& each : kSpecifiedSubfunctions) {
        // act
        bool supported = config.IsSubfunctionSupported(each);
        // assert
        if (each == 0x02u || each == 0x04u) {
            ASSERT_TRUE(supported);
        } else {
            ASSERT_FALSE(supported);
        }
    }
}

TEST_F(ReadDTCInformationConfigTest, allSubfunctionSupported)
{
    // arrange
    auto configWithAllCategories = StringToPropertyTree(R"..({
      "SID": 13,
      "class": "builtin_ReadDTCInformation",
      "categories": [
        {
          "category" : "REPORT_NUMBER_OF_DTC_BY_STATUS_MASK"
        },
        {
          "category" : "REPORT_DTC_BY_STATUS_MASK"
        },
        {
          "category" : "REPORT_DTC_SNAPSHOT_RECORD_BY_DTC_NUMBER"
        },
        {
          "category" : "REPORT_DTC_EXT_DATA_RECORD_BY_DTC_NUMBER"
        },
        {
          "category" : "REPORT_NUMBER_OF_DTC_BY_SEVERITY_MASK_RECORD"
        },
        {
          "category" : "REPORT_DTC_FAULT_DETECTION_COUNTER"
        },
        {
          "category" : "REPORT_USER_DEF_MEMORY_DTC_BY_STATUS_MASK"
        },
        {
          "category" : "REPORT_USER_DEF_MEMORY_DTC_SNAPSHOT_RECORD_BY_DTC_NUMBER"
        },
        {
          "category" : "REPORT_USER_DEF_MEMORY_DTC_EXT_DATA_RECORD_BY_DTC_NUMBER"
        }
      ]
    })..");

    ReadDTCInformationConfiguration config(configWithAllCategories);

    for (const auto& each : kSpecifiedSubfunctions) {
        // act
        bool supported = config.IsSubfunctionSupported(each);
        // assert
        ASSERT_TRUE(supported);
    }
}
