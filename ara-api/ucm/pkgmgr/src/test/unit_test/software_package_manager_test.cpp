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

#include "gtest/gtest.h"
#include "gmock/gmock.h"
#include "test_helper.h"
#include <limits>

#include "software_package_manager.h"

using ::testing::Eq;
using ::testing::Ne;
using ::testing::_;
using ::testing::Return;
using ::testing::StrictMock;
using ::testing::InSequence;
using ara::ucm::libs::TransferDataReturnType;
using ara::ucm::libs::TransferExitReturnType;
using ara::ucm::libs::TransferStartReturnType;
using ara::ucm::libs::TransferStartSuccessType;
using ara::ucm::TransferIdType;
using ara::ucm::ByteVectorType;

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class SoftwarePackageManagerFixture : public ::testing::Test
{
public:
    SoftwarePackageManagerFixture()
        : packagesData_{std::make_unique<libs::TransferIdToSoftwarePackageFactory>()}
        , target_(testPath,
              std::make_unique<SoftwarePackageExtractorMock>(),
              std::make_unique<SoftwarePackageParserStub>(SoftwarePackageManifest{ActionType::kInstall,
                  "activationAction",
                  "category",
                  "compressedSoftwarePackageSize",
                  "diagnosticAddress",
                  "isDeltaPackage",
                  libs::Version("0.5.0"),
                  "packagerID",
                  "shortName",
                  "typeApproval",
                  "ucmIdentifier",
                  "uncompressedSoftwarePackageSize",
                  "uuid",
                  ara::core::Map<ara::core::String, ara::core::String>(),
                  "packagerSignature"}),
              std::move(packagesData_),
              libs::TransferStatusKvs(),
              CurrentStatusKvs(),
              fsMock_)
        , swclManager_("rootDirectory", fsMock_, swclParserMock_)
    { }

    TransferIdType ExpectSetupTransfer(const std::uint32_t size)
    {
        {
            InSequence seq;
            EXPECT_CALL(fsMock_, DoesDirectoryExist(_)).Times(1).WillOnce(Return(true));
            EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT64_MAX));
            EXPECT_CALL(fsMock_, PreallocateFile(_, _, _)).Times(1).WillOnce(Return(true));
            EXPECT_CALL(fsMock_, ChangeFilePermissions(_, _)).Times(1).WillOnce(Return(true));
        }
        auto future = target_.TransferStart(size);
        future.wait();
        const auto result = future.GetResult();
        EXPECT_TRUE(result.HasValue());
        return result.Value().id;
    }

    const ByteVectorType CreateDataBlockWithSize(const std::uint32_t size)
    {
        ByteVectorType block;
        for (uint32_t i = 0; i < size; i++) {
            block.emplace_back(0xFF);
        }
        return block;
    }

    uint64_t ExpectTransmitBlocks(uint64_t amountOfBlocksToTransmit, TransferIdType id, uint64_t blockCounter)
    {
        for (; blockCounter < amountOfBlocksToTransmit; blockCounter++) {
            EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
            auto future = target_.TransferData(id, CreateDataBlockWithSize(1), blockCounter);
            future.wait();
        }
        return amountOfBlocksToTransmit - 1;
    }

    const ara::core::String testPath = "kTemporaryDirectory";
    StrictMock<libs::FilesystemMock> fsMock_;
    std::unique_ptr<libs::TransferIdToSoftwarePackageFactory> packagesData_;
    SoftwarePackageManager target_;
    StrictMock<SoftwareClusterManifestParserMock> swclParserMock_;
    FileSystemSWCLManagerStub swclManager_;
};

TEST_F(SoftwarePackageManagerFixture, CanGetUniqueTransferId)
{
    std::set<TransferIdType> startedSessions;
    constexpr uint8_t runs = 100;
    for (uint8_t i = 0; i < runs; i++) {
        const TransferIdType newSession = ExpectSetupTransfer(1);
        EXPECT_EQ(startedSessions.find(newSession), startedSessions.end());
        startedSessions.emplace(newSession);
    }
}

TEST_F(SoftwarePackageManagerFixture, CanStartTransfer)
{
    {
        InSequence seq;
        EXPECT_CALL(fsMock_, DoesDirectoryExist(_)).Times(1).WillOnce(Return(true));
        EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT64_MAX));
        EXPECT_CALL(fsMock_, PreallocateFile(_, _, _)).Times(1).WillOnce(Return(true));
        EXPECT_CALL(fsMock_, ChangeFilePermissions(_, _)).Times(1).WillOnce(Return(true));
    }
    auto future = target_.TransferStart(1);
    future.wait();
    const auto result = future.GetResult();
    EXPECT_TRUE(result.HasValue());
}

TEST_F(SoftwarePackageManagerFixture, CanStartTransferConcurrently)
{
    {
        InSequence seq;
        EXPECT_CALL(fsMock_, DoesDirectoryExist(_)).Times(1).WillOnce(Return(true));
        EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT64_MAX));
        EXPECT_CALL(fsMock_, PreallocateFile(_, _, _)).Times(1).WillOnce(Return(true));
        EXPECT_CALL(fsMock_, ChangeFilePermissions(_, _)).Times(1).WillOnce(Return(true));
    }
    auto future1 = target_.TransferStart(1);
    future1.wait();
    const auto result1 = future1.GetResult();

    {
        InSequence seq;
        EXPECT_CALL(fsMock_, DoesDirectoryExist(_)).Times(1).WillOnce(Return(true));
        EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT64_MAX));
        EXPECT_CALL(fsMock_, PreallocateFile(_, _, _)).Times(1).WillOnce(Return(true));
        EXPECT_CALL(fsMock_, ChangeFilePermissions(_, _)).Times(1).WillOnce(Return(true));
    }
    auto future2 = target_.TransferStart(1);
    future2.wait();
    const auto result2 = future2.GetResult();

    EXPECT_TRUE(result1.HasValue());
    EXPECT_TRUE(result2.HasValue());
}

TEST_F(SoftwarePackageManagerFixture, DoesRejectTransferIfInsufficientSize)
{
    {
        InSequence seq;
        EXPECT_CALL(fsMock_, DoesDirectoryExist(_)).Times(1).WillOnce(Return(true));
        EXPECT_CALL(fsMock_, GetFreeDiskSpace(_)).Times(1).WillOnce(Return(UINT32_MAX));
    }
    auto future = target_.TransferStart(std::numeric_limits<std::uint64_t>::max());
    future.wait();
    const auto result = future.GetResult();

    EXPECT_TRUE(result.CheckError(UcmErrorsErrc::kInsufficientMemory));
}

TEST_F(SoftwarePackageManagerFixture, DoesReturnOperationNotPermitted_NoDataTransferred)
{
    const TransferIdType transferId = ExpectSetupTransfer(123);

    auto future = target_.TransferExit(transferId);
    future.wait();
    const auto result = future.GetResult();

    EXPECT_TRUE(result.CheckError(UcmErrorsErrc::kOperationNotPermitted));
}

TEST_F(SoftwarePackageManagerFixture, DoesTransferDataForSingleBlock)
{
    const TransferIdType transferId = ExpectSetupTransfer(1);

    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    auto future = target_.TransferData(transferId, {0xFF}, 1);
    future.wait();
    const auto result = future.GetResult();

    EXPECT_TRUE(result.HasValue());
}

TEST_F(SoftwarePackageManagerFixture, DoesTransferDataConcurrently)
{
    const TransferIdType session1 = ExpectSetupTransfer(1);
    const TransferIdType session2 = ExpectSetupTransfer(1);

    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    auto future1 = target_.TransferData(session1, {0xFF}, 1);
    future1.wait();
    const auto result1 = future1.GetResult();

    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    auto future2 = target_.TransferData(session2, {0xF0}, 1);
    future2.wait();
    const auto result2 = future2.GetResult();

    EXPECT_TRUE(result1.HasValue());
    EXPECT_TRUE(result2.HasValue());
}

TEST_F(SoftwarePackageManagerFixture, DoesReturnInsufficientData_LessDataThanAdvertised)
{
    constexpr uint32_t dataSizeAdvertisedInBytes = 10000;
    constexpr uint32_t dataSizeActuallyTransmittedInBytes = 1;
    const TransferIdType transferId = ExpectSetupTransfer(dataSizeAdvertisedInBytes);
    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    target_.TransferData(transferId, CreateDataBlockWithSize(dataSizeActuallyTransmittedInBytes), 1);

    auto future = target_.TransferExit(transferId);
    future.wait();
    const auto result = future.GetResult();

    EXPECT_TRUE(result.CheckError(UcmErrorsErrc::kInsufficientData));
}

TEST_F(SoftwarePackageManagerFixture, DoesReturnOperationNotPermitted_NoDataSent)
{
    constexpr uint32_t dataSizeAdvertisedInBytes = 10000;
    const TransferIdType transferId = ExpectSetupTransfer(dataSizeAdvertisedInBytes);

    auto future = target_.TransferExit(transferId);
    future.wait();
    const auto result = future.GetResult();

    EXPECT_TRUE(result.CheckError(UcmErrorsErrc::kOperationNotPermitted));
}

TEST_F(SoftwarePackageManagerFixture, DoesDetectMoreDataThanAdvertised)
{
    constexpr uint32_t dataSizeAdvertisedInBytes = 1;
    constexpr uint32_t dataSizeActuallyTransmittedInBytes = 10;
    const TransferIdType transferId = ExpectSetupTransfer(dataSizeAdvertisedInBytes);

    auto future = target_.TransferData(transferId, CreateDataBlockWithSize(dataSizeActuallyTransmittedInBytes), 1);
    future.wait();
    const auto transferDataResult = future.GetResult();

    EXPECT_TRUE(transferDataResult.CheckError(UcmErrorsErrc::kIncorrectSize));
}

TEST_F(SoftwarePackageManagerFixture, DoesDetectIncorrectBlockSize)
{
    constexpr uint32_t dataSizeAdvertisedInBytes = 4096;
    const TransferIdType transferId = ExpectSetupTransfer(dataSizeAdvertisedInBytes);

    auto future = target_.TransferData(transferId, CreateDataBlockWithSize(UCM_DATA_BLOCK_SIZE + 1), 1);
    future.wait();
    const auto transferDataResult = future.GetResult();

    EXPECT_TRUE(transferDataResult.CheckError(UcmErrorsErrc::kIncorrectBlockSize));
}

TEST_F(SoftwarePackageManagerFixture, DoesDetectRetransmittedBlock)
{
    const TransferIdType transferId = ExpectSetupTransfer(100);
    const auto lastSentBlock = ExpectTransmitBlocks(1, transferId, 1);

    auto future = target_.TransferData(transferId, CreateDataBlockWithSize(1), lastSentBlock);
    future.wait();
    const auto transferDataResult = future.GetResult();

    ASSERT_FALSE(transferDataResult.HasValue());
    ASSERT_EQ(transferDataResult.Error().Value(), static_cast<int>(UcmErrorsErrc::kIncorrectBlock));
}

TEST_F(SoftwarePackageManagerFixture, DoesRejectBlockCounterZero)
{
    const TransferIdType transferId = ExpectSetupTransfer(100);

    auto future = target_.TransferData(transferId, CreateDataBlockWithSize(1), 0);
    future.wait();
    const auto transferDataResult = future.GetResult();

    EXPECT_TRUE(transferDataResult.CheckError(UcmErrorsErrc::kIncorrectBlock));
}

TEST_F(SoftwarePackageManagerFixture, DoesDetectWrongBlockOrdering)
{
    const TransferIdType transferId = ExpectSetupTransfer(100);
    const auto lastSentBlock = ExpectTransmitBlocks(3, transferId, 1) + 2;
    auto future = target_.TransferData(transferId, CreateDataBlockWithSize(1), lastSentBlock);
    future.wait();
    const auto transferDataResult = future.GetResult();

    EXPECT_TRUE(transferDataResult.CheckError(UcmErrorsErrc::kIncorrectBlock));
}

TEST_F(SoftwarePackageManagerFixture, DoesTransferVariableSizeBlocks)
{
    const TransferIdType transferId = ExpectSetupTransfer(3);
    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    auto future = target_.TransferData(transferId, {0x12, 0x34}, 1);
    future.wait();
    auto transferDataResult = future.GetResult();
    EXPECT_TRUE(transferDataResult.HasValue());

    EXPECT_CALL(fsMock_, WriteToFile(_, _)).Times(1).WillOnce(Return(true));
    future = target_.TransferData(transferId, {0x56}, 2);
    future.wait();
    transferDataResult = future.GetResult();

    EXPECT_TRUE(transferDataResult.HasValue());
}

TEST_F(SoftwarePackageManagerFixture, DoesDetectInvalidId_TransferData)
{
    const TransferIdType invalidTransferId = 123;

    auto future = target_.TransferData(invalidTransferId, CreateDataBlockWithSize(1), 1);
    future.wait();
    const auto result = future.GetResult();

    EXPECT_TRUE(result.CheckError(UcmErrorsErrc::kInvalidTransferId));
}

TEST_F(SoftwarePackageManagerFixture, DoesDetectInvalidId_TransferExit)
{
    const TransferIdType invalidTransferId = 123;

    auto future = target_.TransferExit(invalidTransferId);
    future.wait();
    const auto result = future.GetResult();

    EXPECT_TRUE(result.CheckError(UcmErrorsErrc::kInvalidTransferId));
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
