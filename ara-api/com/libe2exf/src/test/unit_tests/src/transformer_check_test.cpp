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

namespace fs = boost::filesystem;
namespace buffer = apd::crc;
namespace e2exf = ara::com::e2exf;
namespace profile = ara::com::profile;

namespace
{

class TransformerCheck : public testing::Test
{
public:
    void DoTest(const ara::core::String& config, const ara::core::String& msg, uint32_t dataId, uint32_t headerLength)
    {
        fs::path const thisDir = fs::canonical("/proc/self/exe").parent_path();
        fs::path const absConfig = thisDir / config.c_str();
        ara::core::String const configPath = absConfig.c_str();

        auto transformer = std::make_unique<e2exf::Transformer>(configPath, e2exf::ConfigurationFormat::JSON);
        ASSERT_TRUE(transformer != nullptr);
        apd::crc::Buffer inputBuffer(msg.begin(), msg.end());
        std::cout << "Input Buffer: \t" << inputBuffer << std::endl;

        apd::crc::Buffer outputBuffer;
        transformer->ProtectOutOfPlace(dataId, inputBuffer, outputBuffer);
        EXPECT_EQ(inputBuffer.size() + headerLength, outputBuffer.size());
        std::cout << "Protected Buffer:   " << outputBuffer << std::endl;

        inputBuffer.swap(outputBuffer);
        std::cout << "Input Buffer:       " << inputBuffer << std::endl;
        std::cout << "Protected Buffer:   " << outputBuffer << std::endl;
        const auto result = transformer->CheckOutOfPlace(dataId, inputBuffer, outputBuffer);

        EXPECT_EQ(ara::com::e2e::ProfileCheckStatus::kOk, result.profileCheckStatus);
        std::cout << "Input Buffer:       " << inputBuffer << std::endl;
        std::cout << "Protected Buffer:   " << outputBuffer << std::endl;
    }
};

TEST_F(TransformerCheck, Profile04)
{
    DoTest(JSON_P04_CONFIG, {"==SOMEIPHEADER==XXXXXXX"}, 1234U, profile::profile04::Profile04::headerLength);
}

TEST_F(TransformerCheck, Profile05)
{
    DoTest(JSON_P05_CONFIG, {"XXXXX"}, 1234U, profile::profile05::Profile05::headerLength);
}

TEST_F(TransformerCheck, Profile06)
{
    DoTest(JSON_P06_CONFIG, {"==SOMEIPHEADER==XXXXXXX"}, 1234U, profile::profile06::Profile06::headerLength);
}

TEST_F(TransformerCheck, Profile07)
{
    DoTest(JSON_P07_CONFIG, {"==SOMEIPHEADER==XXXXXXX"}, 1234U, profile::profile07::Profile07::headerLength);
}

TEST_F(TransformerCheck, Profile11)
{
    DoTest(JSON_P11_CONFIG, {"XXXXXX"}, 1234U, profile::profile11::Profile11::headerLength);
}

TEST_F(TransformerCheck, Profile22)
{
    DoTest(JSON_P22_CONFIG, {"XXXXXX"}, 1234U, profile::profile22::Profile22::headerLength);
}

}  // namespace
