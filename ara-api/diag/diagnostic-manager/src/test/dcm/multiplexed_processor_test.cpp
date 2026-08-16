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
using std::shared_ptr;
using std::make_unique;

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "dcm/service/processors/did_handler.h"
using ara::diag::dcm::service::DidHandler;
#include "service/processors/multiplexed_processor.h"
using ara::diag::dcm::service::MultiplexedDidProcessor;
using ara::diag::dcm::service::MultiplexedRoutineProcessor;
#include "dcm/service/processors/routine_handler.h"
using ara::diag::dcm::service::RoutineStatus;
using ara::diag::dcm::service::RoutineServiceSubFunction;
using ara::diag::dcm::service::RoutineHandler;
#include "test/stub_did_handler.h"
using ara::diag::test::DidHandlerStub;
#include "test/stub_plugin_factory.h"
using ara::diag::test::PluginFactoryStub;

namespace
{
class DiagnosticManagerPluginFactoryMock : public PluginFactoryStub
{
public:
    using PluginFactoryStub::PluginFactoryStub;
    virtual ~DiagnosticManagerPluginFactoryMock() = default;

    MOCK_METHOD2(GetDidHandler, DidHandler::Ptr(uint16_t, const boost::property_tree::ptree&));
    MOCK_METHOD2(GetRoutineHandler, RoutineHandler::Ptr(uint16_t, const boost::property_tree::ptree&));
};

class TestDidProcessor : public MultiplexedDidProcessor
{
public:
    using MultiplexedDidProcessor::MultiplexedDidProcessor;
    virtual ~TestDidProcessor() = default;

    auto& LookupTable()
    {
        return lookup_table_;
    }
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

class TestRoutineProcessor : public MultiplexedRoutineProcessor
{
public:
    using MultiplexedRoutineProcessor::MultiplexedRoutineProcessor;
    virtual ~TestRoutineProcessor() = default;

    auto& LookupTable()
    {
        return lookup_table_;
    }
};
}  // namespace

TEST(MultiplexedDidProcessor, NoConfig)
{
    PluginFactoryStub root_factory{};
    boost::property_tree::ptree config{};
    EXPECT_THROW(std::make_unique<TestDidProcessor>(root_factory, config), boost::property_tree::ptree_error);
}

TEST(MultiplexedDidProcessor, EmptyConfig)
{
    PluginFactoryStub root_factory{};
    auto config = StringToPropertyTree(R"..({
      "multiplexer": []
    })..");

    EXPECT_NO_THROW(std::make_unique<TestDidProcessor>(root_factory, config));
}

TEST(MultiplexedDidProcessor, WithConfig)
{
    DiagnosticManagerPluginFactoryMock root_factory{};

    auto did_handler = std::make_shared<DidHandlerStub>(1);

    EXPECT_CALL(root_factory, GetDidHandler(3, ::testing::_)).WillOnce(::testing::Return(did_handler));

    auto config = StringToPropertyTree(R"..({
      "multiplexer": [{
        "id": 3,
        "cmwIdentifierTuple": 1
      }]
    })..");

    std::unique_ptr<TestDidProcessor> multiplexed_processor;
    EXPECT_NO_THROW(multiplexed_processor = std::make_unique<TestDidProcessor>(root_factory, config));
    EXPECT_EQ(multiplexed_processor->LookupTable().size(), 1u);
}

TEST(MultiplexedRoutineProcessor, WithConfig)
{
    DiagnosticManagerPluginFactoryMock root_factory{};

    auto handler = std::make_shared<TestRoutineHandler>(3);

    EXPECT_CALL(root_factory, GetRoutineHandler(3, ::testing::_)).WillOnce(::testing::Return(handler));

    auto config = StringToPropertyTree(R"..({
      "multiplexer": [{
        "id": 3,
        "cmwIdentifierTuple": 1
      }]
    })..");

    std::unique_ptr<TestRoutineProcessor> multiplexed_processor;
    EXPECT_NO_THROW(multiplexed_processor = std::make_unique<TestRoutineProcessor>(root_factory, config));
    EXPECT_EQ(multiplexed_processor->LookupTable().size(), 1u);
}
