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

#include <array>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "ara/iam/ifc/grant/grant.h"
#include "ara/iam/ifc/grant/grant_demo_fc.h"
#include "grant_storage.h"
#include "ara/log/logger.h"
#include "test_environments.h"

TEST(GrantStorage, TestAppendGrantsNoProcessInformation)
{
    using ara::iam::ifc::grant::GrantDemoFC;
    using ara::iam::internal::GrantStorage;

    ara::log::Logger& logger = ara::log::CreateLogger("TEST", "Dummy", ara::log::LogLevel::kOff);

    GrantStorage grantStorage;

    // Try to add grant without process information -> should add nothing
    {
        TestEnvironment0 env0;
        // Set process to nullopt instead of the real value
        ara::core::Result<size_t> addResult
            = grantStorage.AppendGrants(env0.rootApp0EtcACL.GetPath(), ara::core::nullopt, logger);

        ASSERT_EQ(addResult.HasValue(), true);
        ASSERT_EQ(addResult.Value(), 0);
        ASSERT_EQ(grantStorage.GetGrantCount(), 0);
        ASSERT_EQ(grantStorage.HasGrant(env0.rootApp0EtcACLGrant), false);
    }
}

TEST(GrantStorage, TestAppendGrantsReaddGrant)
{
    using ara::iam::ifc::grant::GrantDemoFC;
    using ara::iam::internal::GrantStorage;

    ara::log::Logger& logger = ara::log::CreateLogger("TEST", "Dummy", ara::log::LogLevel::kOff);

    GrantStorage grantStorage;

    // Add one grant
    {
        TestEnvironment0 env0;
        ara::core::Result<size_t> addResult
            = grantStorage.AppendGrants(env0.rootApp0EtcACL.GetPath(), env0.rootApp0EtcManifestProcess, logger);

        ASSERT_EQ(addResult.HasValue(), true);
        ASSERT_EQ(addResult.Value(), 1);
        ASSERT_EQ(grantStorage.GetGrantCount(), 1);
        ASSERT_EQ(grantStorage.HasGrant(env0.rootApp0EtcACLGrant), true);
    }

    // Try to read env0... should not change anything
    {
        TestEnvironment0 env0;
        ara::core::Result<size_t> addResult
            = grantStorage.AppendGrants(env0.rootApp0EtcACL.GetPath(), env0.rootApp0EtcManifestProcess, logger);

        ASSERT_EQ(addResult.HasValue(), true);
        ASSERT_EQ(addResult.Value(), 0);
        ASSERT_EQ(grantStorage.GetGrantCount(), 1);
        ASSERT_EQ(grantStorage.HasGrant(env0.rootApp0EtcACLGrant), true);
    }
}

TEST(GrantStorage, TestAppendGrants)
{
    using ara::iam::ifc::grant::GrantDemoFC;
    using ara::iam::internal::GrantStorage;

    ara::log::Logger& logger = ara::log::CreateLogger("TEST", "Dummy", ara::log::LogLevel::kOff);

    GrantStorage grantStorage;

    // Add one grant
    TestEnvironment0 env0;
    ara::core::Result<size_t> addResult0
        = grantStorage.AppendGrants(env0.rootApp0EtcACL.GetPath(), env0.rootApp0EtcManifestProcess, logger);

    ASSERT_EQ(addResult0.HasValue(), true);
    ASSERT_EQ(addResult0.Value(), 1);

    // Add an environment with more than one grant
    TestEnvironment1 env1;
    ara::core::Result<size_t> addResult1
        = grantStorage.AppendGrants(env1.rootApp1EtcACL.GetPath(), env1.rootApp1EtcManifestProcess, logger);

    ASSERT_EQ(addResult1.HasValue(), true);
    ASSERT_EQ(addResult1.Value(), 2);

    // Check if all grants have been added
    ASSERT_EQ(grantStorage.GetGrantCount(), 3);
    ASSERT_EQ(grantStorage.HasGrant(env0.rootApp0EtcACLGrant), true);
    ASSERT_EQ(grantStorage.HasGrant(env1.rootApp1EtcACLGrant1), true);
    ASSERT_EQ(grantStorage.HasGrant(env1.rootApp1EtcACLGrant2), true);
}

TEST(GrantStorage, TestAppendGrant)
{
    using ara::iam::ifc::grant::GrantDemoFC;
    using ara::iam::internal::GrantStorage;

    GrantStorage grantStorage;
    const GrantDemoFC grant(ara::exec::ProcessSpecifier("proc0"), ara::core::InstanceSpecifier("file0"));

    ASSERT_EQ(grantStorage.HasGrant(grant), false);

    ASSERT_EQ(grantStorage.AppendGrant(nullptr), false);
    ASSERT_EQ(grantStorage.HasGrant(grant), false);

    ASSERT_EQ(grantStorage.AppendGrant(std::make_unique<GrantDemoFC>(grant)), true);
    ASSERT_EQ(grantStorage.HasGrant(grant), true);

    ASSERT_EQ(grantStorage.AppendGrant(std::make_unique<GrantDemoFC>(grant)), false);
    ASSERT_EQ(grantStorage.HasGrant(grant), true);
}

TEST(GrantStorage, TestHasGrantGrantCount)
{
    using ara::iam::ifc::grant::GrantDemoFC;
    using ara::iam::internal::GrantStorage;

    GrantStorage grantStorage;
    const GrantDemoFC grant(ara::exec::ProcessSpecifier("proc0"), ara::core::InstanceSpecifier("file0"));

    ASSERT_EQ(grantStorage.HasAnyGrants(), false);
    ASSERT_EQ(grantStorage.GetGrantCount(), 0);

    grantStorage.AppendGrant(std::make_unique<GrantDemoFC>(grant));

    ASSERT_EQ(grantStorage.HasAnyGrants(), true);
    ASSERT_EQ(grantStorage.GetGrantCount(), 1);
}

TEST(GrantStorage, TestAppendGrantsFromSubfoldersSingleFolder)
{
    using ara::iam::ifc::grant::GrantDemoFC;
    using ara::iam::internal::GrantStorage;

    ara::log::Logger& logger = ara::log::CreateLogger("TEST", "Dummy", ara::log::LogLevel::kOff);

    GrantStorage grantStorage;

    TestEnvironment0 env0;
    ara::core::Result<void> res = grantStorage.AppendGrantsFromSubfolders(env0.root.GetPath(),
        TestEnvironmentBase::kJsonFileSubPathGrants,
        TestEnvironmentBase::kJsonFileSubPathProcess,
        logger);

    ASSERT_EQ(res.HasValue(), true);
    ASSERT_EQ(grantStorage.GetGrantCount(), 1);
    ASSERT_EQ(grantStorage.HasGrant(env0.rootApp0EtcACLGrant), true);
}

TEST(GrantStorage, TestAppendGrantsFromSubfoldersEmptyFolder)
{
    using ara::iam::ifc::grant::GrantDemoFC;
    using ara::iam::internal::GrantStorage;

    ara::log::Logger& logger = ara::log::CreateLogger("TEST", "Dummy", ara::log::LogLevel::kOff);

    GrantStorage grantStorage;

    TestEnvironment3 env3;
    ara::core::Result<void> res = grantStorage.AppendGrantsFromSubfolders(env3.root.GetPath(),
        TestEnvironmentBase::kJsonFileSubPathGrants,
        TestEnvironmentBase::kJsonFileSubPathProcess,
        logger);

    ASSERT_EQ(res.HasValue(), true);
    ASSERT_EQ(grantStorage.GetGrantCount(), 0);
}

TEST(GrantStorage, TestAppendGrantsFromSubfoldersMissingProcess)
{
    using ara::iam::ifc::grant::GrantDemoFC;
    using ara::iam::internal::GrantStorage;

    ara::log::Logger& logger = ara::log::CreateLogger("TEST", "Dummy", ara::log::LogLevel::kOff);

    GrantStorage grantStorage;

    TestEnvironment2 env2;
    ara::core::Result<void> res = grantStorage.AppendGrantsFromSubfolders(env2.root.GetPath(),
        TestEnvironmentBase::kJsonFileSubPathGrants,
        TestEnvironmentBase::kJsonFileSubPathProcess,
        logger);

    ASSERT_EQ(res.HasValue(), true);
    ASSERT_EQ(grantStorage.GetGrantCount(), 0);
}

TEST(GrantStorage, TestAppendGrantsFromSubfoldersComplete)
{
    using ara::iam::ifc::grant::GrantDemoFC;
    using ara::iam::internal::GrantStorage;

    ara::log::Logger& logger = ara::log::CreateLogger("TEST", "Dummy", ara::log::LogLevel::kOff);

    GrantStorage grantStorage;

    TestEnvironmentComplete env;
    ara::core::Result<void> res = grantStorage.AppendGrantsFromSubfolders(env.root.GetPath(),
        TestEnvironmentBase::kJsonFileSubPathGrants,
        TestEnvironmentBase::kJsonFileSubPathProcess,
        logger);

    ASSERT_EQ(res.HasValue(), true);
    ASSERT_EQ(grantStorage.GetGrantCount(), 3);
    ASSERT_EQ(grantStorage.HasGrant(env.rootApp0EtcACLGrant), true);
    ASSERT_EQ(grantStorage.HasGrant(env.rootApp1EtcACLGrant1), true);
    ASSERT_EQ(grantStorage.HasGrant(env.rootApp1EtcACLGrant2), true);
}
