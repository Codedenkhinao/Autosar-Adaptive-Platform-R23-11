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

/// @file Test for the LookupData shared memory functionality

#include <atomic>
#include <gtest/gtest.h>
#include "ara/log/logger.h"
#include "ara/exec/find_process.h"
#include "ara/exec/internal/findprocess/lookup_app_entry_internal.h"
#include "ara/exec/internal/findprocess/lookup_meta_data.h"
#include "ara/exec/internal/findprocess/lookup_app_entry.h"
#include "ara/exec/internal/findprocess/lookup_data.h"

using namespace ara::exec;
using namespace ara::exec::internal;
using namespace ara::exec::internal::findprocess;

TEST(LookupData, LookupData_SharedMemory)
{
    ara::log::Logger& logger
        = ara::log::CreateLogger("EXEC", "Execution Management Find Process Client Test", ara::log::LogLevel::kInfo);

    // This test shall only be executed once.
    // FindProcess uses an internal static
    // cache to access the shared data. If the method
    // started multiple times the assert below fill
    // fail.
    {
        static std::atomic<bool> runMethodRun(false);
        const bool b = runMethodRun.exchange(true);
        EXPECT_EQ(b, false);
    }

    ara::core::Vector<LookupAppEntry> apps;
    apps.emplace_back("app1", true, 1);
    apps.emplace_back("app2", true, 2);
    apps.emplace_back("app3", false, 3);
    apps.emplace_back("app4", true, 4);

    // Current State
    // Idx App       PID
    //   0 "app1"     -> 1
    //   1 "app2" -> 2
    //   2 "app3" -> 3
    //   3 "app34 -> 4

    // Unlink any existing shared memory to avoid false
    // positives. The function FindProcess has been
    // called while a valid shared memory existed the unlink call
    // the shared data may not be removed and/or and old
    // data set will be used by FindProcess
    LookupData::UnlinkSharedMemory();

    // Query information - instance from pid
    // Expect failure as shared memory does not exist
    {
        const ara::core::Result<ara::core::Optional<FindProcessResult>> res
            = FindProcess(static_cast<pid_t>(1), &logger).GetResult();
        EXPECT_EQ(res.HasValue(), false);
        EXPECT_EQ(res.Error().Domain().Id(), ara::exec::FindProcessErrorDomain().Id());
        EXPECT_EQ(res.Error().Value(), static_cast<int32_t>(ara::exec::FindProcessErrc::kSharedMemoryDoesNotExist));
    }

    // Limited lifespan of shared data.
    {  // Create the shared memory and do not remove on delete
        LookupData data;
        auto res = data.CreateSharedMem(apps, &logger, false);
        EXPECT_EQ(res.HasValue(), true);
    }

    // Try to recreate the shared memory with a new LookupData instance... expect failure
    {
        LookupData data2;
        auto res = data2.CreateSharedMem(apps, &logger, true);
        EXPECT_EQ(res.HasValue(), false);
        EXPECT_EQ(res.Error().Domain().Id(), ara::exec::FindProcessErrorDomain().Id());
        EXPECT_EQ(res.Error().Value(), static_cast<int32_t>(ara::exec::FindProcessErrc::kSharedMemoryAlreadyExists));
    }

    // Reopen the existing shared memory and do not remove on delete
    {
        LookupData data3;
        auto res = data3.LoadSharedMem(true);
        EXPECT_EQ(res.HasValue(), true);
    }

    // Limited lifespan of shared data.
    {
        LookupData data;

        // Create the shared memory
        {
            auto res = data.CreateSharedMem(apps, &logger, true);
            EXPECT_EQ(res.HasValue(), true);
        }

        // Query information - instance from pid
        for (size_t index = 0; index < apps.size(); ++index) {
            const ara::core::Result<ara::core::Optional<FindProcessResult>> res
                = FindProcess(static_cast<pid_t>(apps[index].GetPID()), &logger).GetResult();

            EXPECT_EQ(res.HasValue(), true);
            EXPECT_EQ(res.Value().has_value(), true);
            EXPECT_STREQ(res.Value()->process.ToString().data(), apps[index].GetProcessSpecifier().ToString().data());
            EXPECT_EQ(res.Value()->isPlatformApplication, apps[index].IsPlatformApplication());
        }

        // Query information - nonexisting pid
        {
            const ara::core::Result<ara::core::Optional<FindProcessResult>> res
                = FindProcess(static_cast<pid_t>(1000), &logger).GetResult();
            // Lookupsuccessfull...
            EXPECT_EQ(res.HasValue(), true);
            //.. but no data found
            EXPECT_EQ(res.Value().has_value(), false);
        }

        // Change pid of index 0 to 1000
        {
            auto res = data.UpdatePID(apps[0].GetProcessSpecifier(), static_cast<pid_t>(1000), true, &logger);
            EXPECT_EQ(res.HasValue(), true);
        }

        // Current State
        // Idx App       PID
        //   0 "app1"     -> 1000
        //   1 "app2" -> 2
        //   2 "app3" -> 3
        //   3 "app34 -> 4

        // Query information - nonexisting pid
        {
            const ara::core::Result<ara::core::Optional<FindProcessResult>> res
                = FindProcess(static_cast<pid_t>(1), &logger).GetResult();
            // Lookupsuccessfull...
            EXPECT_EQ(res.HasValue(), true);
            //.. but no data found
            EXPECT_EQ(res.Value().has_value(), false);
        }

        // Query information - updated pid
        {
            const ara::core::Result<ara::core::Optional<FindProcessResult>> res
                = FindProcess(static_cast<pid_t>(1000), &logger).GetResult();
            EXPECT_EQ(res.HasValue(), true);
            EXPECT_EQ(res.Value().has_value(), true);
            EXPECT_STREQ(res.Value()->process.ToString().data(), apps[0].GetProcessSpecifier().ToString().data());
            EXPECT_EQ(res.Value()->isPlatformApplication, apps[0].IsPlatformApplication());
        }

        // Set to pid of other running process... other process shall be set to terminated
        {
            auto res = data.UpdatePID(apps[1].GetProcessSpecifier(), static_cast<pid_t>(3), true, &logger);
            EXPECT_EQ(res.HasValue(), true);
        }

        // Current State
        // Idx App       PID
        //   0 "app1" -> 1000
        //   1 "app2" -> 3
        //   2 "app3" -> 0 (Terminated)
        //   3 "app3" -> 4

        // Query information - updated pid
        {
            const ara::core::Result<ara::core::Optional<FindProcessResult>> res
                = FindProcess(static_cast<pid_t>(3), &logger).GetResult();
            EXPECT_EQ(res.HasValue(), true);
            EXPECT_EQ(res.Value().has_value(), true);
            EXPECT_STREQ(res.Value()->process.ToString().data(), apps[1].GetProcessSpecifier().ToString().data());
            EXPECT_EQ(res.Value()->isPlatformApplication, apps[1].IsPlatformApplication());
        }

        // Query information - Terminated process
        {
            const ara::core::Result<ara::core::Optional<LookupAppEntry>> res
                = data.FindProcessFromProcessSpecifier(apps[2].GetProcessSpecifier(), &logger);
            EXPECT_EQ(res.HasValue(), true);
            EXPECT_EQ(res.Value().has_value(), true);
            EXPECT_EQ(res.Value()->GetPID(), LookupAppEntry::kInvalidPid);
        }
    }

    // Open shared data via LoadSharedMem
    // Should fail. shared memory marked for deletion
    {
        LookupData data;
        auto res = data.LoadSharedMem();
        EXPECT_EQ(res.HasValue(), false);
        EXPECT_EQ(res.Error().Domain().Id(), ara::exec::FindProcessErrorDomain().Id());
        EXPECT_EQ(res.Error().Value(), static_cast<int32_t>(ara::exec::FindProcessErrc::kSharedMemoryDoesNotExist));
    }
}
