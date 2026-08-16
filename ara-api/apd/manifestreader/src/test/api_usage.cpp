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

#include "apd/manifestreader/manifest_reader.h"

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include "ara/core/vector.h"
#include "ara/core/string.h"
#include "ara/core/optional.h"

using ara::core::String;

namespace
{

struct TestStruct
{
    ara::core::Optional<bool> question;
    ara::core::String s;
};

}  // namespace

MR_HEADER(TestStruct)
    MR_OPTIONAL_FIELD("question", question)
    MR_FIELD("s", s)
MR_FOOTER

namespace apd
{
namespace manifestreader
{
namespace test
{

/// @brief Tests the ManifestHelper implementation
class ApiUsageTest : public ::testing::Test
{
public:
    void SetUp() override
    { }

    void TearDown() override
    { }

private:
};

TEST_F(ApiUsageTest, OptionalValuesInStruct)
{
    // json
    // {
    //     "TestStruct3" :
    //     {
    //         "s" : "String"
    //     },
    //     "TestStruct4" :
    //     {
    //         "question" : true,
    //         "s" : "String"
    //     }
    // }

    ara::core::String manifestPath = "PATH";
    auto manifestRes = OpenManifest(manifestPath);
    if (!manifestRes) {
        return;
    }
    auto manifest = std::move(manifestRes).Value();

    auto res = manifest->GetValue<TestStruct>("TestStruct3");
    if (!res) {
        return;
    }
    TestStruct target = std::move(res).Value();
    (void)target;

    res = manifest->GetValue<TestStruct>("TestStruct4");
    if (!res) {
        return;
    }
    TestStruct target2 = std::move(res).Value();
    (void)target2;
}

TEST_F(ApiUsageTest, ExecutionManifestSample)
{
    // Target json
    // Current code to read this is situated in exec/src/execution-manager/src/config/execution_manifest.cpp
    // and exec/src/execution-manager/src/config/startup_configuration.cpp
    // {
    //     "process_name" : "vcc_indicator_instance",
    //     "logtrace_process_id":"",
    //     "logtrace_process_desc":"",
    //     "logtrace_log_mode":"",
    //     "logtrace_default_log_level":"",
    //     "logtrace_file_path":"",
    //     "executable" :
    //     {
    //         "minimum_timer_granularity":1000,
    //         "platform_level":true
    //     },
    //     "startup_configs":[
    //        {
    //           "dependencies":[
    //              {
    //                 "process":"ara_dlt_daemon",
    //                 "state":"Running"
    //              },
    //              {
    //                 "process":"ara_someip_routing_daemon",
    //                 "state":"Running"
    //              }
    //           ],
    //           "function_group_states":[
    //               {
    //                  "function_group" : "MachineState",
    //                  "state" : "Startup"
    //               },
    //               {
    //                  "function_group" : "MachineState",
    //                  "state" : "Driving"
    //               }
    //           ],
    //           "resource_group":"ResourceGroup1",
    //           "scheduling_policy":"SCHEDULING-POLICY-ROUND-ROBIN",
    //           "scheduling_priority":"12",
    //           "environment_vars":[
    //              {
    //                 "name":"VSOMEIP_CONFIGURATION",
    //                 "value":"/opt/package_manager/etc/vsomeip.json"
    //              }
    //           ],
    //           "arguments":[
    //
    //           ]
    //        }
    //     ],
    //     "service_instance_to_port_prototype_mapping" :
    //     [
    //       {
    //         "port" : "/ara/demo/swc/vcc_indicator_swc/ClimateControlRPort",
    //         "service-instance" : "/ara/demo/instance/VehicleClimateControlRequired"
    //       },
    //       {
    //         "port" : "/ara/demo/swc/vcc_indicator_swc/ClimateControlRPort",
    //         "service-instance" : "/ara/demo/instance/AnotherVehicleClimateControlRequired"
    //       }
    //     ]
    // }

    ara::core::String manifestPath = "PATH";
    auto manifestRes = OpenManifest(manifestPath);
    if (!manifestRes) {
        return;
    }
    auto manifest = std::move(manifestRes).Value();

    auto processNameRes = manifest->GetValue<ara::core::String>("process_name");
    if (!processNameRes) {
        return;
    }
    String processName = processNameRes.Value();

    auto minimum_timer_granularityRes = manifest->GetValue<uint64_t>("executable.minimum_timer_granularity");
    if (!minimum_timer_granularityRes) {
        return;
    }
    uint64_t minimum_timer_granularity = minimum_timer_granularityRes.Value();
    (void)minimum_timer_granularity;

    auto platformLevelRes = manifest->GetValue<bool>("executable.platform_level");
    if (!platformLevelRes) {
        return;
    }
    bool platformLevel = platformLevelRes.Value();
    (void)platformLevel;

    auto logtrace_process_idRes = manifest->GetValue<uint64_t>("logtrace_process_id");
    if (!logtrace_process_idRes) {
        return;
    }
    uint64_t logtrace_process_id = logtrace_process_idRes.Value();
    (void)logtrace_process_id;

    auto logtrace_process_descRes = manifest->GetValue<ara::core::String>("logtrace_process_desc");
    if (!logtrace_process_descRes) {
        return;
    }
    ara::core::String logtrace_process_desc = logtrace_process_descRes.Value();
    (void)logtrace_process_desc;

    auto logtrace_log_modeRes = manifest->GetValue<uint64_t>("logtrace_log_mode");
    if (!logtrace_log_modeRes) {
        return;
    }
    uint64_t logtrace_log_mode = logtrace_log_modeRes.Value();
    (void)logtrace_log_mode;

    auto logtrace_default_log_levelRes = manifest->GetValue<uint64_t>("logtrace_default_log_level");
    if (!logtrace_default_log_levelRes) {
        return;
    }
    uint64_t logtrace_default_log_level = logtrace_default_log_levelRes.Value();
    (void)logtrace_default_log_level;

    auto logtrace_file_pathRes = manifest->GetValue<ara::core::String>("logtrace_file_path");
    if (!logtrace_file_pathRes) {
        return;
    }
    ara::core::String logtrace_file_path = logtrace_file_pathRes.Value();

    auto service_instance_to_port_prototype_mappingRes
        = manifest->Iterate("service_instance_to_port_prototype_mapping", [](ManifestNode const& node) {
              auto portRes = node.GetValue<ara::core::String>("port");
              if (!portRes) {
                  return;
              }
              ara::core::String port = portRes.Value();

              auto serviceInstanceRes = node.GetValue<ara::core::String>("service-instance");
              if (!serviceInstanceRes) {
                  return;
              }
              ara::core::String serviceInstance = serviceInstanceRes.Value();
          });
    if (!service_instance_to_port_prototype_mappingRes) {
        return;
    }

    auto startup_configsRes = manifest->Iterate("startup_configs", [](ManifestNode const& node) {
        auto dependenciesRes = node.Iterate("dependencies", [](ManifestNode const& depNode) {
            auto processRes = depNode.GetValue<ara::core::String>("process");
            if (!processRes) {
                return;
            }
            ara::core::String process = processRes.Value();

            auto stateRes = depNode.GetValue<ara::core::String>("state");
            if (!stateRes) {
                return;
            }
            ara::core::String state = stateRes.Value();
        });
        if (!dependenciesRes) {
            return;
        }

        auto function_group_statesRes = node.Iterate("function_group_states", [](ManifestNode const& statesNode) {
            auto function_groupRes = statesNode.GetValue<ara::core::String>("function_group");
            if (!function_groupRes) {
                return;
            }
            ara::core::String function_group = function_groupRes.Value();

            auto stateRes = statesNode.GetValue<ara::core::String>("state");
            if (!stateRes) {
                return;
            }
            ara::core::String state = stateRes.Value();
        });
        if (!function_group_statesRes) {
            return;
        }

        auto environment_varsRes = node.Iterate("environment_vars", [](ManifestNode const& varsNode) {
            auto nameRes = varsNode.GetValue<ara::core::String>("name");
            if (!nameRes) {
                return;
            }
            ara::core::String name = nameRes.Value();

            auto valueRes = varsNode.GetValue<ara::core::String>("value");
            if (!valueRes) {
                return;
            }
            ara::core::String value = valueRes.Value();
        });
        if (!environment_varsRes) {
            return;
        }

        auto argumentsRes = node.Iterate("arguments", [](ManifestNode const& argNode) {
            (void)argNode;
            // read some arguments here
        });
        if (!argumentsRes) {
            return;
        }

        auto resource_groupRes = node.GetValue<ara::core::String>("resource_group");
        if (!resource_groupRes) {
            return;
        }
        ara::core::String resource_group = resource_groupRes.Value();

        auto scheduling_policyRes = node.GetValue<ara::core::String>("scheduling_policy");
        if (!scheduling_policyRes) {
            return;
        }
        ara::core::String scheduling_policy = scheduling_policyRes.Value();
        (void)scheduling_policy;

        auto scheduling_priorityRes = node.GetValue<uint64_t>("scheduling_priority");
        if (!scheduling_priorityRes) {
            return;
        }
        uint64_t scheduling_priority = scheduling_priorityRes.Value();
        (void)scheduling_priority;
    });

    if (!startup_configsRes) {
        return;
    }
}

}  // namespace test
}  // namespace manifestreader
}  // namespace apd
