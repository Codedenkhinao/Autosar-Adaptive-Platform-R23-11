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

#include "test-helpers/test_helper.h"
#include "transfer/transfer_instance.h"
#include "transfer/receive_types.h"

namespace ara
{
namespace ucm
{
namespace libs
{

using ::testing::Eq;
using ::testing::StrEq;
using ::testing::StrictMock;
using ::testing::Return;
using ::testing::_;

class TransferInstanceTestFixture : public ::testing::Test
{
public:
    const TransferIdType id = 335;
    TransferStatusKvsMock transferStatusStorage_;

    TransferInstance& getTransferInstance()
    {
        if (!ti_) {
            ti_ = std::make_unique<TransferInstance>(id, kTestTemporaryDir, transferStatusStorage_, fsMock_);
        }
        return *ti_;
    }

    std::unique_ptr<TransferInstance> ti_;
    StrictMock<FilesystemMock> fsMock_;
};

// TransferExit unit-test
TEST_F(TransferInstanceTestFixture, TransferExit_Success)
{
    constexpr ara::core::StringView strData = "FT-UCM";
    const ByteVectorType byteData(strData.begin(), strData.end());

    EXPECT_CALL(fsMock_, DoesDirectoryExist(Eq(kTestTemporaryDir))).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT32_MAX));
    EXPECT_CALL(fsMock_, PreallocateFile(_, _, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, ChangeFilePermissions(_, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(transferStatusStorage_, GetStatus(_)).Times(1);
    EXPECT_CALL(transferStatusStorage_, StoreStatus(_, _)).Times(2);
    EXPECT_CALL(transferStatusStorage_, RemoveStatus(_)).Times(1);

    // Activate TransferStart (change state) (datasize should be 6)
    const TransferStartReturnType tsReturn = getTransferInstance().TransferStart(strData.length());
    EXPECT_EQ(tsReturn.transferStartSuccess, TransferStartSuccessType::kSuccess);

    // Activate TransferData (stream data correctly)
    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    const TransferDataReturnType tdReturn = getTransferInstance().TransferData(byteData, 1);  // data, blockcounter
    EXPECT_EQ(tdReturn, TransferDataReturnType::kSuccess);

    const TransferExitReturnType teReturn = getTransferInstance().TransferExit();
    EXPECT_EQ(teReturn, TransferExitReturnType::kSuccess);
}

TEST_F(TransferInstanceTestFixture, TransferExit_WrongOperation)
{
    EXPECT_CALL(transferStatusStorage_, GetStatus(_)).Times(1);
    EXPECT_CALL(transferStatusStorage_, RemoveStatus(_)).Times(1);

    const TransferExitReturnType teReturn = getTransferInstance().TransferExit();
    EXPECT_EQ(teReturn, TransferExitReturnType::kOperationNotPermitted);
}

TEST_F(TransferInstanceTestFixture, TransferExit_LackOfData)
{
    constexpr ara::core::StringView strData = "FT-UCM";
    ByteVectorType byteData(strData.begin(), strData.end());

    EXPECT_CALL(fsMock_, DoesDirectoryExist(Eq(kTestTemporaryDir))).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT32_MAX));
    EXPECT_CALL(fsMock_, PreallocateFile(_, _, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, ChangeFilePermissions(_, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(transferStatusStorage_, GetStatus(_)).Times(1);
    EXPECT_CALL(transferStatusStorage_, StoreStatus(_, _)).Times(2);
    EXPECT_CALL(transferStatusStorage_, RemoveStatus(_)).Times(1);

    // Activate TransferStart (change state) (datasize should be 6)
    const TransferStartReturnType tsReturn = getTransferInstance().TransferStart(10);
    EXPECT_EQ(tsReturn.transferStartSuccess, TransferStartSuccessType::kSuccess);

    // Activate TransferData (stream data correctly)
    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    const TransferDataReturnType tdReturn = getTransferInstance().TransferData(byteData, 1);  // data, blockcounter
    EXPECT_EQ(tdReturn, TransferDataReturnType::kSuccess);

    const TransferExitReturnType teReturn = getTransferInstance().TransferExit();
    EXPECT_EQ(teReturn, TransferExitReturnType::kInsufficientData);
}

TEST_F(TransferInstanceTestFixture, TransferExit_HasNotCalledTransferData)
{
    EXPECT_CALL(fsMock_, DoesDirectoryExist(Eq(kTestTemporaryDir))).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT32_MAX));
    EXPECT_CALL(fsMock_, PreallocateFile(_, _, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, ChangeFilePermissions(_, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(transferStatusStorage_, GetStatus(_)).Times(1);
    EXPECT_CALL(transferStatusStorage_, StoreStatus(_, _)).Times(1);
    EXPECT_CALL(transferStatusStorage_, RemoveStatus(_)).Times(1);

    // Activate TransferStart (change state) (datasize should be 6)
    const TransferStartReturnType tsReturn = getTransferInstance().TransferStart(10);
    EXPECT_EQ(tsReturn.transferStartSuccess, TransferStartSuccessType::kSuccess);

    const TransferExitReturnType teReturn = getTransferInstance().TransferExit();
    EXPECT_EQ(teReturn, TransferExitReturnType::kOperationNotPermitted);
}

// TransferData unit-test
TEST_F(TransferInstanceTestFixture, TransferData_Success)
{
    constexpr ara::core::StringView strData1 = "ADAPTIVE ";  // 9 bytes
    const ByteVectorType byteData1(strData1.begin(), strData1.end());
    constexpr ara::core::StringView strData2 = "AUTOSAR ";  // 8 bytes
    const ByteVectorType byteData2(strData2.begin(), strData2.end());
    constexpr ara::core::StringView strData3 = "FT-UCM";  // 6 bytes
    const ByteVectorType byteData3(strData3.begin(), strData3.end());

    EXPECT_CALL(fsMock_, DoesDirectoryExist(Eq(kTestTemporaryDir))).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT32_MAX));
    EXPECT_CALL(fsMock_, PreallocateFile(_, _, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, ChangeFilePermissions(_, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(transferStatusStorage_, GetStatus(_)).Times(1);
    EXPECT_CALL(transferStatusStorage_, StoreStatus(_, _)).Times(4);
    EXPECT_CALL(transferStatusStorage_, RemoveStatus(_)).Times(1);

    // Activate TransferStart (change state) (datasize should be 23)
    const TransferStartReturnType tsReturn = getTransferInstance().TransferStart(23);
    EXPECT_EQ(tsReturn.transferStartSuccess, TransferStartSuccessType::kSuccess);

    // Activate TransferData 1of3
    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    TransferDataReturnType tdReturn = getTransferInstance().TransferData(byteData1, 1);  // data, blockcounter
    EXPECT_EQ(tdReturn, TransferDataReturnType::kSuccess);

    // Activate TransferData 2of3
    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    tdReturn = getTransferInstance().TransferData(byteData2, 2);  // data, blockcounter
    EXPECT_EQ(tdReturn, TransferDataReturnType::kSuccess);

    // Activate TransferData 3of3
    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    tdReturn = getTransferInstance().TransferData(byteData3, 3);  // data, blockcounter
    EXPECT_EQ(tdReturn, TransferDataReturnType::kSuccess);

    // Activate TransferExit to properly end transfer sequence
    const TransferExitReturnType teReturn = getTransferInstance().TransferExit();
    EXPECT_EQ(teReturn, TransferExitReturnType::kSuccess);
}

TEST_F(TransferInstanceTestFixture, TransferData_WrongOperation)
{
    constexpr ara::core::StringView strData1 = "ADAPTIVE ";  // 9 bytes
    const ByteVectorType byteData1(strData1.begin(), strData1.end());

    EXPECT_CALL(transferStatusStorage_, GetStatus(_)).Times(1);
    EXPECT_CALL(transferStatusStorage_, RemoveStatus(_)).Times(1);

    // Activate TransferData 1of3
    const TransferDataReturnType tdReturn = getTransferInstance().TransferData(byteData1, 1);  // data, blockcounter
    EXPECT_EQ(tdReturn, TransferDataReturnType::kOperationNotPermitted);
}

TEST_F(TransferInstanceTestFixture, TransferData_ExceedDataSize)
{
    constexpr ara::core::StringView strData1 = "ADAPTIVE ";  // 9 bytes
    const ByteVectorType byteData1(strData1.begin(), strData1.end());
    constexpr ara::core::StringView strData2 = "AUTOSAR ";  // 8 bytes
    const ByteVectorType byteData2(strData2.begin(), strData2.end());
    constexpr ara::core::StringView strData3 = "FT-UCM";  // 6 bytes
    const ByteVectorType byteData3(strData3.begin(), strData3.end());

    EXPECT_CALL(fsMock_, DoesDirectoryExist(Eq(kTestTemporaryDir))).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT32_MAX));
    EXPECT_CALL(fsMock_, PreallocateFile(_, _, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, ChangeFilePermissions(_, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(transferStatusStorage_, GetStatus(_)).Times(1);
    EXPECT_CALL(transferStatusStorage_, StoreStatus(_, _)).Times(3);
    EXPECT_CALL(transferStatusStorage_, RemoveStatus(_)).Times(1);

    // Activate TransferStart (change state) (datasize should be 23)
    const TransferStartReturnType tsReturn = getTransferInstance().TransferStart(20);
    EXPECT_EQ(tsReturn.transferStartSuccess, TransferStartSuccessType::kSuccess);

    // Activate TransferData 1of3
    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    TransferDataReturnType tdReturn = getTransferInstance().TransferData(byteData1, 1);  // data, blockcounter
    EXPECT_EQ(tdReturn, TransferDataReturnType::kSuccess);

    // Activate TransferData 2of3
    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    tdReturn = getTransferInstance().TransferData(byteData2, 2);  // data, blockcounter
    EXPECT_EQ(tdReturn, TransferDataReturnType::kSuccess);

    // Activate TransferData 3of3
    tdReturn = getTransferInstance().TransferData(byteData3, 3);  // data, blockcounter
    EXPECT_EQ(tdReturn, TransferDataReturnType::kIncorrectSize);
}

TEST_F(TransferInstanceTestFixture, TransferData_WrongDataBlock)
{
    constexpr ara::core::StringView strData1 = "ADAPTIVE ";  // 9 bytes
    const ByteVectorType byteData1(strData1.begin(), strData1.end());
    constexpr ara::core::StringView strData2 = "AUTOSAR ";  // 8 bytes
    const ByteVectorType byteData2(strData2.begin(), strData2.end());
    constexpr ara::core::StringView strData3 = "FT-UCM";  // 6 bytes
    const ByteVectorType byteData3(strData3.begin(), strData3.end());

    EXPECT_CALL(fsMock_, DoesDirectoryExist(Eq(kTestTemporaryDir))).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT32_MAX));
    EXPECT_CALL(fsMock_, PreallocateFile(_, _, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, ChangeFilePermissions(_, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(transferStatusStorage_, GetStatus(_)).Times(1);
    EXPECT_CALL(transferStatusStorage_, StoreStatus(_, _)).Times(2);
    EXPECT_CALL(transferStatusStorage_, RemoveStatus(_)).Times(1);

    // Activate TransferStart (change state) (datasize should be 23)
    const TransferStartReturnType tsReturn = getTransferInstance().TransferStart(23);
    EXPECT_EQ(tsReturn.transferStartSuccess, TransferStartSuccessType::kSuccess);

    // Activate TransferData 1of3
    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    TransferDataReturnType tdReturn = getTransferInstance().TransferData(byteData1, 1);  // data, blockcounter
    EXPECT_EQ(tdReturn, TransferDataReturnType::kSuccess);

    // Activate TransferData 3of3
    tdReturn = getTransferInstance().TransferData(byteData3, 3);  // data, blockcounter
    EXPECT_EQ(tdReturn, TransferDataReturnType::kIncorrectBlock);
}

// TransferStart unit-test
TEST_F(TransferInstanceTestFixture, TransferStart_Success)
{
    EXPECT_CALL(fsMock_, DoesDirectoryExist(Eq(kTestTemporaryDir))).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT32_MAX));
    EXPECT_CALL(fsMock_, PreallocateFile(_, _, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, ChangeFilePermissions(_, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(transferStatusStorage_, GetStatus(_)).Times(1);
    EXPECT_CALL(transferStatusStorage_, StoreStatus(_, _)).Times(1);

    const TransferStartReturnType tsReturn = getTransferInstance().TransferStart(100);
    EXPECT_EQ(tsReturn.transferStartSuccess, TransferStartSuccessType::kSuccess);
}

TEST_F(TransferInstanceTestFixture, TransferStart_ExceedFreeLocalMemory)
{
    EXPECT_CALL(fsMock_, DoesDirectoryExist(Eq(kTestTemporaryDir))).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT32_MAX));
    EXPECT_CALL(transferStatusStorage_, GetStatus(_)).Times(1);

    const TransferStartReturnType tsReturn = getTransferInstance().TransferStart(UINT64_MAX);
    EXPECT_EQ(tsReturn.transferStartSuccess, TransferStartSuccessType::kInsufficientMemory);
}

// GetPackage unit-test
TEST_F(TransferInstanceTestFixture, GetPackageFilename)
{
    constexpr ara::core::StringView strData = "FT-UCM";

    const ByteVectorType byteData(strData.begin(), strData.end());

    EXPECT_CALL(fsMock_, DoesDirectoryExist(Eq(kTestTemporaryDir))).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT32_MAX));
    EXPECT_CALL(fsMock_, PreallocateFile(_, _, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, ChangeFilePermissions(_, _)).Times(1).WillOnce(Return(true));
    EXPECT_CALL(transferStatusStorage_, GetStatus(_)).Times(1);
    EXPECT_CALL(transferStatusStorage_, StoreStatus(_, _)).Times(2);
    EXPECT_CALL(transferStatusStorage_, RemoveStatus(_)).Times(1);

    // Activate TransferStart (change state) (datasize should be 6)
    const TransferStartReturnType tsReturn = getTransferInstance().TransferStart(6);
    EXPECT_EQ(tsReturn.transferStartSuccess, TransferStartSuccessType::kSuccess);

    // Activate TransferData (stream data correctly)
    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    const TransferDataReturnType tdReturn = getTransferInstance().TransferData(byteData, 1);  // data, blockcounter
    EXPECT_EQ(tdReturn, TransferDataReturnType::kSuccess);

    const TransferExitReturnType teReturn = getTransferInstance().TransferExit();
    EXPECT_EQ(teReturn, TransferExitReturnType::kSuccess);

    const ara::core::String gppReturn = getTransferInstance().GetPackageFilename();

    ASSERT_EQ(gppReturn, kTestTemporaryDir + "/335.zip");
}

}  // namespace libs
}  // namespace ucm
}  // namespace ara
