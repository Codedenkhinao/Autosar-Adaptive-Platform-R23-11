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

#include "ara/core/initialization.h"
#include "ara/core/initialization_impl.h"
#include "ara/core/result.h"
#include "ara/core/string.h"

#include "gtest/gtest.h"
#include "boost/filesystem.hpp"
#include <fstream>

TEST(InitTest, Initialize)
{
    // SETUP - prepare exec manifest for the test
    static const ara::core::String manifestFile = "./manifest.json";

    {
        std::ofstream os(manifestFile.c_str());
        os << "{                                                \
            \"logtrace_process_id\": \"AAAA\",                  \
            \"logtrace_process_desc\": \"Test description\",    \
            \"logtrace_log_modes\": [                            \
                \"CONSOLE\",                                    \
                \"NETWORK\",                                    \
                \"FILE\"                                        \
            ],                                                  \
            \"logtrace_default_log_level\": \"WARN\",           \
            \"logtrace_file_path\": \"var/redirected\",         \
            \"executable\":                                     \
            {                                                   \
                \"uses_logging\": true                          \
            }                                                   \
        }";
    }

    // TEST
    ara::core::Result<void> result = ara::core::internal::Initialize(manifestFile);
    EXPECT_TRUE(result.HasValue()) << "Error: " << result.Error();

    // CLEANUP - remove the manifest created before
    boost::filesystem::remove(manifestFile.c_str());
}

TEST(InitTest, Deinitialize)
{
    ara::core::Result<void> result = ara::core::Deinitialize();

    EXPECT_TRUE(result.HasValue());
}
