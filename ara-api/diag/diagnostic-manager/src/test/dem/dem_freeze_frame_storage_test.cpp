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

#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/json_parser.hpp>

#include <fstream>
#include <iostream>
#include <cstdlib>

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "ara/core/vector.h"
#include "dem/events/dem_dtc.h"
#include "dem/events/dem_event.h"
#include "events/dtc_status_handler.h"
#include "dem/service_skeleton/dtc_information_impl.h"
#include "dem/events/event_related_data/diagnostic_freeze_frame.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"

using ara::diag::common::StringToPropertyTree;

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

using ::testing::_;
using ::testing::Return;
using ::testing::SetArgPointee;
using ::testing::SetArgReferee;
using ::testing::DoAll;

// Creating a mock to simulate the process of collecting DID
class DiagnosticFreezeFrameMock : public eventdata::DiagnosticFreezeFrame
{
public:
    DiagnosticFreezeFrameMock(uint32_t recNo, eventdata::RecordTriggerEnum trigger)
        : eventdata::DiagnosticFreezeFrame(recNo, trigger){};
    virtual ~DiagnosticFreezeFrameMock()
    { }

    MOCK_METHOD3(gatherDidInfo, bool(uint32_t didId, ara::core::Vector<uint8_t>& didData, size_t* didSize));
};

struct FreezeFrameStorageTestFixture : ara::diag::internal::test::DiagBaseTest
{
    boost::property_tree::ptree event_cfg;
    event::DemEvent::Ptr ev;
    boost::property_tree::ptree dtc_cfg;
    DemDtc::Ptr dtc;
    boost::property_tree::ptree ff_cfg;
    boost::property_tree::ptree did_array;
    eventdata::DidConfiguration::Ptr did_ptr;
    std::fstream test_file;

    virtual void SetUp()
    {

        // Creating needed configuration for the used event, DTC, freeze frame and DID.
        event_cfg.put<int>("id", 0);
        event_cfg.put<int>("cmwDiagEventSvcInstId", 100);
        event_cfg.put<int>("cmwDiagEventNotifcnSvcInstId", 200);
        event_cfg.put<std::string>("name", "event0");
        event_cfg.put<int>("agingCycleCounterThreshold", 7);
        event_cfg.put<bool>("agingAllowed", true);
        event_cfg.put<bool>("provideEventStatusChangeNotification", false);

        ff_cfg.put<int>("recordNo", 1);
        did_array.put_value("[0]");
        ff_cfg.add_child("dids", did_array);
        ff_cfg.put<int>("update", 0);

        dtc_cfg.put<int>("id", 0);
        dtc_cfg.put<int>("cmwDtcInfoSvcInstId", 10);
        dtc_cfg.put<int>("udsDtcValue", 112233);
        dtc_cfg.put<int>("freezeFrameRef", 0);
        dtc_cfg.put<int>("diagnosticTroubleCodeProps.maxNumberFreezeFrameRecords", 1);
        dtc_cfg.put<std::string>("diagnosticTroubleCodeProps.dtcMemMapPath", "./FF_DTC_0");
    }

    virtual void TearDown()
    {
        // remove DTC memory path (aka. file)
        remove(dtc_cfg.get<std::string>("diagnosticTroubleCodeProps.dtcMemMapPath").c_str());
    }
};

/*
 * Testing freeze frame capture and storage while memory entry storage trigger is confirmed
 * */
TEST_F(FreezeFrameStorageTestFixture, ConfirmedDtcFreezeFrameStorage)
{

    // Setting event memory entry storage trigger to confirmed
    event_cfg.put<int>(
        "DiagnosticCommonProps.memoryEntryStorageTrigger", DiagnosticMemoryEntryStorageTriggerEnum::CONFIRMED);
    // Setting event fault counter to 2
    event_cfg.put<int>("fccThreshold", 2);
    // Setting freeze frame storage trigger to confirmed
    ff_cfg.put<int>("trigger", 0);
    // Creating a freeze frame object using the freeze frame mock class
    eventdata::DiagnosticFreezeFrame::Ptr dff_ptr(new DiagnosticFreezeFrameMock(
        ff_cfg.get<uint32_t>("recordNo"), static_cast<eventdata::RecordTriggerEnum>(ff_cfg.get<uint32_t>("trigger"))));

    // Add two DID's to the freeze frame
    did_ptr.reset(new eventdata::DidConfiguration(StringToPropertyTree(R"..({
        	      "didId": 1,
        	      "didSize": 1,
        	      "representsVin": false
        	    })..")));
    dff_ptr->addDidRef(did_ptr);

    did_ptr.reset(new eventdata::DidConfiguration(StringToPropertyTree(R"..({
        	      "didId": 2,
        	      "didSize": 1,
        	      "representsVin": false
        	    })..")));
    dff_ptr->addDidRef(did_ptr);

    // Setup event and DTC relations
    dtc.reset(new DemDtc(dtc_cfg));
    dtc->SetFFRef(dff_ptr);
    ev.reset(new event::DemEvent(event_cfg));
    dtc->SetEvent(ev);
    ev->RegisterDtc(dtc);

    // Creating the DID's data and size for the mocked gatherDidInfo function
    ara::core::Vector<uint8_t> didData_1{0x55};
    size_t didSize_1 = 1;

    ara::core::Vector<uint8_t> didData_2{0xAA};
    size_t didSize_2 = 1;

    // Expect calls to the mocked gatherDidInfo function and set the freeze frame DID's to the specified values
    EXPECT_CALL(*std::static_pointer_cast<DiagnosticFreezeFrameMock>(dff_ptr), gatherDidInfo(_, _, _))
        .Times(2)
        .WillOnce(DoAll(SetArgReferee<1>(didData_1), SetArgPointee<2>(didSize_1), Return(true)))
        .WillOnce(DoAll(SetArgReferee<1>(didData_2), SetArgPointee<2>(didSize_2), Return(true)));
    // Start the operation cycle
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    // Simulate reporting of a FAILED testResult
    ev->SetEventStatus(MonitorActionType::kFailed);

    /*
     * 0 TF	1
     * 1 TFTOC	1
     * 2 PDTC	1
     * 3 CDTC	0
     * 4 TNCSLC	0
     * 5 TFSLC	1
     * 6 TNCTOC	0
     * 7 WIR	0
     *  */
    EXPECT_EQ(0x27, dtc->GetStatus().Get());

    // Restart the operation cycle as the fault counter is set to 2
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    // Simulate reporting of a FAILED testResult
    ev->SetEventStatus(MonitorActionType::kFailed);

    /*
     * 0 TF	1
     * 1 TFTOC	1
     * 2 PDTC	1
     * 3 CDTC	1
     * 4 TNCSLC	0
     * 5 TFSLC	1
     * 6 TNCTOC	0
     * 7 WIR	0
     *  */
    EXPECT_EQ(0x2F, dtc->GetStatus().Get());

    // Check that the freeze frame configured DID's are stored in the DTC memory path (aka. file)
    test_file.open(dtc_cfg.get<std::string>("diagnosticTroubleCodeProps.dtcMemMapPath").c_str());
    EXPECT_EQ(test_file.get(), 0x55);
    EXPECT_EQ(test_file.get(), 0xAA);
    // Dummy get to check on EOF
    test_file.get();
    EXPECT_TRUE(test_file.eof());
    test_file.close();
}

/*
 * Testing freeze frame recapture in case failure is re-triggered
 * */
TEST_F(FreezeFrameStorageTestFixture, RequalifiedConfirmedDtcFreezeFrameStorage)
{

    // Setting event memory entry storage trigger to confirmed
    event_cfg.put<int>(
        "DiagnosticCommonProps.memoryEntryStorageTrigger", DiagnosticMemoryEntryStorageTriggerEnum::CONFIRMED);
    // Setting event fault counter to 1
    event_cfg.put<int>("fccThreshold", 1);
    // Setting freeze frame storage trigger to confirmed
    ff_cfg.put<int>("trigger", 0);
    // Creating a freeze frame object using the freeze frame mock class
    eventdata::DiagnosticFreezeFrame::Ptr dff_ptr(new DiagnosticFreezeFrameMock(
        ff_cfg.get<uint32_t>("recordNo"), static_cast<eventdata::RecordTriggerEnum>(ff_cfg.get<uint32_t>("trigger"))));

    // Add two DID's to the freeze frame
    did_ptr.reset(new eventdata::DidConfiguration(StringToPropertyTree(R"..({
        	      "didId": 1,
        	      "didSize": 1,
        	      "representsVin": false
        	    })..")));
    dff_ptr->addDidRef(did_ptr);

    did_ptr.reset(new eventdata::DidConfiguration(StringToPropertyTree(R"..({
        	      "didId": 2,
        	      "didSize": 1,
        	      "representsVin": false
        	    })..")));
    dff_ptr->addDidRef(did_ptr);

    // Setup event and DTC relations //
    dtc.reset(new DemDtc(dtc_cfg));
    dtc->SetFFRef(dff_ptr);
    ev.reset(new event::DemEvent(event_cfg));
    dtc->SetEvent(ev);
    ev->RegisterDtc(dtc);

    // Creating the DIDs data and size for the mocked gatherDidInfo function

    ara::core::Vector<uint8_t> didData_1{0xDE};
    size_t didSize_1 = 1;

    ara::core::Vector<uint8_t> didData_2{0xAD};
    size_t didSize_2 = 1;

    ara::core::Vector<uint8_t> didData_1_requilified{0xBE};
    ara::core::Vector<uint8_t> didData_2_requilified{0xEF};

    /*Expect calls to the mocked gatherDidInfo function and set the freeze frame DID's to the specified values.
     *Four calls are expected since the failure will be re-triggered to test re-capturing of DIDs data
     **/
    EXPECT_CALL(*std::static_pointer_cast<DiagnosticFreezeFrameMock>(dff_ptr), gatherDidInfo(_, _, _))
        .Times(4)
        .WillOnce(DoAll(SetArgReferee<1>(didData_1), SetArgPointee<2>(didSize_1), Return(true)))
        .WillOnce(DoAll(SetArgReferee<1>(didData_2), SetArgPointee<2>(didSize_2), Return(true)))
        .WillOnce(DoAll(SetArgReferee<1>(didData_1_requilified), SetArgPointee<2>(didSize_1), Return(true)))
        .WillOnce(DoAll(SetArgReferee<1>(didData_2_requilified), SetArgPointee<2>(didSize_2), Return(true)));
    // Start the operation cycle
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    // simulate reporting of a FAILED testResult
    ev->SetEventStatus(MonitorActionType::kFailed);

    /*
     * 0 TF	1
     * 1 TFTOC	1
     * 2 PDTC	1
     * 3 CDTC	1
     * 4 TNCSLC	0
     * 5 TFSLC	1
     * 6 TNCTOC	0
     * 7 WIR	0
     *  */
    EXPECT_EQ(0x2F, dtc->GetStatus().Get());

    // Check that the freeze frame configured DID's are stored in the DTC memory path (aka. file)
    test_file.open(dtc_cfg.get<std::string>("diagnosticTroubleCodeProps.dtcMemMapPath").c_str());
    EXPECT_EQ(test_file.get(), 0xDE);
    EXPECT_EQ(test_file.get(), 0xAD);
    // Dummy get to check on EOF
    test_file.get();
    EXPECT_TRUE(test_file.eof());
    test_file.close();
    // Restart the operation cycle to test re-capturing of DIDs on re-failure
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);
    /*
     * 0 TF	0
     * 1 TFTOC	0
     * 2 PDTC	1
     * 3 CDTC	1
     * 4 TNCSLC	0
     * 5 TFSLC	1
     * 6 TNCTOC	1
     * 7 WIR	0
     *  */
    EXPECT_EQ(0x6C, dtc->GetStatus().Get());
    // simulate reporting of a FAILED testResult
    ev->SetEventStatus(MonitorActionType::kFailed);

    /*
     * 0 TF	  1
     * 1 TFTOC	  1
     * 2 PDTC	  1
     * 3 CDTC	  1
     * 4 TNCSLC	  0
     * 5 TFSLC	  1
     * 6 TNCTOC	  0
     * 7 WIR	  0
     *  */
    EXPECT_EQ(0x2F, dtc->GetStatus().Get());

    // Check that the freeze frame configured DID's are stored in the DTC memory path (aka. file)
    test_file.open(dtc_cfg.get<std::string>("diagnosticTroubleCodeProps.dtcMemMapPath").c_str());
    EXPECT_EQ(test_file.get(), 0xBE);
    EXPECT_EQ(test_file.get(), 0xEF);
    test_file.get();
    // Dummy get to check on EOF
    EXPECT_TRUE(test_file.eof());
    test_file.close();
}

/*
 * Testing freeze frame capture and storage while memory entry storage trigger is FDC threshold reached
 * */
TEST_F(FreezeFrameStorageTestFixture, FdcThreshDtcFreezeFrameStorage)
{

    // Setting event memory entry storage trigger to FDC threshold reached
    event_cfg.put<int>(
        "DiagnosticCommonProps.memoryEntryStorageTrigger", DiagnosticMemoryEntryStorageTriggerEnum::FDC_THRESHOLD);
    // Setting event fault counter to 1
    event_cfg.put<int>("fccThreshold", 1);
    // Setting freeze frame storage trigger to FDC threshold reached
    ff_cfg.put<int>("trigger", 1);
    // Creating a freeze frame object using the freeze frame mock class
    eventdata::DiagnosticFreezeFrame::Ptr dff_ptr(new DiagnosticFreezeFrameMock(
        ff_cfg.get<uint32_t>("recordNo"), static_cast<eventdata::RecordTriggerEnum>(ff_cfg.get<uint32_t>("trigger"))));

    // Add two DID's to the freeze frame
    did_ptr.reset(new eventdata::DidConfiguration(StringToPropertyTree(R"..({
        	      "didId": 1,
        	      "didSize": 1,
        	      "representsVin": false
        	    })..")));
    dff_ptr->addDidRef(did_ptr);

    did_ptr.reset(new eventdata::DidConfiguration(StringToPropertyTree(R"..({
        	      "didId": 2,
        	      "didSize": 1,
        	      "representsVin": false
        	    })..")));
    dff_ptr->addDidRef(did_ptr);

    // Setup event and DTC relations
    dtc.reset(new DemDtc(dtc_cfg));
    dtc->SetFFRef(dff_ptr);
    ev.reset(new event::DemEvent(event_cfg));
    dtc->SetEvent(ev);
    ev->RegisterDtc(dtc);

    // Creating the DID's data and size for the mocked gatherDidInfo function
    ara::core::Vector<uint8_t> didData_1{0x55};
    size_t didSize_1 = 1;

    ara::core::Vector<uint8_t> didData_2{0xAA};
    size_t didSize_2 = 1;
    // Expect calls to the mocked gatherDidInfo function and set the freeze frame DID's to the specified values
    EXPECT_CALL(*std::static_pointer_cast<DiagnosticFreezeFrameMock>(dff_ptr), gatherDidInfo(_, _, _))
        .Times(2)
        .WillOnce(DoAll(SetArgReferee<1>(didData_1), SetArgPointee<2>(didSize_1), Return(true)))
        .WillOnce(DoAll(SetArgReferee<1>(didData_2), SetArgPointee<2>(didSize_2), Return(true)));
    // Start the operation cycle
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    // Simulate reporting of a FAILED testResult
    ev->SetEventStatus(MonitorActionType::kFdcThresholdReached);

    /*TODO check about the right values to be set for the status byte in case
     *     of FDC threshold reached
     */

    /*
     * 0 TF	0
     * 1 TFTOC	0
     * 2 PDTC	0
     * 3 CDTC	0
     * 4 TNCSLC	1
     * 5 TFSLC	0
     * 6 TNCTOC	1
     * 7 WIR	0
     *  */
    EXPECT_EQ(0x50, dtc->GetStatus().Get());

    // Check that the freeze frame configured DID's are stored in the DTC memory path (aka. file)
    test_file.open(dtc_cfg.get<std::string>("diagnosticTroubleCodeProps.dtcMemMapPath").c_str());
    EXPECT_EQ(test_file.get(), 0x55);
    EXPECT_EQ(test_file.get(), 0xAA);
    // Dummy get to check on EOF
    test_file.get();
    EXPECT_TRUE(test_file.eof());
    test_file.close();
}

/*
 * Testing freeze frame capture and storage while memory entry storage trigger is pending
 * */
TEST_F(FreezeFrameStorageTestFixture, PendingDtcFreezeFrameStorage)
{

    // Setting event memory entry storage trigger to pending
    event_cfg.put<int>(
        "DiagnosticCommonProps.memoryEntryStorageTrigger", DiagnosticMemoryEntryStorageTriggerEnum::PENDING);
    // Setting event fault counter to 2 so the event status will not be confirmed
    event_cfg.put<int>("fccThreshold", 2);
    // Setting freeze frame storage trigger to pending
    ff_cfg.put<int>("trigger", 2);
    // Creating a freeze frame object using the freeze frame mock class
    eventdata::DiagnosticFreezeFrame::Ptr dff_ptr(new DiagnosticFreezeFrameMock(
        ff_cfg.get<uint32_t>("recordNo"), static_cast<eventdata::RecordTriggerEnum>(ff_cfg.get<uint32_t>("trigger"))));

    // Add two DID's to the freeze frame
    did_ptr.reset(new eventdata::DidConfiguration(StringToPropertyTree(R"..({
        	      "didId": 1,
        	      "didSize": 1,
        	      "representsVin": false
        	    })..")));
    dff_ptr->addDidRef(did_ptr);

    did_ptr.reset(new eventdata::DidConfiguration(StringToPropertyTree(R"..({
        	      "didId": 2,
        	      "didSize": 1,
        	      "representsVin": false
        	    })..")));
    dff_ptr->addDidRef(did_ptr);

    // Setup event and DTC relations
    dtc.reset(new DemDtc(dtc_cfg));
    dtc->SetFFRef(dff_ptr);
    ev.reset(new event::DemEvent(event_cfg));
    dtc->SetEvent(ev);
    ev->RegisterDtc(dtc);

    // Creating the DID's data and size for the mocked gatherDidInfo function
    ara::core::Vector<uint8_t> didData_1{0x55};
    size_t didSize_1 = 1;

    ara::core::Vector<uint8_t> didData_2{0xAA};
    size_t didSize_2 = 1;
    // Expect calls to the mocked gatherDidInfo function and set the freeze frame DID's to the specified values
    EXPECT_CALL(*std::static_pointer_cast<DiagnosticFreezeFrameMock>(dff_ptr), gatherDidInfo(_, _, _))
        .Times(2)
        .WillOnce(DoAll(SetArgReferee<1>(didData_1), SetArgPointee<2>(didSize_1), Return(true)))
        .WillOnce(DoAll(SetArgReferee<1>(didData_2), SetArgPointee<2>(didSize_2), Return(true)));
    // Start the operation cycle
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    // Simulate reporting of a FAILED testResult
    ev->SetEventStatus(MonitorActionType::kFailed);

    // Restart the operation cycle to test the collection of the freeze frame in pending status
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kEnd);
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    // Simulate reporting of a PREFAILED testResult
    ev->SetEventStatus(MonitorActionType::kPrefailed);

    /*TODO check about the right values to be set for the status byte in case
     *     of pre-failed event
     */

    /*
     * 0 TF	0
     * 1 TFTOC	0
     * 2 PDTC	1
     * 3 CDTC	0
     * 4 TNCSLC	0
     * 5 TFSLC	1
     * 6 TNCTOC	1
     * 7 WIR	0
     *  */
    //    EXPECT_EQ(0x64, ev->GetUdsStatus().GetStatusByte().to_ulong());
    EXPECT_EQ(0x2F, dtc->GetStatus().Get());

    // Check that the freeze frame configured DID's are stored in the DTC memory path (aka. file)
    test_file.open(dtc_cfg.get<std::string>("diagnosticTroubleCodeProps.dtcMemMapPath").c_str());
    EXPECT_EQ(test_file.get(), 0x55);
    EXPECT_EQ(test_file.get(), 0xAA);
    // Dummy get to check on EOF
    test_file.get();
    EXPECT_TRUE(test_file.eof());
    test_file.close();
}

/*
 * Testing freeze frame capture and storage while memory entry storage trigger is test failed
 * */
TEST_F(FreezeFrameStorageTestFixture, FailedDtcFreezeFrameStorage)
{

    // Setting event memory entry storage trigger to test failed
    event_cfg.put<int>(
        "DiagnosticCommonProps.memoryEntryStorageTrigger", DiagnosticMemoryEntryStorageTriggerEnum::TEST_FAILED);
    // Setting event fault counter to 1
    event_cfg.put<int>("fccThreshold", 1);
    // Setting freeze frame storage trigger to test failed
    ff_cfg.put<int>("trigger", 3);
    // Creating a freeze frame object using the freeze frame mock class
    eventdata::DiagnosticFreezeFrame::Ptr dff_ptr(new DiagnosticFreezeFrameMock(
        ff_cfg.get<uint32_t>("recordNo"), static_cast<eventdata::RecordTriggerEnum>(ff_cfg.get<uint32_t>("trigger"))));

    // Add two DID's to the freeze frame
    did_ptr.reset(new eventdata::DidConfiguration(StringToPropertyTree(R"..({
        	      "didId": 1,
        	      "didSize": 1,
        	      "representsVin": false
        	    })..")));
    dff_ptr->addDidRef(did_ptr);

    did_ptr.reset(new eventdata::DidConfiguration(StringToPropertyTree(R"..({
        	      "didId": 2,
        	      "didSize": 1,
        	      "representsVin": false
        	    })..")));
    dff_ptr->addDidRef(did_ptr);

    // Setup event and DTC relations
    dtc.reset(new DemDtc(dtc_cfg));
    dtc->SetFFRef(dff_ptr);
    ev.reset(new event::DemEvent(event_cfg));
    dtc->SetEvent(ev);
    ev->RegisterDtc(dtc);

    // Creating the DID's data and size for the mocked gatherDidInfo function
    ara::core::Vector<uint8_t> didData_1{0x55};
    size_t didSize_1 = 1;

    ara::core::Vector<uint8_t> didData_2{0xAA};
    size_t didSize_2 = 1;
    // Expect calls to the mocked gatherDidInfo function and set the freeze frame DID's to the specified values
    EXPECT_CALL(*std::static_pointer_cast<DiagnosticFreezeFrameMock>(dff_ptr), gatherDidInfo(_, _, _))
        .Times(2)
        .WillOnce(DoAll(SetArgReferee<1>(didData_1), SetArgPointee<2>(didSize_1), Return(true)))
        .WillOnce(DoAll(SetArgReferee<1>(didData_2), SetArgPointee<2>(didSize_2), Return(true)));
    // Start the operation cycle
    ev->ReportOperationCycleStateTransition(OperationCycleStateType::kStart);

    // Simulate reporting of a FAILED testResult
    ev->SetEventStatus(MonitorActionType::kFailed);

    /*
     * 0 TF	1
     * 1 TFTOC	1
     * 2 PDTC	1
     * 3 CDTC	1
     * 4 TNCSLC	0
     * 5 TFSLC	1
     * 6 TNCTOC	0
     * 7 WIR	0
     *  */
    EXPECT_EQ(0x2F, dtc->GetStatus().Get());

    // Check that the freeze frame configured DID's are stored in the DTC memory path (aka. file)
    test_file.open(dtc_cfg.get<std::string>("diagnosticTroubleCodeProps.dtcMemMapPath").c_str());
    EXPECT_EQ(test_file.get(), 0x55);
    EXPECT_EQ(test_file.get(), 0xAA);
    // Dummy get to check on EOF
    test_file.get();
    EXPECT_TRUE(test_file.eof());
    test_file.close();
}

} /* namespace event */
} /* namespace dem */
} /* namespace diag */
} /* namespace ara */
