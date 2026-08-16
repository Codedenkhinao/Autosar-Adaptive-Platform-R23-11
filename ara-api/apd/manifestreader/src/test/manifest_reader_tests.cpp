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

#include "apd/manifestreader/manifest_reader.h"
#include "apd/manifestreader/manifestreader_error_domain.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"
#include "boost/filesystem.hpp"

#include <iostream>
#include <fstream>

using ::testing::Eq;

namespace apd
{
namespace manifestreader
{
namespace test
{

/// @brief Tests the ManifestHelper implementation
class ManifestReaderTest : public ::testing::Test
{
public:
    static void SetUpTestCase()
    {
        std::filebuf fb;

        bool createDirRes = boost::filesystem::create_directories(writablePath);
        if (!createDirRes) {
            FAIL();
        }

        {
            if (fb.open(goodJsonFilePath, std::ios::out)) {
                std::ostream os(&fb);
                os << "[                                    \
                {                                       \
                    \"key\": \"platform_application\",  \
                    \"value\": {                        \
                        \"bool\": false                 \
                    },                                  \
                    \"checksum\": 1639441683            \
                }                                       \
            ]";
                fb.close();
            }
        }

        {
            if (fb.open(badJsonFilePath, std::ios::out)) {
                std::ostream os(&fb);
                os << "[                                    \
                {                                       \
                    \"key\": \"platform_application\",  \
                    \"value\": {                        \
                        \"bool\": false                 \
                    }                                   \
                    \"checksum\": 1639441683            \
                }                                       \
            ]";
                fb.close();
            }
        }
    }

    static void TearDownTestCase()
    {
        boost::filesystem::remove(goodJsonFilePath);
        boost::filesystem::remove(badJsonFilePath);
        boost::filesystem::remove(writablePath);
    }

protected:
    static constexpr const char* writablePath = "/usr/var/apdtest/manifestreader/";
    static constexpr const char* goodJsonFilePath = "/usr/var/apdtest/manifestreader/existing.json";
    static constexpr const char* badJsonFilePath = "/usr/var/apdtest/manifestreader/bad.json";
};

TEST_F(ManifestReaderTest, OpenFile_SUCCESS)
{
    ara::core::String manifestPath = goodJsonFilePath;
    auto manifestRes = OpenManifest(manifestPath);
    ASSERT_TRUE(manifestRes.HasValue());
}

TEST_F(ManifestReaderTest, OpenFile_BadJson)
{
    ara::core::String manifestPath = badJsonFilePath;
    auto manifestRes = OpenManifest(manifestPath);
    ASSERT_FALSE(manifestRes.HasValue());
    ASSERT_THAT(manifestRes.Error(), Eq(ManifestReaderErrc::kParsing));
}

TEST_F(ManifestReaderTest, OpenFile_FAIL)
{
    ara::core::String manifestPath = "not_existing.json";
    auto manifestRes = OpenManifest(manifestPath);
    ASSERT_FALSE(manifestRes.HasValue());
    ASSERT_THAT(manifestRes.Error(), Eq(ManifestReaderErrc::kOpenFile));
}

}  // namespace test
}  // namespace manifestreader
}  // namespace apd
