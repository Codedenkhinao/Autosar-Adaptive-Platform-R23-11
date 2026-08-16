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

/**
 * \file
 * \brief Contains unit integration tests for the IPC library
 */

#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "ara/core/string.h"
#include "ara/iam/ifc/grant/grant_demo_fc.h"
#include "ara/iam/ifc/grant/grant_parser.h"
#include "ara/iam/internal/grant/test/json_grant_helpers.h"
#include "apd/manifestreader/manifest_reader.h"
#include "temp_file_wrapper.h"

using ara::iam::ifc::grant::GrantDemoFC;
using ara::iam::ifc::grant::tGrantVariant;
using ara::iam::ifc::grant::ParseGrant;
using ara::iam::internal::grant::test::GetGrantManifestContent;

TEST(libiamcommon, TestGrantDemoFCEQ)
{
    {
        GrantDemoFC instance1(ara::exec::ProcessSpecifier("abc"), ara::core::InstanceSpecifier("def"));
        GrantDemoFC instance2(ara::exec::ProcessSpecifier("abc"), ara::core::InstanceSpecifier("def"));
        ASSERT_EQ(instance1 == instance2, true);
        ASSERT_EQ(instance1.IsEqual(instance2), true);
    }

    {
        GrantDemoFC instance1(ara::exec::ProcessSpecifier("abc"), ara::core::InstanceSpecifier("def"));
        GrantDemoFC instance2(ara::exec::ProcessSpecifier("xyz"), ara::core::InstanceSpecifier("def"));
        ASSERT_EQ(instance1 == instance2, false);
        ASSERT_EQ(instance1.IsEqual(instance2), false);
    }

    {
        GrantDemoFC instance1(ara::exec::ProcessSpecifier("abc"), ara::core::InstanceSpecifier("def"));
        GrantDemoFC instance2(ara::exec::ProcessSpecifier("abc"), ara::core::InstanceSpecifier("xyz"));
        ASSERT_EQ(instance1 == instance2, false);
        ASSERT_EQ(instance1.IsEqual(instance2), false);
    }
}

TEST(libiamcommon, TestGrantDemoFCWriteRead)
{
    GrantDemoFC grantToWrite(ara::exec::ProcessSpecifier("abc"), ara::core::InstanceSpecifier("def"));

    static constexpr std::size_t buf_size = 1000;
    char buf[buf_size];

    ara::core::Result<std::size_t> bytesWritten = grantToWrite.SerializeWrite(buf, buf_size);
    ASSERT_EQ(bytesWritten.HasValue(), true);
    ASSERT_GE(bytesWritten.Value(), 0);

    // Test SerializeRead
    {
        char* bufReader = buf;
        std::size_t bytesRead = std::numeric_limits<std::size_t>::max();
        ara::core::Result<GrantDemoFC> grantToRead
            = GrantDemoFC::SerializeRead(bufReader, bytesWritten.Value(), &bytesRead);
        ASSERT_EQ(bytesRead, bytesWritten);
        ASSERT_EQ(grantToRead.HasValue(), true);
        ASSERT_EQ(grantToWrite == grantToRead.Value(), true);
    }

    // Test GrantParser
    {
        const ara::core::Result<tGrantVariant> res = ParseGrant(buf, bytesWritten.Value());
        ASSERT_EQ(res.HasValue(), true);
        ASSERT_EQ(res.Value().type() == typeid(GrantDemoFC), true);
        ASSERT_EQ(grantToWrite == boost::get<GrantDemoFC>(res.Value()), true);
    }
}

TEST(libiamcommon, TestGrantDemoFCEmptyRead)
{
    GrantDemoFC grantToWrite(ara::exec::ProcessSpecifier("abc"), ara::core::InstanceSpecifier("def"));

    char buf[1];
    char* bufReader = buf;
    std::size_t bytesRemaining = 0;

    std::size_t bytesRead = std::numeric_limits<std::size_t>::max();
    ara::core::Result<GrantDemoFC> grantToRead = GrantDemoFC::SerializeRead(bufReader, bytesRemaining, &bytesRead);
    ASSERT_EQ(bufReader == buf, true);
    ASSERT_EQ(bytesRead, 0);
    ASSERT_EQ(grantToRead.HasValue(), false);
}

TEST(libiamcommon, TestGrantDemoFCEmptyWrite)
{
    GrantDemoFC grantToWrite(ara::exec::ProcessSpecifier("abc"), ara::core::InstanceSpecifier("def"));

    static constexpr std::size_t buf_size = 1;
    char buf[buf_size];

    ara::core::Result<std::size_t> bytesWritten = grantToWrite.SerializeWrite(buf, buf_size);
    ASSERT_EQ(bytesWritten.HasValue(), false);
}

TEST(libiamcommon, TestGrantParseJson)
{
    const GrantDemoFC grant(ara::exec::ProcessSpecifier("app1"), ara::core::InstanceSpecifier("DemoFile42"));
    const std::string jsonData = ara::iam::internal::grant::test::GetGrantOnlyManifestContent(grant);

    TempFileWrapper tempFile;
    tempFile.Write(jsonData.c_str());

    auto openResult = apd::manifestreader::OpenManifest(tempFile.c_str());
    ASSERT_EQ(openResult.HasValue(), true);

    auto manifest = std::move(openResult).Value();
    ara::core::Result<GrantDemoFC> res = GrantDemoFC::ParseJson(*manifest);
    ASSERT_EQ(res.HasValue(), true);
    // Process information is stored in separate json und must be unutilized
    ASSERT_EQ(res.Value().GetProcess() == ara::exec::ProcessSpecifier(), true);
    ASSERT_STREQ(ara::core::String(res.Value().GetDemoFile().ToString()).c_str(), "DemoFile42");
}

TEST(libiamcommon, TestGrantCmp)
{
    GrantDemoFC instance1(ara::exec::ProcessSpecifier("abc"), ara::core::InstanceSpecifier("def"));
    GrantDemoFC instance2(ara::exec::ProcessSpecifier("def"), ara::core::InstanceSpecifier("ghi"));

    // Check equality
    ASSERT_EQ(instance1.Compare(dynamic_cast<const ara::iam::ifc::grant::Grant&>(instance1)), 0);

    // Check sort order
    ASSERT_EQ((0 < instance1.Compare(dynamic_cast<const ara::iam::ifc::grant::Grant&>(instance2))
                  && 0 > instance2.Compare(dynamic_cast<const ara::iam::ifc::grant::Grant&>(instance1)))
            || (0 < instance2.Compare(dynamic_cast<const ara::iam::ifc::grant::Grant&>(instance1))
                && 0 > instance1.Compare(dynamic_cast<const ara::iam::ifc::grant::Grant&>(instance2))),
        true);
}
