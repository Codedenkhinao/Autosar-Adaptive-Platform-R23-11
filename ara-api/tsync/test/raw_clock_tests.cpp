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

#include "ara/tsync/internal/raw_clock.h"
#include "ara/tsync/synchronized_time_base_status.h"
#include "posix_wrapper_mock.h"

#include <chrono>
#include <cstdlib>
#include <memory>

using ::testing::DoAll;
using ::testing::Invoke;
using ::testing::Return;
using ::testing::_;

namespace ara
{
namespace tsync
{
namespace internal
{

struct RawClockTest : public ::testing::Test
{
    struct RawClockHelper : public RawClock
    {
        using DataSharedMemory = RawClock::DataSharedMemory;
        static constexpr size_t requiredMemorySize_ = sizeof(RawClockData) + sizeof(sem_t);
        void SetFD(int fd)
        {
            fd_ = fd;
        }
        void SetClockDataToNullptr()
        {
            clockData_ = nullptr;
        }
        void SetClockData(void* address)
        {
            clockData_ = std::unique_ptr<RawClock::DataSharedMemory, std::function<void(RawClock::DataSharedMemory*)>>(
                static_cast<RawClock::DataSharedMemory*>(address), [this](RawClock::DataSharedMemory*) {});
        }
        void ResetSharedMemoryMapping(ara::core::StringView identifier)
        {
            RawClock::ResetSharedMemoryMapping(identifier);
        }
        void OpenSharedMemory(ara::core::StringView path, uint32_t fileFlags, uint32_t accessFlags)
        {
            RawClock::OpenSharedMemory(path, fileFlags, accessFlags);
        }
        void AllocateSharedMemory(ara::core::StringView path)
        {
            RawClock::AllocateSharedMemory(path);
        }
        void MapSharedMemory(ara::core::StringView identifier, uint32_t accessFlags)
        {
            RawClock::MapSharedMemory(identifier, accessFlags);
        }
    };

    posixwrapper::PosixWrapperMock posixWrapperMock{};
    RawClockHelper rawClock_;
    ara::core::String resourceLocation_;
    void* shm_{nullptr};
    static constexpr int fd = 3;

    RawClockTest()
        : shm_(std::malloc(RawClockHelper::requiredMemorySize_))
    { }

    ~RawClockTest()
    {
        if (shm_) {
            std::free(shm_);
        }
    }
};

TEST_F(RawClockTest, ConfigureReadOnlySuccess)
{
    resourceLocation_ = "/some_ID";
    EXPECT_CALL(posixWrapperMock, shm_open(_, O_RDWR, S_IWUSR | S_IRUSR | S_IROTH))
        .WillOnce(DoAll(Invoke([](const char* pathname, int /*oflag*/, mode_t /*mode*/) {
            EXPECT_STREQ(pathname, ara::core::String("/some_ID").c_str());
        }),
            Return(fd)));
    EXPECT_CALL(
        posixWrapperMock, mmap(nullptr, RawClockHelper::requiredMemorySize_, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0))
        .WillOnce(Return(shm_));
    EXPECT_CALL(posixWrapperMock, munmap(shm_, RawClockHelper::requiredMemorySize_));
    EXPECT_TRUE(rawClock_.ConfigureReadOnly(resourceLocation_));
}

TEST_F(RawClockTest, ConfigureReadWriteSuccess)
{
    resourceLocation_ = "/some_ID";
    EXPECT_CALL(posixWrapperMock, shm_open(_, O_RDWR | O_CREAT, S_IWUSR | S_IRUSR | S_IROTH))
        .WillOnce(DoAll(Invoke([](const char* pathname, int /*oflag*/, mode_t /*mode*/) {
            EXPECT_STREQ(pathname, ara::core::String("/some_ID").c_str());
        }),
            Return(fd)));
    EXPECT_CALL(posixWrapperMock, fstat(fd, _))
        .WillOnce(
            DoAll(Invoke([](int /*fd*/, struct stat* buf) { buf->st_size = RawClockHelper::requiredMemorySize_; }),
                Return(0)));
    EXPECT_CALL(
        posixWrapperMock, mmap(nullptr, RawClockHelper::requiredMemorySize_, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0))
        .WillOnce(Return(shm_));
    EXPECT_CALL(posixWrapperMock, sem_init(_, 1, 0)).WillOnce(Return(0));
    EXPECT_CALL(posixWrapperMock, sem_post(_)).WillOnce(Return(0));
    EXPECT_CALL(posixWrapperMock, munmap(shm_, RawClockHelper::requiredMemorySize_));
    EXPECT_TRUE(rawClock_.ConfigureReadWrite(resourceLocation_));
}

TEST_F(RawClockTest, ResetSharedMemoryMappingSuccess)
{
    rawClock_.SetFD(fd);
    rawClock_.SetClockData(shm_);
    EXPECT_CALL(posixWrapperMock, close(fd)).WillOnce(Return(0));
    EXPECT_CALL(posixWrapperMock, munmap(shm_, RawClockHelper::requiredMemorySize_)).WillOnce(Return(0));
    EXPECT_NO_THROW(rawClock_.ResetSharedMemoryMapping("some_ID"));
}

TEST_F(RawClockTest, ResetSharedMemoryMappingFailedClose)
{
    rawClock_.SetFD(fd);
    EXPECT_CALL(posixWrapperMock, close(fd)).WillOnce(Return(-1));
    EXPECT_THROW(rawClock_.ResetSharedMemoryMapping("some_ID"), std::runtime_error);
}

TEST_F(RawClockTest, ResetSharedMemoryMappingFailedMUnmap)
{
    rawClock_.SetClockData(&shm_);
    EXPECT_CALL(posixWrapperMock, munmap(&shm_, RawClockHelper::requiredMemorySize_)).WillOnce(Return(-1));
    EXPECT_THROW(rawClock_.ResetSharedMemoryMapping("some_ID"), std::runtime_error);
}

TEST_F(RawClockTest, WriteDataNullptr)
{
    RawClockData rcdWrite;
    EXPECT_THROW(rawClock_.WriteData(rcdWrite), std::runtime_error);
}

TEST_F(RawClockTest, ReadDataNullptr)
{
    EXPECT_THROW(rawClock_.ReadData(), std::runtime_error);
}

TEST_F(RawClockTest, readWriteData)
{
    EXPECT_CALL(posixWrapperMock, sem_wait(_)).Times(2).WillOnce(Return(0)).WillOnce(Return(0));
    EXPECT_CALL(posixWrapperMock, sem_post(_)).Times(2).WillOnce(Return(0)).WillOnce(Return(0));

    // fill the input
    RawClockData rcdWrite;
    rcdWrite.SetLatestClockValue(1, 2);
    rcdWrite.SetUpdateCounter(3);
    rcdWrite.SetSyncStatusFlag(static_cast<std::uint32_t>(SynchronizationStatus::kSynchronized));
    rawClock_.SetClockData(shm_);

    // write the data
    rawClock_.WriteData(rcdWrite);

    // read back the data
    auto rcdRead = rawClock_.ReadData();

    // check the data against input
    EXPECT_EQ(rcdRead.GetLatestClockUpdate(), 1);
    EXPECT_EQ(rcdRead.GetLatestClockValue(), 2);
    EXPECT_EQ(rcdRead.GetUpdateCounter(), 3);
    EXPECT_EQ(rcdRead.GetSyncStatusFlag(), static_cast<std::uint32_t>(SynchronizationStatus::kSynchronized));
}

TEST_F(RawClockTest, OpenSharedMemoryFailed)
{
    EXPECT_CALL(posixWrapperMock, shm_open(_, O_RDONLY, S_IRUSR)).WillOnce(Return(-1));
    EXPECT_CALL(posixWrapperMock, geterrno()).WillOnce(Return(EINVAL));
    EXPECT_THROW(rawClock_.OpenSharedMemory("/some_path", O_RDONLY, S_IRUSR), std::runtime_error);
}

TEST_F(RawClockTest, AllocateSharedMemoryFailedStat)
{
    rawClock_.SetFD(fd);
    EXPECT_CALL(posixWrapperMock, fstat(fd, _)).WillOnce(Return(-1));
    EXPECT_CALL(posixWrapperMock, geterrno()).WillOnce(Return(ENOENT));
    EXPECT_THROW(rawClock_.AllocateSharedMemory("/some_path"), std::runtime_error);
}

TEST_F(RawClockTest, allocateSharedMemoryFailedFAllocate)
{
    rawClock_.SetFD(fd);
    off_t file_size = 1;
    EXPECT_CALL(posixWrapperMock, fstat(fd, _))
        .WillOnce(DoAll(Invoke([file_size](int /* fd */, struct stat* buf) { buf->st_size = file_size; }), Return(0)));
    EXPECT_CALL(posixWrapperMock, geterrno()).WillOnce(Return(ENOENT));
    EXPECT_CALL(posixWrapperMock, posix_fallocate(fd, file_size, RawClockHelper::requiredMemorySize_ - file_size))
        .WillOnce(Return(-1));
    EXPECT_THROW(rawClock_.AllocateSharedMemory("/some_path"), std::runtime_error);
}

TEST_F(RawClockTest, MapSharedMemoryFailedMMap)
{
    rawClock_.SetFD(fd);
    EXPECT_CALL(
        posixWrapperMock, mmap(nullptr, RawClockHelper::requiredMemorySize_, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0))
        .WillOnce(Return(MAP_FAILED));
    EXPECT_CALL(posixWrapperMock, geterrno()).WillOnce(Return(EACCES));
    EXPECT_THROW(rawClock_.MapSharedMemory("/some_path", PROT_READ | PROT_WRITE), std::runtime_error);
}

}  // namespace internal
}  // namespace tsync
}  // namespace ara
