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

#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <fstream>

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "ara/iam/ifc/grant/grant_demo_fc.h"
#include "ara/iam/internal/grant/test/json_grant_helpers.h"
#include "rapidjson/document.h"
#include "ipc_temp_file_wrapper.h"
#include "json_parser.h"

using namespace ara::iam::ifc::grant;

static void WriteToFile(const ara::core::String& filename, const ara::core::String& contents)
{
    std::ofstream ofs(filename.c_str(), std::ofstream::trunc);
    ofs << contents;
    ofs.close();
}

TEST(JsonParser, TestInvalidFile)
{
    IPCTempFileWrapper tempfile;

    // Synatax error... apart from the structure itself a '}' is missing
    const char* json = R""""(
    {
    "grants": [
        {
    ]
    })"""";

    WriteToFile(tempfile.c_str(), json);
    ara::iam::internal::JSONParser parser;
    ara::core::Result<std::vector<std::unique_ptr<ara::iam::ifc::grant::Grant>>> res
        = parser.ParseGrants(tempfile.c_str());
    ASSERT_EQ(res.HasValue(), false);
}

TEST(JsonParser, TestValidFile)
{
    IPCTempFileWrapper tempfile;

    // Ideally this file should contain all possible grant types and should
    // contain at least two entries.
    using ara::exec::ProcessSpecifier;
    using ara::iam::ifc::grant::GrantDemoFC;

    // Demo grant with empty proccess
    const GrantDemoFC grant1(ProcessSpecifier(), ara::core::InstanceSpecifier("file1"));
    const GrantDemoFC grant2(ProcessSpecifier(), ara::core::InstanceSpecifier("file2"));

    // Write to file and parse
    WriteToFile(tempfile.c_str(), ara::iam::internal::grant::test::GetGrantManifestContent({grant1, grant2}).c_str());
    ara::iam::internal::JSONParser parser;
    const ara::core::Result<std::vector<std::unique_ptr<ara::iam::ifc::grant::Grant>>> res
        = parser.ParseGrants(tempfile.c_str());

    const auto fctContains = [](const ara::iam::ifc::grant::Grant& grant,
                                 const std::vector<std::unique_ptr<ara::iam::ifc::grant::Grant>>& data) -> bool {
        for (const auto& item : data) {
            if (item && grant.IsEqual(*item)) {
                return true;
            }
        }
        return false;
    };

    ASSERT_EQ(res.HasValue(), true);
    ASSERT_EQ(res.Value().size(), 2);
    ASSERT_EQ(fctContains(grant1, res.Value()), true);
    ASSERT_EQ(fctContains(grant2, res.Value()), true);
}

TEST(JsonParser, TestEmptyFile)
{
    IPCTempFileWrapper tempfile;
    const char* json = R""""(
    {
    "grants": [
    ]
    })"""";

    WriteToFile(tempfile.c_str(), json);
    ara::iam::internal::JSONParser parser;
    ara::core::Result<std::vector<std::unique_ptr<ara::iam::ifc::grant::Grant>>> res
        = parser.ParseGrants(tempfile.c_str());
    ASSERT_EQ(res.HasValue(), true);
    ASSERT_EQ(res.Value().size(), 0);
}

TEST(JsonParser, TestNonExistentFile)
{
    IPCTempFileWrapper tempfile;

    // tempfile is created in a temp directory which should only
    // contain tempfile itself.
    std::string tempFile2 = tempfile.c_str();
    tempFile2 += "~";

    ara::iam::internal::JSONParser parser;
    ara::core::Result<std::vector<std::unique_ptr<ara::iam::ifc::grant::Grant>>> res
        = parser.ParseGrants(tempFile2.c_str());
    ASSERT_EQ(res.HasValue(), false);
    ASSERT_EQ(res.Error().Domain().Id() == ara::iam::ifc::grant::GetGrantSerializationErrorDomain().Id(), true);
    ASSERT_EQ((res.Error().Value()
                      == static_cast<std::underlying_type<ara::iam::ifc::grant::GrantSerializationErrc>::type>(
                          ara::iam::ifc::grant::GrantSerializationErrc::kFileNotFound)
                  || res.Error().Value()
                      == static_cast<std::underlying_type<ara::iam::ifc::grant::GrantSerializationErrc>::type>(
                          ara::iam::ifc::grant::GrantSerializationErrc::kOpenStreamFailed)),
        true);
}

TEST(JsonParser, TestProcessFromManifest)
{
    IPCTempFileWrapper tempfile;
    const ara::exec::ProcessSpecifier process("app_instance");

    WriteToFile(tempfile.c_str(), ara::iam::internal::grant::test::GetProcessManifestContent(process));
    ara::iam::internal::JSONParser parser;
    ara::core::Optional<std::string> res = parser.GetProcessFromManifest(tempfile.c_str());
    ASSERT_EQ(res.has_value(), true);
    ASSERT_STREQ(res->c_str(), ara::core::String(process.ToString()).c_str());
}

TEST(JsonParser, TestProcessFromManifestEmptyFile)
{
    IPCTempFileWrapper tempfile;
    WriteToFile(tempfile.c_str(), "{}");
    ara::iam::internal::JSONParser parser;
    ara::core::Optional<std::string> res = parser.GetProcessFromManifest(tempfile.c_str());
    ASSERT_EQ(res.has_value(), false);
}
