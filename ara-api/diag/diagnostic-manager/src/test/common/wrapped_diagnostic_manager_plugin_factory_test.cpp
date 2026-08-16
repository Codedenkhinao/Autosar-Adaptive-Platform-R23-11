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
using std::make_unique;

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "diag_base_test.h"

#include "boost/property_tree/ptree.hpp"

#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "common/wrapped_diagnostic_manager_plugin_factory.h"
using ara::diag::common::WrappedDiagnosticManagerPluginFactory;
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "dcm/service/i_service_validation.h"
using ara::diag::dcm::service::ServiceValidation;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;
#include "test/stub_did_handler.h"
using ara::diag::test::DidHandlerStub;
#include "dcm/service/processors/did_handler.h"
using ara::diag::dcm::service::DidHandler;
#include "dcm/service/processors/routine_handler.h"
using ara::diag::dcm::service::RoutineStatus;
using ara::diag::dcm::service::RoutineServiceSubFunction;
using ara::diag::dcm::service::RoutineHandler;
#include "common/exception/service_handler_not_found.h"
using ara::diag::common::exception::ServiceHandlerNotFound;
#include "common/exception/service_processor_not_found.h"
using ara::diag::common::exception::ServiceProcessorNotFound;
#include "common/exception/service_validation_not_found.h"
using ara::diag::common::exception::ServiceValidationNotFound;
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;
#include "test/stub_service_processor.h"
using ara::diag::test::ServiceProcessorStub;
#include "test/stub_plugin_factory.h"
using ara::diag::test::PluginFactoryStub;

namespace
{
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
    MOCK_METHOD2(GetDidHandler, DidHandler::Ptr(uint16_t, const boost::property_tree::ptree&));
    MOCK_METHOD2(GetRoutineHandler, RoutineHandler::Ptr(uint16_t, const boost::property_tree::ptree&));
    MOCK_METHOD2(GetServiceValidation,
        ServiceValidation::Ptr(const ara::core::String&, const boost::property_tree::ptree& config));
};

class TestRoutineHandler : public RoutineHandler
{
public:
    using RoutineHandler::RoutineHandler;
    virtual ~TestRoutineHandler() = default;

    RoutineResult HandleStart(const ByteVector& /*request*/) override
    {
        return {RoutineStatus::kERoutineNoError, {}};
    }
    RoutineResult HandleStop(const ByteVector& /*request*/) override
    {
        return {RoutineStatus::kERoutineNoError, {}};
    }
    RoutineResult HandleRequestResult(const ByteVector& /*request*/) override
    {
        return {RoutineStatus::kERoutineNoError, {}};
    }
    RoutineResult ChkStartRoutineServiceRequestValid(const ByteVector& /*request*/) override
    {
        return {RoutineStatus::kERoutineNoError, {}};
    }
    RoutineResult ChkStopRoutineServiceRequestValid(const ByteVector& /*request*/) override
    {
        return {RoutineStatus::kERoutineNoError, {}};
    }
    bool IsRoutineSupportedInSession(SessionType /*session*/) override
    {
        return true;
    }
    bool IsSubFunctionSupported(RoutineServiceSubFunction /*sub_function*/) override
    {
        return true;
    }
};

class TestPluginFactory : public WrappedDiagnosticManagerPluginFactory
{
public:
    using WrappedDiagnosticManagerPluginFactory::WrappedDiagnosticManagerPluginFactory;
    virtual ~TestPluginFactory() = default;

    void ClearPlugins()
    {
        plugin_factories_.clear();
    }

    template <class T>
    void AddPlugin(T& plugin)
    {
        plugin_factories_.push_back(plugin);
    }

    void UnloadPlugin()
    {
        plugin_factories_.pop_back();
    }
};

struct WrappedDiagnosticManagerPluginFactoryFixture : ara::diag::internal::test::DiagBaseTest
{
    std::unique_ptr<TestPluginFactory> factory_;
    boost::property_tree::ptree empty_config_;
    PluginFactoryStub root_factory_;
    std::shared_ptr<DiagnosticManagerPluginFactoryMock> mock_factory_;

    WrappedDiagnosticManagerPluginFactoryFixture()
        : factory_(std::make_unique<TestPluginFactory>(StringToPropertyTree(R"..({
            "Plugins": [
              {
                "path": "some/invalid/path"
              },
              {
                "path": "some/other/invalid/path"
              }
            ]
          })..")))
        , mock_factory_(std::make_shared<DiagnosticManagerPluginFactoryMock>())
    {
        factory_->ClearPlugins();
        factory_->AddPlugin(mock_factory_);
    }
};
}  // namespace

TEST_F(WrappedDiagnosticManagerPluginFactoryFixture, InvalidProcessor)
{
    ServiceProcessor::Ptr processor;
    EXPECT_CALL(*mock_factory_,
        CreateServiceProcessor(0, ara::core::String{"NoClass"}, ::testing::Eq(empty_config_), ::testing::_))
        .WillOnce(::testing::Return(ServiceProcessor::Ptr()));
    EXPECT_THROW(
        processor = factory_->CreateServiceProcessor(0, ara::core::String{"NoClass"}, empty_config_, root_factory_),
        ServiceProcessorNotFound);
    EXPECT_EQ(processor, nullptr);
}

TEST_F(WrappedDiagnosticManagerPluginFactoryFixture, GetProcessor_SingleFactory)
{
    auto service_processor = std::make_shared<ServiceProcessorStub>();

    EXPECT_CALL(*mock_factory_,
        CreateServiceProcessor(0, ara::core::String{"NoClass"}, ::testing::Eq(empty_config_), ::testing::_))
        .WillOnce(::testing::Return(service_processor));

    ServiceProcessor::Ptr processor;

    EXPECT_NO_THROW(
        processor = factory_->CreateServiceProcessor(0, ara::core::String{"NoClass"}, empty_config_, root_factory_));
    EXPECT_NE(nullptr, processor);
    EXPECT_EQ(processor, service_processor);
}

TEST_F(WrappedDiagnosticManagerPluginFactoryFixture, GetProcessor_DoubleFactory_First)
{
    auto service_processor = std::make_shared<ServiceProcessorStub>();

    auto mock_factory_2_ = std::make_shared<PluginFactoryStub>();
    factory_->AddPlugin(mock_factory_2_);

    EXPECT_CALL(*mock_factory_,
        CreateServiceProcessor(0, ara::core::String{"NoClass"}, ::testing::Eq(empty_config_), ::testing::_))
        .WillOnce(::testing::Return(service_processor));

    ServiceProcessor::Ptr processor;

    EXPECT_NO_THROW(
        processor = factory_->CreateServiceProcessor(0, ara::core::String{"NoClass"}, empty_config_, root_factory_));
    EXPECT_NE(nullptr, processor);
    EXPECT_EQ(processor, service_processor);
}

TEST_F(WrappedDiagnosticManagerPluginFactoryFixture, GetProcessor_DoubleFactory_Second)
{
    auto service_processor = std::make_shared<ServiceProcessorStub>();

    auto mock_factory_2_ = std::make_shared<DiagnosticManagerPluginFactoryMock>();
    factory_->AddPlugin(mock_factory_2_);

    EXPECT_CALL(*mock_factory_,
        CreateServiceProcessor(0, ara::core::String{"NoClass"}, ::testing::Eq(empty_config_), ::testing::_))
        .WillOnce(::testing::Return(ServiceProcessor::Ptr()));

    EXPECT_CALL(*mock_factory_2_,
        CreateServiceProcessor(0, ara::core::String{"NoClass"}, ::testing::Eq(empty_config_), ::testing::_))
        .WillOnce(::testing::Return(service_processor));

    ServiceProcessor::Ptr processor;

    EXPECT_NO_THROW(
        processor = factory_->CreateServiceProcessor(0, ara::core::String{"NoClass"}, empty_config_, root_factory_));
    EXPECT_NE(nullptr, processor);
    EXPECT_EQ(processor, service_processor);
}

TEST_F(WrappedDiagnosticManagerPluginFactoryFixture, GetDidHandler)
{
    auto did_handler = std::make_shared<DidHandlerStub>(1);
    EXPECT_CALL(*mock_factory_, GetDidHandler(::testing::_, ::testing::_)).WillOnce(::testing::Return(did_handler));
    DidHandler::Ptr result;
    EXPECT_NO_THROW(result = factory_->GetDidHandler(3, empty_config_));
    EXPECT_EQ(result, did_handler);
}

TEST_F(WrappedDiagnosticManagerPluginFactoryFixture, GetDidHandler_NoneFound)
{
    EXPECT_CALL(*mock_factory_, GetDidHandler(::testing::_, ::testing::_))
        .WillOnce(::testing::Return(DidHandler::Ptr()));
    DidHandler::Ptr result;
    EXPECT_EQ(result, nullptr);
    EXPECT_THROW(result = factory_->GetDidHandler(3, empty_config_), ServiceHandlerNotFound);
    EXPECT_EQ(result, nullptr);
}

TEST_F(WrappedDiagnosticManagerPluginFactoryFixture, GetRoutineHandler)
{
    auto did_handler = std::make_shared<TestRoutineHandler>(3);
    EXPECT_CALL(*mock_factory_, GetRoutineHandler(::testing::_, ::testing::_)).WillOnce(::testing::Return(did_handler));
    RoutineHandler::Ptr result;
    EXPECT_NO_THROW(result = factory_->GetRoutineHandler(3, empty_config_));
    EXPECT_EQ(result, did_handler);
}

TEST_F(WrappedDiagnosticManagerPluginFactoryFixture, GetRoutineHandler_NoneFound)
{
    EXPECT_CALL(*mock_factory_, GetRoutineHandler(::testing::_, ::testing::_))
        .WillOnce(::testing::Return(RoutineHandler::Ptr()));
    RoutineHandler::Ptr result;
    EXPECT_EQ(result, nullptr);
    EXPECT_THROW(result = factory_->GetRoutineHandler(3, empty_config_), ServiceHandlerNotFound);
    EXPECT_EQ(result, nullptr);
}

TEST_F(WrappedDiagnosticManagerPluginFactoryFixture, GetServiceValidation)
{
    auto indicationProcessor = std::make_shared<ServiceValidation>("dummy");
    EXPECT_CALL(*mock_factory_, GetServiceValidation(::testing::_, empty_config_))
        .WillOnce(::testing::Return(indicationProcessor));
    ServiceValidation::Ptr result;
    EXPECT_NO_THROW(result = factory_->GetServiceValidation("dummy", empty_config_));
    EXPECT_EQ(result, indicationProcessor);
}

TEST_F(WrappedDiagnosticManagerPluginFactoryFixture, GetServiceValidation_NoneFound)
{
    EXPECT_CALL(*mock_factory_, GetServiceValidation(::testing::_, empty_config_))
        .WillOnce(::testing::Return(ServiceValidation::Ptr()));
    ServiceValidation::Ptr result;
    EXPECT_EQ(result, nullptr);
    EXPECT_THROW(result = factory_->GetServiceValidation("dummy", empty_config_), ServiceValidationNotFound);
    EXPECT_EQ(result, nullptr);
}

struct WrappedDiagnosticManagerPluginFactoryTest : ara::diag::internal::test::DiagBaseTest
{
    WrappedDiagnosticManagerPluginFactoryTest()
    {
        plugin.put("path", DMTEST_DUMMY_PLUGIN_LOCATION);
        plugins_node.push_back(std::make_pair("", plugin));
        init_config.add_child("Plugins", plugins_node);
    }

    boost::property_tree::ptree init_config;
    boost::property_tree::ptree plugins_node;
    boost::property_tree::ptree plugin;
};

TEST_F(WrappedDiagnosticManagerPluginFactoryTest, DynamicLoadingOfPlugins)
{
    testing::internal::CaptureStdout();
    TestPluginFactory factory(init_config);
    EXPECT_EQ(testing::internal::GetCapturedStdout(),
        "DummyDynamicLoadedPlugin GetDMPluginObject Called.\n"
        "DummyDynamicLoadedPlugin Constructor Called.\n");
    testing::internal::CaptureStdout();
    factory.UnloadPlugin();
    EXPECT_EQ(testing::internal::GetCapturedStdout(),
        "DummyDynamicLoadedPlugin DeleteDMPluginObject Called.\n"
        "DummyDynamicLoadedPlugin Destructor Called.\n");
}
