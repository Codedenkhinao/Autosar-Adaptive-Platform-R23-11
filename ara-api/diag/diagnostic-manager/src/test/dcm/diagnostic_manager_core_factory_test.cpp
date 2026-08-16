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

#include <tuple>

#include "boost/property_tree/ptree.hpp"
#include "gtest/gtest.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "dcm/service/diagnostic_manager_core_factory.h"
using ara::diag::dcm::service::DiagnosticManagerCoreFactory;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "test/stub_plugin_factory.h"
using ara::diag::test::PluginFactoryStub;

namespace
{

typedef std::tuple<const char*, boost::property_tree::ptree&> InnerParamType;
typedef std::tuple<UdsServices, ara::core::String> ParamType;

struct DiagnosticManagerCoreFactoryFixture : ara::diag::internal::test::DiagBaseTest
{
    PluginFactoryStub root_factory_;
    DiagnosticManagerCoreFactory factory_;
    ServiceProcessor::Ptr processor_;
    boost::property_tree::ptree config_;

    virtual ~DiagnosticManagerCoreFactoryFixture() = default;
};

class DiagnosticManagerCoreFactoryFixture_WithSid
    : public DiagnosticManagerCoreFactoryFixture
    , public ::testing::WithParamInterface<UdsServices>
{ };

class DiagnosticManagerCoreFactoryFixture_WithSidAndName
    : public DiagnosticManagerCoreFactoryFixture
    , public ::testing::WithParamInterface<ParamType>
{
public:
    UdsServices sid_;
    ara::core::String class_name_;

    void SetUp()
    {
        sid_ = std::get<0>(GetParam());
        class_name_ = std::get<1>(GetParam());
    }
};

class DiagnosticManagerCoreFactoryFixture_WithSidAndNameAndSession
    : public DiagnosticManagerCoreFactoryFixture_WithSidAndName
{ };

class DiagnosticManagerCoreFactoryFixture_WithSidAndNameNoSession
    : public DiagnosticManagerCoreFactoryFixture_WithSidAndName
{ };

}  // namespace

TEST_P(DiagnosticManagerCoreFactoryFixture_WithSid, WrongClassname)
{
    EXPECT_NO_THROW(processor_ = factory_.CreateServiceProcessor(GetParam(), "NoClass", config_, root_factory_));
    EXPECT_EQ(nullptr, processor_);
}

TEST_P(DiagnosticManagerCoreFactoryFixture_WithSidAndNameNoSession, EmptyConfig)
{
    EXPECT_NO_THROW(processor_ = factory_.CreateServiceProcessor(sid_, class_name_, config_, root_factory_));
    EXPECT_NE(nullptr, processor_);
}

TEST_P(DiagnosticManagerCoreFactoryFixture_WithSidAndNameAndSession, EmptyConfig)
{
    EXPECT_THROW(
        processor_ = factory_.CreateServiceProcessor(sid_, class_name_, config_, root_factory_), std::runtime_error);
    EXPECT_EQ(nullptr, processor_);
}

TEST_P(DiagnosticManagerCoreFactoryFixture_WithSidAndNameAndSession, ValidConfig)
{
    config_ = StringToPropertyTree(R"..({ "multiplexer": [], "allowedSessions": [] })..");
    EXPECT_NO_THROW(processor_ = factory_.CreateServiceProcessor(sid_, class_name_, config_, root_factory_));
    EXPECT_NE(nullptr, processor_);
}

TEST_P(DiagnosticManagerCoreFactoryFixture_WithSidAndNameAndSession, NoMultiplexer)
{
    config_ = StringToPropertyTree(R"..({ "allowedSessions": [] })..");
    EXPECT_THROW(
        processor_ = factory_.CreateServiceProcessor(sid_, class_name_, config_, root_factory_), std::runtime_error);
    EXPECT_EQ(nullptr, processor_);
}

TEST_P(DiagnosticManagerCoreFactoryFixture_WithSidAndNameAndSession, NoSession)
{
    config_ = StringToPropertyTree(R"..({ "multiplexer": [] })..");
    EXPECT_NO_THROW(processor_ = factory_.CreateServiceProcessor(sid_, class_name_, config_, root_factory_));
    EXPECT_NE(nullptr, processor_);
}

INSTANTIATE_TEST_CASE_P(DiagnosticManagerCoreFactory,
    DiagnosticManagerCoreFactoryFixture_WithSid,
    ::testing::Range(UdsServices::kUdsService_0x00, UdsServices::kNotSupportedService));

INSTANTIATE_TEST_CASE_P(DiagnosticManagerCoreFactory,
    DiagnosticManagerCoreFactoryFixture_WithSidAndNameAndSession,
    ::testing::Combine(::testing::Range(UdsServices::kUdsService_0x00, UdsServices::kNotSupportedService),
        ::testing::Values("builtin_ReadDid", "builtin_WriteDid", "builtin_RoutineService")));

INSTANTIATE_TEST_CASE_P(DiagnosticManagerCoreFactory,
    DiagnosticManagerCoreFactoryFixture_WithSidAndNameNoSession,
    ::testing::Combine(::testing::Range(UdsServices::kUdsService_0x00, UdsServices::kNotSupportedService),
        ::testing::Values("builtin_SessionControl", "builtin_SecurityAccess", "builtin_TesterPresent")));
