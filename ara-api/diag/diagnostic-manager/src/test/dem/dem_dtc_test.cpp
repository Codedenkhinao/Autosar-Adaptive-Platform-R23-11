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

#include "gmock/gmock.h"
#include "gtest/gtest.h"
using ::testing::Eq;

#include "dem/events/dem_dtc.h"
using ara::diag::dem::event::DemDtc;
#include "events/dtc_status_handler.h"
#include "dem/service_skeleton/dtc_information_impl.h"
#include "common/dtc_error_code.h"
using ara::diag::ClearDtcErrorCode;
#include "dem/events/event_related_data/memory_mapping_handler.h"
using ara::diag::dem::eventdata::MemoryMappingHandler;
using ara::diag::dem::eventdata::MemMapError;

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;
#include "dem/events/dem_event.h"
using ara::diag::dem::event::DemEvent;
#include "dem/events/event_related_data/diagnostic_freeze_frame.h"
using ara::diag::dem::eventdata::DiagnosticFreezeFrame;

class TestDemDtc : public DemDtc
{
public:
    using DemDtc::DemDtc;
    virtual ~TestDemDtc() = default;

    using DemDtc::IsClearAllowed;
    using DemDtc::ClearDtcFile;

    auto MaxNumFreezeFrameRecords()
    {
        return dtcMaxNoFFR_;
    }
    auto& FreezeFrames()
    {
        return dtcDFFs_;
    }
    auto MemoryMapFilePath()
    {
        return dtcMemPath_;
    }
    bool IsMMapEnabled()
    {
        return memMapHandler_.mmap_enabled_;
    }
    void DisableMMap()
    {
        memMapHandler_.mmap_enabled_ = false;
    }
    void DtcFileWriteAndClose(const char* s, std::streamsize count)
    {
        dtcFile_.write(s, count);
        dtcFile_.close();
    }
};

const auto g_dtcConfig10 = StringToPropertyTree(R"..({
  "id": 1,
  "udsDtcValue": 18,
  "cmwDtcInfoSvcInstId":1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "./DTC",
    "maxNumberFreezeFrameRecords": 10
  }
})..");
const auto g_dtcConfig0 = StringToPropertyTree(R"..({
  "id": 1,
  "udsDtcValue": 18,
  "cmwDtcInfoSvcInstId":1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "./DTC",
    "maxNumberFreezeFrameRecords": 0
  }
})..");
const auto g_dtcConfigEmpty = StringToPropertyTree(R"..({
  "id": 1,
  "udsDtcValue": 18,
  "cmwDtcInfoSvcInstId":1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "",
    "maxNumberFreezeFrameRecords": 0
  }
})..");
const auto g_dtcConfig17 = StringToPropertyTree(R"..({
  "id": 1,
  "udsDtcValue": 17,
  "cmwDtcInfoSvcInstId":1000,
  "diagnosticTroubleCodeProps": {
    "dtcMemMapPath": "./DTC"
  }
})..");
const auto g_eventConfig1 = StringToPropertyTree(R"..({
  "id": 1,
  "cmwDiagEventSvcInstId": 100,
  "cmwDiagEventNotifcnSvcInstId": 200,
  "name": "event1",
  "agingCycleCounterThreshold": 7,
  "fccThreshold": 2,
  "agingAllowed": true,
  "provideEventStatusChangeNotification": false,
  "eventClearAllowed": "requiresCallbackExecution"
})..");
const auto g_eventConfig2 = StringToPropertyTree(R"..({
  "id": 1,
  "cmwDiagEventSvcInstId": 100,
  "cmwDiagEventNotifcnSvcInstId": 200,
  "name": "event2",
  "agingCycleCounterThreshold": 7,
  "fccThreshold": 2,
  "agingAllowed": true,
  "provideEventStatusChangeNotification": false,
  "eventClearAllowed": "always"
})..");

struct DtcTestFixture : ara::diag::internal::test::DiagBaseTest
{
public:
    explicit DtcTestFixture()
        : testFilename("./DTC")
    { }

    void SetUp()
    {
        CreateDummyDtcFile(testFilename);
    }

    void TearDown()
    {
        DeleteDummyDtcFile();
    }

    void CreateDummyDtcFile(const std::string& file_path)
    {
        std::ofstream myfile;
        myfile.open(file_path, std::ios::out);
        myfile.write("0", 1);  // memory mapping handler needs file size >= 1
        myfile.close();
    }

    MemMapError WriteDataInFile(MemoryMappingHandler& memHandlerDtc, char content)
    {
        // write content in file
        uint8_t intcontent = static_cast<uint8_t>(content);
        int dataLen = 1;
        return memHandlerDtc.write(0, &intcontent, dataLen);
    }

    // a file is considered empty if it only contains '0'
    // because currently we cannot access the file size
    // via the memory mapping handler
    // that is needed to overwrite all the file content
    bool IsFileEmpty()
    {
        std::ifstream myfile(testFilename);
        bool result = false;
        if (myfile.is_open()) {
            char c = '1';
            myfile.get(c);
            if (c == '0') {
                result = true;
            }
        }
        myfile.close();
        return result;
    }

    void DeleteDummyDtcFile()
    {
        std::remove(testFilename);
    }

    const char* testFilename;
};

TEST_F(DtcTestFixture, IsClearAllowed_Allowed)
{
    auto dtc = std::make_shared<TestDemDtc>(g_dtcConfigEmpty);

    auto eventClearAllowed = std::make_shared<DemEvent>(g_eventConfig2);

    dtc->SetEvent(eventClearAllowed);

    ASSERT_TRUE(dtc->IsClearAllowed());
}

TEST_F(DtcTestFixture, IsClearAllowed_NotAllowed)
{
    auto dtc = std::make_shared<TestDemDtc>(g_dtcConfigEmpty);

    auto eventClearNotAllowed = std::make_shared<DemEvent>(g_eventConfig1);

    dtc->SetEvent(eventClearNotAllowed);

    ASSERT_FALSE(dtc->IsClearAllowed());
}

TEST_F(DtcTestFixture, IsClearAllowed_NoEventMapped)
{
    auto dtc = std::make_shared<TestDemDtc>(g_dtcConfigEmpty);
    ASSERT_TRUE(dtc->IsClearAllowed());
}

TEST_F(DtcTestFixture, GetValue)
{
    uint32_t udsId = 0x000011;
    auto mydtc = std::make_shared<TestDemDtc>(g_dtcConfig17);

    ASSERT_EQ(mydtc->GetValue(), udsId);
}

TEST_F(DtcTestFixture, InitDiagnosticCommonProps)
{
    unsigned maxNumFreezeFrameRecords = 10;
    unsigned numberOfFreezeFrames = 3;
    unsigned FFrecNoStart = 1;

    boost::property_tree::write_json("DtcTestFixture_InitDiagnosticCommonProps.json", g_dtcConfig10);

    auto dtc = std::make_shared<TestDemDtc>(g_dtcConfig10);

    for (unsigned i = FFrecNoStart; i <= numberOfFreezeFrames; i++) {
        dtc->SetFFRef(std::make_shared<DiagnosticFreezeFrame>(i));
    }

    ASSERT_EQ(dtc->MaxNumFreezeFrameRecords(), maxNumFreezeFrameRecords);
    ASSERT_EQ(dtc->FreezeFrames().size(), numberOfFreezeFrames);
    ASSERT_EQ(dtc->MemoryMapFilePath(), testFilename);

    for (const auto& e : dtc->FreezeFrames()) {
        ASSERT_EQ(e.first, FFrecNoStart++);
    }
}

TEST_F(DtcTestFixture, GetDiagnosticFreezeFrames)
{
    // arrange
    unsigned numberOfFreezeFrames = 3;
    unsigned FFrecNoStart = 1;

    boost::property_tree::write_json("DtcTestFixture_InitDiagnosticCommonProps.json", g_dtcConfig10);

    auto dtc = std::make_shared<TestDemDtc>(g_dtcConfig10);

    for (unsigned i = FFrecNoStart; i <= numberOfFreezeFrames; i++) {
        dtc->SetFFRef(std::make_shared<DiagnosticFreezeFrame>(i));
    }

    // act
    auto diagnosticFreezeFrames = dtc->GetDiagnosticFreezeFrames();
    auto actualSize = diagnosticFreezeFrames.size();

    // assert
    ASSERT_EQ(actualSize, numberOfFreezeFrames);
    ASSERT_THAT(diagnosticFreezeFrames, testing::ContainerEq(dtc->FreezeFrames()));
}

TEST_F(DtcTestFixture, ClearDtcFile)
{
    auto dtc = std::make_shared<TestDemDtc>(g_dtcConfig0);
    EXPECT_TRUE(dtc->IsMMapEnabled());
    dtc->DtcFileWriteAndClose("9", 1);

    bool result = dtc->ClearDtcFile();
    EXPECT_TRUE(result);
    ASSERT_TRUE(IsFileEmpty());
}

TEST_F(DtcTestFixture, ClearDtcFile_noCommonProps)
{
    auto dtc = std::make_shared<TestDemDtc>(g_dtcConfig17);
    bool result = dtc->ClearDtcFile();
    EXPECT_TRUE(result);
}

TEST_F(DtcTestFixture, ClearDtcFile_memPathEmpty)
{
    auto dtc = std::make_shared<TestDemDtc>(g_dtcConfigEmpty);
    bool result = dtc->ClearDtcFile();
    EXPECT_TRUE(result);
}

TEST_F(DtcTestFixture, ClearDtcFile_MMapNotEnabled)
{
    auto dtc = std::make_shared<TestDemDtc>(g_dtcConfig0);
    EXPECT_TRUE(dtc->IsMMapEnabled());
    dtc->DtcFileWriteAndClose("9", 1);
    dtc->DisableMMap();

    bool result = dtc->ClearDtcFile();
    EXPECT_FALSE(result);
    ASSERT_FALSE(IsFileEmpty());
}

TEST_F(DtcTestFixture, Clear_Successful_ClearAllowed)
{
    auto dtc = std::make_shared<TestDemDtc>(g_dtcConfig0);
    EXPECT_TRUE(dtc->IsMMapEnabled());
    dtc->DtcFileWriteAndClose("9", 1);

    ClearDtcErrorCode code = dtc->Clear();

    EXPECT_EQ(code, ClearDtcErrorCode::kSuccessful);
    ASSERT_TRUE(IsFileEmpty());
}

TEST_F(DtcTestFixture, Clear_ClearNotAllowed)
{
    auto dtc = std::make_shared<TestDemDtc>(g_dtcConfig0);
    EXPECT_TRUE(dtc->IsMMapEnabled());

    auto event = std::make_shared<DemEvent>(g_eventConfig1);

    dtc->SetEvent(event);
    dtc->DtcFileWriteAndClose("9", 1);

    ClearDtcErrorCode code = dtc->Clear();

    EXPECT_EQ(code, ClearDtcErrorCode::kClearNotAllowed);
    ASSERT_FALSE(IsFileEmpty());
}

TEST_F(DtcTestFixture, Clear_MemoryError_ClearAllowed)
{
    auto dtc = std::make_shared<TestDemDtc>(g_dtcConfig0);
    dtc->DtcFileWriteAndClose("9", 1);
    dtc->DisableMMap();

    ClearDtcErrorCode code = dtc->Clear();

    EXPECT_EQ(code, ClearDtcErrorCode::kMemoryError);
    ASSERT_FALSE(IsFileEmpty());
}
