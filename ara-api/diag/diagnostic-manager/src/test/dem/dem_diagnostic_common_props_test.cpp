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

#include <stdio.h>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "boost/property_tree/ptree.hpp"

#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "dem/events/dem_diagnostic_common_props.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace runtime
{

boost::property_tree::ptree clearAllDtcs_config = common::StringToPropertyTree(R"..({
    "clearDtcLimitation": "clearAllDtcs"
})..");

boost::property_tree::ptree allSupportedDtcs_config = common::StringToPropertyTree(R"..({
    "clearDtcLimitation": "allSupportedDtcs"
})..");

TEST(CommonPropsTest, CreateCommonProps_clearAllDtcs)
{
    event::DemDiagnosticCommonProps::Ptr props = std::make_shared<event::DemDiagnosticCommonProps>(clearAllDtcs_config);
    ASSERT_FALSE(props->IsClearSingleDTCAllowed());
}

TEST(CommonPropsTest, CreateCommonProps_allSupportedDtcs)
{
    event::DemDiagnosticCommonProps::Ptr props
        = std::make_shared<event::DemDiagnosticCommonProps>(allSupportedDtcs_config);
    ASSERT_TRUE(props->IsClearSingleDTCAllowed());
}

}  // namespace runtime
}  // namespace dem
}  // namespace diag
}  // namespace ara
