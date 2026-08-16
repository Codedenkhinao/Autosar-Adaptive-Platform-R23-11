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

// std
#include <dirent.h>
#include <fstream>
#include <iostream>
#include <cstdint>
// ara
#include "ara/log/logger.h"
// ucm-libs
#include "test-helpers/test_helper.h"
#include "transfer/map_of_serial_id_to_ptr.h"
#include "transfer/serial_id_generator.h"
#include "transfer/software_package_data_factory.h"
// gtest
#include "gmock/gmock.h"
#include "gtest/gtest.h"

namespace ara
{
namespace ucm
{
namespace libs
{

using ::testing::Eq;
using ::testing::Ne;
using ::testing::StrEq;
using ::testing::StrictMock;
using ::testing::_;

class TransferIdToSoftwarePackageFactoryTestFixture : public ::testing::Test
{
public:
    std::shared_ptr<SoftwarePackageData> CreateSoftwarePackageData(TransferStatusKvs& kvs, TransferIdType id)
    {
        return std::make_shared<SoftwarePackageData>(id, kTestTemporaryDir, kvs, log_, fsMock_);
    }

    const ara::core::String logPrefix_{"TransferIdToSoftwarePackageFactoryTestFixture"};
    ara::log::Logger& log_{
        ara::log::CreateLogger("TEST", "VehiclePackageManagerImpl test", ara::log::LogLevel::kVerbose)};

    TransferIdToSoftwarePackageFactory data_;
    StrictMock<TransferStatusKvsMock> tssm_;
    StrictMock<TransferStatusKvsMock> tssm2_;
    StrictMock<FilesystemMock> fsMock_;
};

TEST_F(TransferIdToSoftwarePackageFactoryTestFixture, GetItem_Success)
{
    constexpr uint64_t key = 1;
    EXPECT_CALL(tssm_, GetStatus(_)).Times(1);
    const auto value = CreateSoftwarePackageData(tssm_, key);

    data_.AddItem(key, value);
    const auto item = data_.GetItem(key);

    EXPECT_TRUE(item != nullptr);
    EXPECT_TRUE(item->GetID() == value->GetID());
}

TEST_F(TransferIdToSoftwarePackageFactoryTestFixture, GetItem_Fail)
{
    constexpr uint64_t key = 1;

    const auto item = data_.GetItem(key);

    EXPECT_EQ(item, nullptr);
}

TEST_F(TransferIdToSoftwarePackageFactoryTestFixture, AddNewItemWithId_Success)
{
    EXPECT_CALL(tssm_, GetStatus(_)).Times(1);
    SoftwarePackageDataFactory factory(tssm_, log_, fsMock_);
    ara::ucm::libs::SerialIDGenerator<ara::ucm::TransferIdType> idGenerator;
    const auto item = data_.AddNewItemWithId(idGenerator, factory, kTestTemporaryDir);

    EXPECT_TRUE(item);

    const auto v = *item;

    EXPECT_EQ(v.first, 1);
    EXPECT_EQ(v.second->GetID(), v.first);
    EXPECT_EQ(v.second->GetState(), SwPackageStateType::kTransferring);
}

TEST_F(TransferIdToSoftwarePackageFactoryTestFixture, DeleteItem_Success)
{
    constexpr uint64_t key = 1;
    EXPECT_CALL(tssm_, GetStatus(_)).Times(1);
    const std::shared_ptr<SoftwarePackageData> value = CreateSoftwarePackageData(tssm_, 3);
    data_.AddItem(key, value);
    data_.DeleteItem(key);

    const auto item = data_.GetItem(key);

    EXPECT_FALSE(item);
}

TEST_F(TransferIdToSoftwarePackageFactoryTestFixture, DeleteItem_Fail)
{
    constexpr uint64_t key = 1;
    EXPECT_CALL(tssm_, GetStatus(_)).Times(1);
    const std::shared_ptr<SoftwarePackageData> value = CreateSoftwarePackageData(tssm_, 3);
    data_.AddItem(key, value);

    data_.DeleteItem(key + 1);

    const auto item = data_.GetItem(key);

    EXPECT_TRUE(item);
}

TEST_F(TransferIdToSoftwarePackageFactoryTestFixture, IterateItems)
{
    constexpr uint64_t key = 1;
    EXPECT_CALL(tssm_, GetStatus(_)).Times(1);
    const std::shared_ptr<SoftwarePackageData> value1 = CreateSoftwarePackageData(tssm_, 3);
    data_.AddItem(key, value1);

    constexpr uint64_t key2 = 1000;
    EXPECT_CALL(tssm2_, GetStatus(_)).Times(1);
    const std::shared_ptr<SoftwarePackageData> value2 = CreateSoftwarePackageData(tssm2_, 4);
    data_.AddItem(key2, value2);

    uint64_t sumKeys = 0;
    TransferIdType sumValues = 0;

    data_.IterateItems(
        [&sumKeys, &sumValues](const std::pair<std::uint64_t, std::shared_ptr<SoftwarePackageData> const&> in) {
            sumKeys += in.first;
            sumValues += in.second->GetID();
        });

    EXPECT_TRUE(sumKeys == key + key2);
    EXPECT_TRUE(sumValues == value1->GetID() + value2->GetID());
}

}  //  namespace libs
}  //  namespace ucm
}  //  namespace ara
