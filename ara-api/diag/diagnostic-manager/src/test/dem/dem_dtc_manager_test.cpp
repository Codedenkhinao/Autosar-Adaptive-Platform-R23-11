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

#include <future>
#include <thread>

#include "boost/property_tree/ptree.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
using ::testing::Eq;
using ::testing::Return;

#include "common/dtc_error_code.h"
using ara::diag::ClearDtcErrorCode;
#include "dem/dem_runtime_context.h"
using ara::diag::dem::runtime::DemRuntimeContext;
#include "dem/events/dem_diagnostic_common_props.h"
using ara::diag::dem::event::DemDiagnosticCommonProps;
#include "dem/events/dem_dtc.h"
using ara::diag::dem::event::DemDtc;
#include "events/dem_dtc_group.h"
using ara::diag::dem::event::DemDtcGroup;
using ara::diag::dem::event::kGroupOfAllDTCs;
#include "dem/events/dem_dtc_manager.h"
using ara::diag::dem::event::DemDtcManager;
#include "events/dtc_status_handler.h"
#include "dem/service_skeleton/clear_dtc_impl.h"
#include "dem/service_skeleton/dtc_information_impl.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

const auto config = StringToPropertyTree(R"..({
    "ClearDTC": {
      "cmwClearDtcSvcInstId": 1000
    },
    "DebounceAlgorithms":[],
    "Events":[],
    "OperationCycles":[],
    "eventToOpcycleMappings":[],
    "DTC":[],
    "eventToDtcMappings":[],
    "enableConditionGroups":[],
    "eventToDebounceAlgorithmMappings":[],
    "eventToEnableConditionGroupMapping":[],
    "DIDs":[],
    "freezeFrames":[],
    "DiagnosticMonitors":[],
    "eventToDiagnosticMonitorMappings":[]
})..");

const auto g_dtcConfig0 = StringToPropertyTree(R"..({
  "id": 0,
  "udsDtcValue": 0,
  "cmwDtcInfoSvcInstId": 1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "/opt/DiagnosticManager/var/DtcMock"
  }
})..");
const auto g_dtcConfig1 = StringToPropertyTree(R"..({
  "id": 1,
  "udsDtcValue": 17,
  "cmwDtcInfoSvcInstId": 1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "/opt/DiagnosticManager/var/DtcMock"
  }
})..");
const auto g_dtcConfig2 = StringToPropertyTree(R"..({
  "id": 255,
  "udsDtcValue": 255,
  "cmwDtcInfoSvcInstId": 1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "/opt/DiagnosticManager/var/DtcMock"
  }
})..");
const auto g_clearAllDtcsConfig = StringToPropertyTree(R"..({
  "clearDtcLimitation": "clearAllDtcs"
})..");
const auto g_AllSupportedDtcsConfig = StringToPropertyTree(R"..({
  "clearDtcLimitation": "allSupportedDtcs"
})..");

class RuntimeContextStub : public DemRuntimeContext
{
public:
    RuntimeContextStub()
        : DemRuntimeContext(config)
    { }

    virtual ~RuntimeContextStub() = default;

    MOCK_CONST_METHOD1(GetDtcForUdsId, DemDtc::Ptr(uint32_t id));
    MOCK_CONST_METHOD1(GetDtcGroup, DemDtcGroup::Ptr(uint32_t id));
    MOCK_CONST_METHOD0(GetCommonProps, DemDiagnosticCommonProps::Ptr());
};

class DtcManagerMock : public DemDtcManager
{
public:
    using DemDtcManager::DemDtcManager;
    virtual ~DtcManagerMock() = default;

    MOCK_CONST_METHOD1(IsDTCConfigured, bool(const uint32_t groupOfDtc));
    MOCK_CONST_METHOD1(IsDTCClearAllowedByCommonProperties, bool(const uint32_t groupOfDtc));
};

class DtcMock : public DemDtc
{
public:
    explicit DtcMock()
        : DemDtc(g_dtcConfig0)
    { }

    virtual ~DtcMock() = default;

    MOCK_METHOD0(Clear, ClearDtcErrorCode());
};

class DtcGroupMock : public DemDtcGroup
{
public:
    explicit DtcGroupMock(uint32_t dtcGroupNumber)
        : DemDtcGroup(StringToPropertyTree(R"..({
            "groupNumber": ).."
            + std::to_string(dtcGroupNumber) + R"..(,
            "dtc":[]
          }).."))
    { }

    virtual ~DtcGroupMock() = default;

    MOCK_METHOD0(Clear, ClearDtcErrorCode());
};

class SlowDtcManager : public DemDtcManager
{
public:
    using DemDtcManager::DemDtcManager;
    virtual ~SlowDtcManager() = default;

protected:
    bool IsDTCConfigured(const uint32_t groupOfDtc) const override
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        return DemDtcManager::IsDTCConfigured(groupOfDtc);
    }

    bool IsDTCClearAllowedByCommonProperties(const uint32_t groupOfDtc) const override
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        return DemDtcManager::IsDTCClearAllowedByCommonProperties(groupOfDtc);
    }
};

class TestDtcManager : public DemDtcManager
{
public:
    using DemDtcManager::DemDtcManager;
    virtual ~TestDtcManager() = default;

    using DemDtcManager::IsDTCConfigured;
    using DemDtcManager::IsDTCClearAllowedByCommonProperties;
};

struct DtcManagerFixture : ara::diag::internal::test::DiagBaseTest
{
    DtcManagerFixture()
        : manager_(runtime_)
    { }

    virtual ~DtcManagerFixture() = default;

    RuntimeContextStub runtime_;
    TestDtcManager manager_;
};

TEST_F(DtcManagerFixture, IsDTCConfigured_SingleExistingDtc)
{
    uint32_t dtcUdsId = 0x000011;
    auto dtc = std::make_shared<DemDtc>(g_dtcConfig1);
    EXPECT_CALL(runtime_, GetDtcForUdsId(Eq(dtcUdsId))).WillOnce(Return(dtc));

    ASSERT_TRUE(manager_.IsDTCConfigured(dtcUdsId));
}

TEST_F(DtcManagerFixture, IsDTCConfigured_NonExistingDtc)
{
    uint32_t dtcUdsId = 0x000012;
    EXPECT_CALL(runtime_, GetDtcForUdsId(Eq(dtcUdsId))).WillOnce(Return(nullptr));
    EXPECT_CALL(runtime_, GetDtcGroup(Eq(dtcUdsId))).WillOnce(Return(nullptr));

    ASSERT_FALSE(manager_.IsDTCConfigured(dtcUdsId));
}

TEST_F(DtcManagerFixture, IsDTCConfigured_ExistingDtcGroup)
{
    uint32_t groupNumber = 0x0000F0;
    auto dtcGroup = std::make_shared<DemDtcGroup>(StringToPropertyTree(R"..({
      "groupNumber": ).."
        + std::to_string(groupNumber) + R"..(,
      "dtc": [{
        "id": 1,
        "udsDtcValue": 1,
        "cmwDtcInfoSvcInstId": 1000,
        "diagnosticTroubleCodeProps": {
          "dtcMemMapPath": "/opt/DiagnosticManager/var/DtcManagerFixture_IsDTCConfigured_ExistingDtcGroup"
        }
      }]
    }).."));

    EXPECT_CALL(runtime_, GetDtcForUdsId(Eq(groupNumber))).WillOnce(Return(nullptr));
    EXPECT_CALL(runtime_, GetDtcGroup(Eq(groupNumber))).WillOnce(Return(dtcGroup));

    ASSERT_TRUE(manager_.IsDTCConfigured(groupNumber));
}

TEST_F(DtcManagerFixture, IsDTCClearAllowed_OnlyAllowClearAllDtcs_allProvided)
{
    auto props = std::make_shared<DemDiagnosticCommonProps>(g_clearAllDtcsConfig);
    EXPECT_CALL(runtime_, GetCommonProps()).WillOnce(Return(props));

    ASSERT_TRUE(manager_.IsDTCClearAllowedByCommonProperties(kGroupOfAllDTCs));
}

TEST_F(DtcManagerFixture, IsDTCClearAllowed_OnlyAllowClearAllDtcs_configuredDtcProvided)
{
    uint32_t dtcUdsId = 0x000011;
    auto dtc = std::make_shared<DemDtc>(g_dtcConfig1);
    auto props = std::make_shared<DemDiagnosticCommonProps>(g_clearAllDtcsConfig);
    EXPECT_CALL(runtime_, GetCommonProps()).WillOnce(Return(props));
    ASSERT_FALSE(manager_.IsDTCClearAllowedByCommonProperties(dtcUdsId));
}

TEST_F(DtcManagerFixture, IsDTCClearAllowed_AllowAllSupportedDtcs)
{
    uint32_t dtcUdsId = 0x000011;
    auto dtc = std::make_shared<DemDtc>(g_dtcConfig1);
    auto props = std::make_shared<DemDiagnosticCommonProps>(g_AllSupportedDtcsConfig);
    EXPECT_CALL(runtime_, GetCommonProps()).WillOnce(Return(props));

    ASSERT_TRUE(manager_.IsDTCClearAllowedByCommonProperties(dtcUdsId));
}

static ClearDtcErrorCode clearDtcTask(SlowDtcManager& man)
{
    return man.ClearDTC(0x0000FF);
}

TEST_F(DtcManagerFixture, DoesNotAllowParallelClearDTCCalls)
{
    uint32_t dtcid = 0x0000FF;
    SlowDtcManager slowDtcManager{runtime_};
    auto dtc = std::make_shared<DemDtc>(g_dtcConfig2);
    EXPECT_CALL(runtime_, GetDtcForUdsId(Eq(dtcid))).WillRepeatedly(Return(nullptr));
    EXPECT_CALL(runtime_, GetDtcGroup(Eq(dtcid))).WillRepeatedly(Return(nullptr));

    constexpr uint16_t runs = 10u;
    std::future<ClearDtcErrorCode> returnValues[runs];

    for (uint16_t i = 0u; i < runs; i++) {
        returnValues[i] = std::async(std::launch::async, clearDtcTask, std::ref(slowDtcManager));
    }

    int busyCounter = 0;
    for (uint16_t i = 0; i < runs; ++i) {
        auto error = returnValues[i].get();
        if (error == ClearDtcErrorCode::kBusy) {
            busyCounter++;
        }
    }

    // The first call to ClearDTC will take 1 second,
    // all other calls will therefore return an kBusy error code during this second
    ASSERT_THAT(busyCounter, ::testing::Eq(runs - 1));
}

TEST_F(DtcManagerFixture, Clear_DtcNotConfigured)
{
    uint32_t dtcId = 123;
    DtcManagerMock man{runtime_};
    EXPECT_CALL(man, IsDTCConfigured(dtcId)).WillOnce(Return(false));

    auto result = man.ClearDTC(dtcId);

    ASSERT_THAT(result, ::testing::Eq(ClearDtcErrorCode::kWrongDtc));
}

TEST_F(DtcManagerFixture, Clear_ClearNotAllowedByCommonProperties)
{
    uint32_t dtcId = 123;
    DtcManagerMock man{runtime_};
    EXPECT_CALL(man, IsDTCClearAllowedByCommonProperties(dtcId)).WillOnce(Return(false));
    EXPECT_CALL(man, IsDTCConfigured(dtcId)).WillOnce(Return(true));

    auto result = man.ClearDTC(dtcId);

    ASSERT_THAT(result, ::testing::Eq(ClearDtcErrorCode::kClearNotAllowed));
}

TEST_F(DtcManagerFixture, Clear_UnknownFailure)
{
    uint32_t dtcId = 123;
    DtcManagerMock man{runtime_};
    EXPECT_CALL(man, IsDTCClearAllowedByCommonProperties(dtcId)).WillOnce(Return(true));
    EXPECT_CALL(man, IsDTCConfigured(dtcId)).WillOnce(Return(true));
    EXPECT_CALL(runtime_, GetDtcForUdsId(Eq(dtcId))).WillRepeatedly(Return(nullptr));
    EXPECT_CALL(runtime_, GetDtcGroup(Eq(dtcId))).WillRepeatedly(Return(nullptr));

    auto result = man.ClearDTC(dtcId);

    ASSERT_THAT(result, ::testing::Eq(ClearDtcErrorCode::kFailed));
}

TEST_F(DtcManagerFixture, Clear_ClearSingleDtc)
{
    uint32_t dtcId = 123;
    DtcManagerMock man{runtime_};
    EXPECT_CALL(man, IsDTCClearAllowedByCommonProperties(dtcId)).WillOnce(Return(true));
    EXPECT_CALL(man, IsDTCConfigured(dtcId)).WillOnce(Return(true));

    auto dtc = std::make_shared<DtcMock>();
    EXPECT_CALL(*dtc, Clear()).WillOnce(Return(ClearDtcErrorCode::kSuccessful));

    EXPECT_CALL(runtime_, GetDtcForUdsId(Eq(dtcId))).WillRepeatedly(Return(dtc));
    EXPECT_CALL(runtime_, GetDtcGroup(Eq(dtcId))).WillRepeatedly(Return(nullptr));

    auto result = man.ClearDTC(dtcId);

    ASSERT_THAT(result, ::testing::Eq(ClearDtcErrorCode::kSuccessful));
}

TEST_F(DtcManagerFixture, Clear_ClearDtcGroup)
{
    uint32_t dtcGroupNumber = 123;
    DtcManagerMock man{runtime_};
    EXPECT_CALL(man, IsDTCClearAllowedByCommonProperties(dtcGroupNumber)).WillOnce(Return(true));
    EXPECT_CALL(man, IsDTCConfigured(dtcGroupNumber)).WillOnce(Return(true));

    auto dtcGroup = std::make_shared<DtcGroupMock>(dtcGroupNumber);
    EXPECT_CALL(*dtcGroup, Clear()).WillOnce(Return(ClearDtcErrorCode::kSuccessful));

    EXPECT_CALL(runtime_, GetDtcForUdsId(Eq(dtcGroupNumber))).WillRepeatedly(Return(nullptr));
    EXPECT_CALL(runtime_, GetDtcGroup(Eq(dtcGroupNumber))).WillRepeatedly(Return(dtcGroup));

    auto result = man.ClearDTC(dtcGroupNumber);

    ASSERT_THAT(result, ::testing::Eq(ClearDtcErrorCode::kSuccessful));
}
