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

#include "ara/core/vector.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

#include "dem/config/did_configuration.h"
#include "dem/events/event_related_data/diagnostic_freeze_frame.h"
using ara::diag::dem::eventdata::RecordTriggerEnum;
using ara::diag::dem::eventdata::DiagnosticFreezeFrame;

namespace ara
{
namespace diag
{
namespace dem
{
namespace eventdata
{

class FreezeFrameReadDidMock : public DiagnosticFreezeFrame
{
public:
    using DiagnosticFreezeFrame::DiagnosticFreezeFrame;
    virtual ~FreezeFrameReadDidMock() = default;

    MOCK_METHOD3(gatherDidInfo, bool(uint32_t, ara::core::Vector<uint8_t>&, size_t*));
};

struct FreezeFrameTest : ara::diag::internal::test::DiagBaseTest
{ };

TEST_F(FreezeFrameTest, GetSnapshotData)
{
    // arrange
    auto freezeFrame = std::make_shared<FreezeFrameReadDidMock>(9, RecordTriggerEnum::TEST_FAILED);
    auto did1 = std::make_shared<DidConfiguration>(StringToPropertyTree(R"..({
      "didId": 0,
      "didSize": 3,
      "representsVin": false
    }).."));
    auto did2 = std::make_shared<DidConfiguration>(StringToPropertyTree(R"..({
      "didId": 1,
      "didSize": 5,
      "representsVin": true
    }).."));
    freezeFrame->addDidRef(did1);
    freezeFrame->addDidRef(did2);

    ara::core::Vector<uint8_t> didData1{0x13u, 0x37u};
    ara::core::Vector<uint8_t> didData2{0x42u, 0x11u, 0xfu};

    EXPECT_CALL(*freezeFrame, gatherDidInfo(testing::_, testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(
            testing::SetArgReferee<1>(didData1), testing::SetArgPointee<2>(didData1.size()), testing::Return(true)))
        .WillOnce(testing::DoAll(
            testing::SetArgReferee<1>(didData2), testing::SetArgPointee<2>(didData2.size()), testing::Return(true)));

    ara::core::Vector<uint8_t> expected{0x00u, 0x00u, 0x13u, 0x37u, 0x00u, 0x01u, 0x42u, 0x11u, 0xfu};

    // act
    auto actual = freezeFrame->GetSnapshotData();

    // assert
    ASSERT_THAT(actual, testing::ContainerEq(expected));
}

}  // namespace eventdata
}  // namespace dem
}  // namespace diag
}  // namespace ara
