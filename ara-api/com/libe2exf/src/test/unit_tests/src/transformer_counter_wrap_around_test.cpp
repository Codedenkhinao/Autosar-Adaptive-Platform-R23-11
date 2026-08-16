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

#include "boost/filesystem.hpp"

#include <gtest/gtest.h>
#include <iostream>
#include <memory>

#include <ara/com/e2e/profiles.h>
#include <ara/com/e2exf/transformer.h>
#include "ara/com/e2e/e2e_types.h"

namespace fs = boost::filesystem;
namespace buffer = apd::crc;
namespace e2exf = ara::com::e2exf;

namespace
{

class TransformerCounterWrapAround : public ::testing::Test
{
public:
    void DoTest(const ara::core::String& config, const ara::core::String& msg, uint32_t dataId, uint32_t counterLimit)
    {
        fs::path const thisDir = fs::canonical("/proc/self/exe").parent_path();
        fs::path const absConfig = thisDir / config.c_str();
        ara::core::String const configPath = absConfig.c_str();

        auto transformer = std::make_unique<e2exf::Transformer>(configPath, e2exf::ConfigurationFormat::JSON);

        ASSERT_TRUE(transformer != nullptr);

        for (uint32_t i{0U}; i < counterLimit; ++i) {
            buffer::Buffer inputBuffer(msg.begin(), msg.end());
            buffer::Buffer outputBuffer;
            transformer->ProtectOutOfPlace(dataId, inputBuffer, outputBuffer);
            inputBuffer.swap(outputBuffer);
            ara::com::e2e::Result e2eResult = transformer->CheckOutOfPlace(dataId, inputBuffer, outputBuffer);

            EXPECT_EQ(ara::com::e2e::ProfileCheckStatus::kOk, e2eResult.profileCheckStatus);
        }
    }
};

TEST_F(TransformerCounterWrapAround, Profile04)
{
    DoTest(JSON_P04_CONFIG, {"==SOMEIPHEADER==XXXXXXX"}, 1234U, std::numeric_limits<uint16_t>::max() + 5);
}

TEST_F(TransformerCounterWrapAround, Profile05)
{
    DoTest(JSON_P05_CONFIG, {"XXXXX"}, 1234U, std::numeric_limits<uint8_t>::max() + 5);
}

TEST_F(TransformerCounterWrapAround, Profile06)
{
    DoTest(JSON_P06_CONFIG, {"==SOMEIPHEADER==XXXXXXX"}, 1234U, std::numeric_limits<uint16_t>::max() + 5);
}

TEST_F(TransformerCounterWrapAround, Profile07)
{
    DoTest(JSON_P07_CONFIG, {"==SOMEIPHEADER==XXXXXXX"}, 1234U, std::numeric_limits<uint16_t>::max() + 5);
}

TEST_F(TransformerCounterWrapAround, Profile11)
{
    DoTest(JSON_P11_CONFIG, {"XXXXXX"}, 1234U, std::numeric_limits<uint8_t>::max());
}

TEST_F(TransformerCounterWrapAround, Profile22)
{
    DoTest(JSON_P22_CONFIG, {"XXXXXX"}, 1234U, std::numeric_limits<uint8_t>::max());
}

}  // namespace
