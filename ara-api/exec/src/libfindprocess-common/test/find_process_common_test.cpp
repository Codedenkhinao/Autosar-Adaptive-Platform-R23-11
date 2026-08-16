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

/// @file Tests for the LookupData and its internal classes

#include <gtest/gtest.h>
#include "ara/exec/internal/findprocess/lookup_app_entry_internal.h"
#include "ara/exec/internal/findprocess/lookup_meta_data.h"
#include "ara/exec/internal/findprocess/lookup_app_entry.h"
#include "ara/exec/internal/findprocess/lookup_data.h"

using namespace ara::exec;
using namespace ara::exec::internal;
using namespace ara::exec::internal::findprocess;

TEST(LookupData, LookupMetaData)
{
    LookupMetaData data;
    data.Init(10, nullptr);
    EXPECT_EQ(data.GetNumAppEntries(), 10);
    data.Cleanup(nullptr);
}

TEST(LookupData, LookupAppEntry)
{
    const char* s1 = "app1";
    LookupAppEntry data1(s1, true, 1);
    EXPECT_EQ(data1.GetPID(), 1);
    EXPECT_EQ(data1.IsPlatformApplication(), true);
    EXPECT_STREQ(s1, data1.GetProcessSpecifier().ToString().data());

    const char* s2 = "app2";
    LookupAppEntry data2(s2, false, 2);
    EXPECT_EQ(data2.GetPID(), 2);
    EXPECT_EQ(data2.IsPlatformApplication(), false);
    EXPECT_STREQ(s2, data2.GetProcessSpecifier().ToString().data());
}

TEST(LookupData, LookupAppEntryInternal)
{
    const char* s = "abc";
    LookupAppEntryInternal data1;
    data1.Init(1, true, 1);
    EXPECT_EQ(data1.GetPID(), 1);
    EXPECT_EQ(data1.IsPlatformApplication(), true);
    // offset 1 -> only chars after "a"
    EXPECT_STREQ("bc", data1.GetProcessSpecifier(&s[0]));

    LookupAppEntryInternal data2;
    data2.Init(0, false, 2);
    EXPECT_EQ(data2.GetPID(), 2);
    EXPECT_EQ(data2.IsPlatformApplication(), false);
    EXPECT_STREQ(s, data2.GetProcessSpecifier(&s[0]));
}

TEST(LookupData, FindProcessResult)
{
    const char* s1 = "app1";
    FindProcessResult data1{ara::exec::ProcessSpecifier(s1), true};
    EXPECT_EQ(data1.isPlatformApplication, true);
    EXPECT_STREQ(s1, data1.process.ToString().data());

    const char* s2 = "app2";
    FindProcessResult data2{ara::exec::ProcessSpecifier(s2), false};
    EXPECT_EQ(data2.isPlatformApplication, false);
    EXPECT_STREQ(s2, data2.process.ToString().data());
}

TEST(LookupData, PidIdentifierLookup_LocalMemory)
{
    // Test is quite similar to PidIdentifierLookup_SharedMemory.
    // However ne shared memory is used to avoid additional
    // errors which may be cased by the shared memory.

    ara::core::Vector<LookupAppEntry> apps;
    apps.emplace_back("app1", true, 1);
    apps.emplace_back("app2", true, 2);
    apps.emplace_back("app3", false, 3);
    apps.emplace_back("app4", true, 4);

    // Current State
    // Idx App       PID
    //   0 "app1" -> 1
    //   1 "app2" -> 2
    //   2 "app3" -> 3
    //   3 "app34 -> 4

    // Prepare aligned memory
    const size_t alignment = LookupData::GetMemAlignment();
    size_t buffSize = alignment + LookupData::GetMinRequiredMemorySizeBytes(apps);
    std::unique_ptr<char[]> buff = std::make_unique<char[]>(buffSize);
    size_t space = buffSize;
    void* dummy = &buff[0];
    void* aligned_buffer = std::align(alignment, buffSize, dummy, space);

    LookupData data;

    // Create the shared memory
    {
        auto res = data.InitDirect(aligned_buffer, space, apps, nullptr);
        EXPECT_EQ(res.HasValue(), true);
    }

    // Query information - instance from pid
    for (size_t index = 0; index < apps.size(); ++index) {
        const ara::core::Result<ara::core::Optional<FindProcessResult>> res
            = data.FindProcess(static_cast<pid_t>(apps[index].GetPID()), nullptr);
        EXPECT_EQ(res.HasValue(), true);
        EXPECT_EQ(res.Value().has_value(), true);
        EXPECT_STREQ(res.Value()->process.ToString().data(), apps[index].GetProcessSpecifier().ToString().data());
        EXPECT_EQ(res.Value()->isPlatformApplication, apps[index].IsPlatformApplication());
    }

    // Query information - nonexisting pid
    {
        const ara::core::Result<ara::core::Optional<FindProcessResult>> res
            = data.FindProcess(static_cast<pid_t>(1000), nullptr);

        // Lookup successfull...
        EXPECT_EQ(res.HasValue(), true);
        //.. but no data found
        EXPECT_EQ(res.Value().has_value(), false);
    }

    // Change pid of index 0
    {
        auto res = data.UpdatePID(apps[0].GetProcessSpecifier(), static_cast<pid_t>(1000), true, nullptr);
        EXPECT_EQ(res.HasValue(), true);
    }

    // Current State
    // Idx App       PID
    //   0 ""     -> 1000
    //   1 "app2" -> 2
    //   2 "app3" -> 3
    //   3 "app34 -> 4

    // Query information - nonexisting pid
    {
        const ara::core::Result<ara::core::Optional<FindProcessResult>> res
            = data.FindProcess(static_cast<pid_t>(1), nullptr);

        // Lookupsuccessfull...
        EXPECT_EQ(res.HasValue(), true);
        //.. but no data found
        EXPECT_EQ(res.Value().has_value(), false);
    }

    // Query information - updated pid
    {
        const ara::core::Result<ara::core::Optional<FindProcessResult>> res
            = data.FindProcess(static_cast<pid_t>(1000), nullptr);
        EXPECT_EQ(res.HasValue(), true);
        EXPECT_EQ(res.Value().has_value(), true);
        EXPECT_STREQ(res.Value()->process.ToString().data(), apps[0].GetProcessSpecifier().ToString().data());
        EXPECT_EQ(res.Value()->isPlatformApplication, apps[0].IsPlatformApplication());
    }

    // Set to pid of other running process... other process shall be set to terminated
    {
        auto res = data.UpdatePID(apps[1].GetProcessSpecifier(), static_cast<pid_t>(3), true, nullptr);
        EXPECT_EQ(res.HasValue(), true);
    }

    // Idx App       PID
    //   0 ""     -> 1000
    //   1 "app2" -> 3
    //   2 "app3" -> 0 (Terminated)
    //   3 "app3" -> 4

    // Query information - updated pid
    {
        const ara::core::Result<ara::core::Optional<FindProcessResult>> res
            = data.FindProcess(static_cast<pid_t>(3), nullptr);
        EXPECT_EQ(res.HasValue(), true);
        EXPECT_EQ(res.Value().has_value(), true);
        EXPECT_STREQ(res.Value()->process.ToString().data(), apps[1].GetProcessSpecifier().ToString().data());
        EXPECT_EQ(res.Value()->isPlatformApplication, apps[1].IsPlatformApplication());
    }

    // Query information - Terminated process
    {
        const ara::core::Result<ara::core::Optional<LookupAppEntry>> res
            = data.FindProcessFromProcessSpecifier(apps[2].GetProcessSpecifier(), nullptr);
        EXPECT_EQ(res.HasValue(), true);
        EXPECT_EQ(res.Value().has_value(), true);
        EXPECT_EQ(res.Value()->GetPID(), LookupAppEntry::kInvalidPid);
    }
}
