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
#include "ara/core/vector.h"
#include <queue>
#include <thread>
#include <mutex>
#include <memory>

#include <ara/com/e2e/profiles.h>
#include <ara/com/e2exf/transformer.h>
#include "ara/com/e2e/e2e_types.h"

namespace fs = boost::filesystem;
namespace buffer = apd::crc;
namespace e2exf = ara::com::e2exf;

namespace
{

class TransformerMultithreadingProtect : public testing::Test
{
public:
    void DoTest(const ara::core::String& config, const ara::core::String& msg, uint32_t dataId)
    {
        fs::path const thisDir = fs::canonical("/proc/self/exe").parent_path();
        fs::path const absConfig = thisDir / config.c_str();
        ara::core::String const configPath = absConfig.c_str();

        auto transformer = std::make_unique<e2exf::Transformer>(configPath, e2exf::ConfigurationFormat::JSON);
        ASSERT_TRUE(transformer != nullptr);
        buffer::Buffer inputBuf(msg.begin(), msg.end());

        std::queue<buffer::Buffer> globalQueue;
        std::mutex globalMutex;

        ara::core::Vector<std::thread> threads;
        for (uint8_t i{0U}; i < 10; ++i) {
            threads.push_back(std::thread([&transformer, &dataId, inputBuf, &globalQueue, &globalMutex]() mutable {
                buffer::Buffer outputBuf;
                {
                    std::lock_guard<std::mutex> lock(globalMutex);
                    transformer->ProtectOutOfPlace(dataId, inputBuf, outputBuf);
                    globalQueue.push(outputBuf);
                }
            }));
        }

        for (auto& t : threads) {
            if (t.joinable())
                t.join();
        }

        bool isFirstData = true;
        while (!globalQueue.empty()) {
            buffer::Buffer outputBuf;
            auto& buf = globalQueue.front();
            ara::com::e2e::Result e2eResult = transformer->CheckOutOfPlace(dataId, buf, outputBuf);
            globalQueue.pop();

            if (!isFirstData)
                EXPECT_EQ(ara::com::e2e::SMState::kValid, e2eResult.smState);
            else
                EXPECT_EQ(ara::com::e2e::SMState::kInit, e2eResult.smState);
            EXPECT_EQ(ara::com::e2e::ProfileCheckStatus::kOk, e2eResult.profileCheckStatus);

            isFirstData = false;
        }
    }
};

class TransformerMultithreadingCheck : public testing::Test
{
public:
    void DoTest(const ara::core::String& config, const ara::core::String& msg, uint32_t dataId)
    {
        fs::path thisDir = fs::canonical("/proc/self/exe").parent_path();
        fs::path absConfig = thisDir / config.c_str();
        ara::core::String configPath = absConfig.c_str();

        auto transformer = std::make_unique<e2exf::Transformer>(configPath, e2exf::ConfigurationFormat::JSON);
        ASSERT_TRUE(transformer != nullptr);
        buffer::Buffer inputBuf(msg.begin(), msg.end());

        std::queue<buffer::Buffer> globalQueue;
        for (uint8_t i{0U}; i < 10; ++i) {
            buffer::Buffer outputBuf;
            transformer->ProtectOutOfPlace(dataId, inputBuf, outputBuf);
            globalQueue.push(outputBuf);
        }

        std::mutex globalMutex;
        ara::core::Vector<std::thread> threads;
        for (uint8_t i{0U}; i < 10; ++i) {
            threads.push_back(std::thread([&transformer, &dataId, &globalQueue, &globalMutex]() mutable {
                buffer::Buffer outBuf;
                buffer::Buffer inBuf;
                {
                    std::lock_guard<std::mutex> lock(globalMutex);
                    inBuf = globalQueue.front();
                    globalQueue.pop();
                }
                ara::com::e2e::Result e2eResult = transformer->CheckOutOfPlace(dataId, inBuf, outBuf);

                // Both results -  Ok and WrongSequence - may occur depending on thread concurrency
                EXPECT_TRUE((ara::com::e2e::ProfileCheckStatus::kOk == e2eResult.profileCheckStatus)
                    || (ara::com::e2e::ProfileCheckStatus::kWrongSequence == e2eResult.profileCheckStatus));
            }));
        }
        for (auto& t : threads) {
            if (t.joinable())
                t.join();
        }
    }
};

TEST_F(TransformerMultithreadingProtect, Profile04)
{
    DoTest(JSON_P04_CONFIG, {"==SOMEIPHEADER==XXXXXXX"}, 1234U);
}

TEST_F(TransformerMultithreadingProtect, Profile05)
{
    DoTest(JSON_P05_CONFIG, {"XXXXX"}, 1234U);
}

TEST_F(TransformerMultithreadingProtect, Profile06)
{
    DoTest(JSON_P06_CONFIG, {"==SOMEIPHEADER==XXXXXXX"}, 1234U);
}

TEST_F(TransformerMultithreadingProtect, Profile07)
{
    DoTest(JSON_P07_CONFIG, {"==SOMEIPHEADER==XXXXXXX"}, 1234U);
}

TEST_F(TransformerMultithreadingProtect, Profile11)
{
    DoTest(JSON_P11_CONFIG, {"XXXXXX"}, 1234U);
}

TEST_F(TransformerMultithreadingProtect, Profile22)
{
    DoTest(JSON_P22_CONFIG, {"XXXXXX"}, 1234U);
}

TEST_F(TransformerMultithreadingCheck, Profile04)
{
    DoTest(JSON_P04_CONFIG, {"==SOMEIPHEADER==XXXXXXX"}, 1234U);
}

TEST_F(TransformerMultithreadingCheck, Profile05)
{
    DoTest(JSON_P05_CONFIG, {"XXXXX"}, 1234U);
}

TEST_F(TransformerMultithreadingCheck, Profile06)
{
    DoTest(JSON_P06_CONFIG, {"==SOMEIPHEADER==XXXXXXX"}, 1234U);
}

TEST_F(TransformerMultithreadingCheck, Profile07)
{
    DoTest(JSON_P07_CONFIG, {"==SOMEIPHEADER==XXXXXXX"}, 1234U);
}

TEST_F(TransformerMultithreadingCheck, Profile11)
{
    DoTest(JSON_P11_CONFIG, {"XXXXXX"}, 1234U);
}

TEST_F(TransformerMultithreadingCheck, Profile22)
{
    DoTest(JSON_P22_CONFIG, {"XXXXXX"}, 1234U);
}

}  // namespace
