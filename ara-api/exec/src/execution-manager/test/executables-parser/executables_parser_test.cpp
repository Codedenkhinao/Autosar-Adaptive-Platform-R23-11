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

#include "gtest/gtest.h"

#include "ara/exec/internal/executables_parser.h"

using namespace ara::exec::internal;

TEST(ExecutablesParser, SuccessfulRead)
{
    const ara::core::String rootPath = "config-executables-parser-test/";
    const ara::core::String ucmFile = "var/PROCESSES.json";
    config::EnterExitTimeout defaultTimeout{};

    std::shared_ptr<TrustedPlatform> trustedPlatform = std::make_shared<TrustedPlatform>();
    ExecutablesParser parser(rootPath, ucmFile, defaultTimeout, trustedPlatform);

    ara::core::Result<ara::core::Vector<Executable>> listOfExecutablesResult = parser.ParseDirectories();
    EXPECT_TRUE(listOfExecutablesResult.HasValue());

    ara::core::Vector<Executable> listOfExecutables = std::move(listOfExecutablesResult).Value();
    EXPECT_EQ(listOfExecutables.size(), 3);

    auto dummyApplicationIt = std::find_if(listOfExecutables.begin(),
        listOfExecutables.end(),
        [](const Executable& executable) { return executable.executableName_ == "dummyapplication"; });
    auto testApplicationIt = std::find_if(listOfExecutables.begin(),
        listOfExecutables.end(),
        [](const Executable& executable) { return executable.executableName_ == "testapplication"; });
    auto processIt = std::find_if(listOfExecutables.begin(), listOfExecutables.end(), [](const Executable& executable) {
        return executable.executableName_ == "process";
    });

    EXPECT_NE(dummyApplicationIt, listOfExecutables.end());
    EXPECT_NE(testApplicationIt, listOfExecutables.end());
    EXPECT_NE(processIt, listOfExecutables.end());
}

TEST(ExecutablesParser, FaultyConfig)
{
    const ara::core::String rootPath = "faultyconfig-executables-parser-test/";
    const ara::core::String ucmFile = "var/PROCESSES.json";

    config::EnterExitTimeout defaultTimeout{};

    std::shared_ptr<TrustedPlatform> trustedPlatform = std::make_shared<TrustedPlatform>();
    ExecutablesParser parser(rootPath, ucmFile, defaultTimeout, trustedPlatform);

    ara::core::Result<ara::core::Vector<Executable>> listOfExecutablesResult = parser.ParseDirectories();
    EXPECT_TRUE(listOfExecutablesResult.HasValue());

    ara::core::Vector<Executable> listOfExecutables = std::move(listOfExecutablesResult).Value();
    EXPECT_EQ(listOfExecutables.size(), 1);
}
