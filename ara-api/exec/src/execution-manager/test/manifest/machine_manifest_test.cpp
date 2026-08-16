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

#include "ara/exec/internal/config/machine_manifest.h"

#include <gtest/gtest.h>
#include <chrono>

using ara::exec::internal::config::State;
using ara::exec::internal::config::FunctionGroup;
using ara::exec::internal::config::ResourceGroup;
using ara::exec::internal::config::EnterExitTimeout;

TEST(ExecMachineManifestTest, Loading)
{
    ara::exec::internal::config::MachineManifest machine_manifest("machine_manifest_test.json");

    const EnterExitTimeout& default_application_timeout = machine_manifest.GetDefaultProcessTimeout();
    EXPECT_FALSE(default_application_timeout.GetEnterTimeout().has_value());
    EXPECT_EQ(std::chrono::nanoseconds(1000002U).count(), default_application_timeout.GetExitTimeout().count());

    const ara::core::Vector<ara::core::String> environmentVariables = machine_manifest.GetEnvironmentVariables();
    ASSERT_EQ(environmentVariables.size(), 1);
    EXPECT_EQ(environmentVariables[0], "environment_variable");

    const ara::core::Vector<State>& machine_states = machine_manifest.GetMachineStates();
    ASSERT_EQ(7U, machine_states.size());
    EXPECT_STREQ("Driving", machine_states[0].GetName().c_str());
    EXPECT_STREQ("Parking", machine_states[1].GetName().c_str());
    EXPECT_STREQ("Leaving", machine_states[2].GetName().c_str());

    const ara::core::Vector<FunctionGroup>& function_groups = machine_manifest.GetFunctionGroups();
    ASSERT_EQ(2U, function_groups.size());
    EXPECT_TRUE("Pedestrian_Protection" == function_groups[0].GetName());
    ASSERT_EQ(2U, function_groups[0].GetStates().size());
    EXPECT_STREQ("Off", function_groups[0].GetStates()[0].GetName().c_str());
    EXPECT_STREQ("On", function_groups[0].GetStates()[1].GetName().c_str());

    const ara::core::Vector<ResourceGroup>& resource_groups = machine_manifest.GetResourceGroups();
    ASSERT_EQ(3U, resource_groups.size());
    EXPECT_STREQ("Resource Group SM", resource_groups[0].GetName().c_str());
    EXPECT_EQ(80U, resource_groups[0].GetCpuUsage());
    EXPECT_EQ(500000000U, resource_groups[0].GetMemUsage());
    EXPECT_STREQ("ResourceGroupIAM", resource_groups[1].GetName().c_str());
    EXPECT_EQ(80U, resource_groups[1].GetCpuUsage());
    EXPECT_EQ(500000000U, resource_groups[1].GetMemUsage());
    EXPECT_STREQ("ResourceGroup1", resource_groups[2].GetName().c_str());
    EXPECT_EQ(95U, resource_groups[2].GetCpuUsage());
    EXPECT_EQ(2000000000U, resource_groups[2].GetMemUsage());
}
