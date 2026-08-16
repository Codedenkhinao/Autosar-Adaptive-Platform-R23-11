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

#include <memory>
using std::make_shared;

#include "boost/property_tree/ptree.hpp"

#include "gtest/gtest.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;

#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "dcm/service/service_dispatch_table.h"
using ara::diag::dcm::service::ServiceDispatchTable;
#include "service/processors/0x10_session_control.h"
using ara::diag::dcm::service::SessionControl;
#include "service/processors/0x22_read_did.h"
using ara::diag::dcm::service::ReadDid;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "service/service_not_supported_processor.h"
using ara::diag::dcm::service::ServiceNotSupportedProcessor;
#include "test/stub_plugin_factory.h"
using ara::diag::test::PluginFactoryStub;

namespace
{

struct ServiceDispatchTableFixture : ara::diag::internal::test::DiagBaseTest
{
    ServiceDispatchTable service_dispatch_table_;
    boost::property_tree::ptree config_;
    PluginFactoryStub root_factory_;

    ServiceDispatchTableFixture()
        : config_(StringToPropertyTree(R"..({ "multiplexer": [], "allowedSessions": [1,2,3,4] }).."))
    { }
};

}  // namespace

TEST_F(ServiceDispatchTableFixture, DuplicateProcessor)
{
    const auto sid = UdsServices::kReadDataByIdentifier;
    EXPECT_NO_THROW(
        service_dispatch_table_.AddServiceProcessor(sid, std::make_shared<ReadDid>(root_factory_, config_)));
    EXPECT_THROW(service_dispatch_table_.AddServiceProcessor(sid, std::make_shared<ReadDid>(root_factory_, config_)),
        std::invalid_argument);
}

TEST_F(ServiceDispatchTableFixture, HandleMessage_GOOD)
{
    EXPECT_NO_THROW(service_dispatch_table_.AddServiceProcessor(
        UdsServices::kReadDataByIdentifier, std::make_shared<ReadDid>(root_factory_, config_)));

    ServiceProcessor::Ptr service_processor;
    EXPECT_NO_THROW(
        service_processor = service_dispatch_table_.GetServiceProcessor(UdsServices::kReadDataByIdentifier));
    EXPECT_NE(service_processor.get(), nullptr);
    EXPECT_EQ(service_processor->GetName(), "ReadDID");
}

TEST_F(ServiceDispatchTableFixture, HandleMessage_GOOD_TwoProcessors_ReadDID)
{
    EXPECT_NO_THROW(service_dispatch_table_.AddServiceProcessor(
        UdsServices::kReadDataByIdentifier, std::make_shared<ReadDid>(root_factory_, config_)));
    EXPECT_NO_THROW(service_dispatch_table_.AddServiceProcessor(
        UdsServices::kDiagnosticSessionControl, std::make_shared<SessionControl>(boost::property_tree::ptree())));

    ServiceProcessor::Ptr service_processor;
    EXPECT_NO_THROW(
        service_processor = service_dispatch_table_.GetServiceProcessor(UdsServices::kReadDataByIdentifier));
    EXPECT_NE(service_processor.get(), nullptr);
    EXPECT_EQ(service_processor->GetName(), "ReadDID");
}

TEST_F(ServiceDispatchTableFixture, HandleMessage_GOOD_TwoProcessors_SessionControl)
{
    EXPECT_NO_THROW(service_dispatch_table_.AddServiceProcessor(
        UdsServices::kReadDataByIdentifier, std::make_shared<ReadDid>(root_factory_, config_)));
    EXPECT_NO_THROW(service_dispatch_table_.AddServiceProcessor(
        UdsServices::kDiagnosticSessionControl, std::make_shared<SessionControl>(boost::property_tree::ptree())));

    ServiceProcessor::Ptr service_processor;
    EXPECT_NO_THROW(
        service_processor = service_dispatch_table_.GetServiceProcessor(UdsServices::kDiagnosticSessionControl));
    EXPECT_NE(service_processor.get(), nullptr);
    EXPECT_EQ(service_processor->GetName(), "SessionControl");
}

TEST_F(ServiceDispatchTableFixture, HandleMessage_NACK)
{
    ServiceProcessor::Ptr service_processor;
    EXPECT_NO_THROW(service_processor = service_dispatch_table_.GetServiceProcessor(UdsServices::kUdsService_0x00));
    EXPECT_NE(service_processor.get(), nullptr);
    EXPECT_EQ(service_processor->GetName(), "ServiceNotSupportedProcessor");
}
