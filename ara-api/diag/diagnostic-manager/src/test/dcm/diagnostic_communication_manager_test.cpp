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

#include "boost/property_tree/ptree.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "common/i_diagnostic_manager_plugin_factory.h"
using ara::diag::common::IDiagnosticManagerPluginFactory;
#include "dcm/diagnostic_communication_manager.h"
using ara::diag::dcm::DCM;

#include "dcm/service/i_service_validation.h"
using ara::diag::dcm::service::ServiceValidation;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "test/stub_service_processor.h"
using ara::diag::test::ServiceProcessorStub;
#include "test/stub_plugin_factory.h"
using ara::diag::test::PluginFactoryStub;

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

namespace
{

const auto& g_configLess = StringToPropertyTree(R"..({
  "Network": {
    "local_ip": "0.0.0.0",
    "UdpPort": 13400,
    "TcpPort": 13400
  },
  "EcuInstance": {
    "diagnosticAddress": 48059
  },
  "Conversation": {
    "WorkerThreads": 0,
    "cmwDiagStatusSvcInstId": 100,
    "p2Timings": []
  },
  "ServiceValidation": [],
  "ServiceProcessors": []
})..");
const auto& g_configFull = StringToPropertyTree(R"..({
  "Network": {
    "local_ip": "0.0.0.0",
    "UdpPort": 13400,
    "TcpPort": 13400
  },
  "EcuInstance": {
    "diagnosticAddress": 48059
  },
  "Conversation": {
    "WorkerThreads": 0,
    "cmwDiagStatusSvcInstId": 100,
    "p2Timings": []
  },
  "ServiceValidation": [{
    "class": "dummy"
  }],
  "ServiceProcessors": [{
    "SID": 16,
    "class": "builtin"
  }]
})..");

class DCMMock : public DCM
{
public:
    using DCM::DCM;
    DCMMock(IDiagnosticManagerPluginFactory& plugin_factory, const boost::property_tree::ptree& config)
        : DCM::DCM(plugin_factory, config)
    { }
    virtual ~DCMMock() = default;
    MOCK_METHOD0(OfferServices, void(void));
    MOCK_METHOD0(StopOfferServices, void(void));
    MOCK_METHOD0(StartHandlers, void());
    MOCK_METHOD0(StopHandlers, void());
};

class DiagnosticManagerPluginFactoryMock : public PluginFactoryStub
{
public:
    using PluginFactoryStub::PluginFactoryStub;
    virtual ~DiagnosticManagerPluginFactoryMock() = default;

    MOCK_METHOD4(CreateServiceProcessor,
        ServiceProcessor::Ptr(const uint8_t untyped_sid,
            const ara::core::String& class_name,
            const boost::property_tree::ptree& config,
            IDiagnosticManagerPluginFactory&));
    MOCK_METHOD2(GetServiceValidation,
        ServiceValidation::Ptr(const ara::core::String&, const boost::property_tree::ptree& config));
};

}  // namespace

struct Lifecycle : ara::diag::internal::test::DiagBaseTest
{ };

TEST_F(Lifecycle, Main)
{
    DiagnosticManagerPluginFactoryMock plugin_factory{};

    EXPECT_CALL(plugin_factory, CreateServiceProcessor(::testing::_, ::testing::_, ::testing::_, ::testing::_))
        .Times(0);
    EXPECT_CALL(plugin_factory, GetServiceValidation(::testing::_, ::testing::_)).Times(0);

    DCMMock dcm{plugin_factory, g_configLess};
    testing::internal::CaptureStdout();
    EXPECT_CALL(dcm, StartHandlers()).Times(1);
    EXPECT_CALL(dcm, OfferServices()).Times(1);
    EXPECT_CALL(dcm, StopHandlers()).Times(1);

    EXPECT_NO_THROW(dcm.SignalShutdown());
    EXPECT_NO_THROW(dcm.Main());
    const auto output = testing::internal::GetCapturedStdout();
    EXPECT_THAT(output, ::testing::HasSubstr("Causing SignalShutdown()"));
    EXPECT_THAT(output, ::testing::HasSubstr("DCM initializing"));
    EXPECT_THAT(output, ::testing::HasSubstr("Skipping Run()"));
    EXPECT_THAT(output, ::testing::HasSubstr("DCM shutting down"));
}

TEST_F(Lifecycle, Initialize)
{
    DiagnosticManagerPluginFactoryMock plugin_factory{};

    auto service_processor = std::make_shared<ServiceProcessorStub>();

    auto notification_processor = std::make_shared<ServiceValidation>("dummy");

    EXPECT_CALL(plugin_factory, CreateServiceProcessor(0x10, ara::core::String{"builtin"}, ::testing::_, ::testing::_))
        .WillOnce(::testing::Return(service_processor));

    EXPECT_CALL(plugin_factory, GetServiceValidation(ara::core::String{"dummy"}, ::testing::_))
        .WillOnce(::testing::Return(notification_processor));

    DCMMock dcm{plugin_factory, g_configFull};
    testing::internal::CaptureStdout();
    EXPECT_CALL(dcm, StartHandlers()).Times(1);
    EXPECT_CALL(dcm, OfferServices()).Times(1);
    EXPECT_NO_THROW(dcm.Initialize());

    const auto captured_stdout = testing::internal::GetCapturedStdout();
    EXPECT_THAT(captured_stdout, ::testing::HasSubstr("DCM initializing"));
}

TEST_F(Lifecycle, Run)
{
    PluginFactoryStub plugin_factory{};
    DCM dcm{plugin_factory, g_configLess};

    testing::internal::CaptureStdout();
    EXPECT_NO_THROW(dcm.Run());
    EXPECT_THAT(testing::internal::GetCapturedStdout(), ::testing::HasSubstr("DCM running"));
}

TEST_F(Lifecycle, Shutdown)
{
    PluginFactoryStub plugin_factory{};
    DCM dcm{plugin_factory, g_configLess};

    testing::internal::CaptureStdout();
    EXPECT_NO_THROW(dcm.Shutdown());
    EXPECT_THAT(testing::internal::GetCapturedStdout(), ::testing::HasSubstr("DCM shutting down"));
}
