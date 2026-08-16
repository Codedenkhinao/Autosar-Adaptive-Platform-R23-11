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

#include "ara/tsync/internal/raw_clock.h"
#include "ara/tsync/internal/posix_wrapper.h"
#include <cstring>
#include <mutex>

namespace ara
{
namespace tsync
{
namespace internal
{

struct RawClock::DataSharedMemory
{
    RawClockData data_;
    sem_t sem_;
    void InitSharedMemory();
    void lock();
    void unlock();
};

void RawClock::DataSharedMemory::InitSharedMemory()
{
    if (posixwrapper::sem_init(&sem_, 1, 0) == -1) {
        throw std::runtime_error(
            "Could not initialize semaphore! " + std::string(std::strerror(posixwrapper::geterrno())));
    }
    data_.SetLatestClockValue(0, 0);
    data_.SetUpdateCounter(0);
    data_.SetSyncStatusFlag(0);
    unlock();
}

void RawClock::DataSharedMemory::lock()
{
    if (posixwrapper::sem_wait(&sem_) == -1) {
        throw std::runtime_error("sem_wait failed" + std::string(strerror(posixwrapper::geterrno())));
    }
}

void RawClock::DataSharedMemory::unlock()
{
    if (posixwrapper::sem_post(&sem_) == -1) {
        throw std::runtime_error("sem_post failed" + std::string(strerror(posixwrapper::geterrno())));
    }
}

void RawClock::ResetSharedMemoryMapping(ara::core::StringView identifier)
{
    // close fd first before reconfiguring the clock, because new config might point to a different location
    if (fd_ != -1) {
        if (posixwrapper::close(fd_) == -1) {
            ara::core::String errorMessage = "Could not close file descriptor of " + ara::core::String(identifier);
            throw std::runtime_error(errorMessage.c_str());
        }
        fd_ = -1;
    }
    // unmap shared memory, because new config might be different
    if (clockData_ != nullptr) {
        if (posixwrapper::munmap(clockData_.get(), sizeof(RawClock::DataSharedMemory)) == -1) {
            ara::core::String errorMessage = "Could not unmap memory of " + ara::core::String(identifier);
            throw std::runtime_error(errorMessage.c_str());
        }
        clockData_ = nullptr;
    }
}

RawClockData RawClock::ReadData()
{
    RawClockData retVal;
    if (clockData_) {
        std::lock_guard<DataSharedMemory> lock(*clockData_);
        retVal.SetLatestClockValue(clockData_->data_.GetLatestClockUpdate(), clockData_->data_.GetLatestClockValue());
        retVal.SetSyncStatusFlag(clockData_->data_.GetSyncStatusFlag());
        retVal.SetUpdateCounter(clockData_->data_.GetUpdateCounter());
    } else {
        throw std::runtime_error("Clock is not configured!");
    }
    return retVal;
}

void RawClock::WriteData(RawClockData const& data)
{
    if (clockData_) {
        std::lock_guard<DataSharedMemory> lock(*clockData_);
        clockData_->data_.SetLatestClockValue(data.GetLatestClockUpdate(), data.GetLatestClockValue());
        clockData_->data_.SetSyncStatusFlag(data.GetSyncStatusFlag());
        clockData_->data_.SetUpdateCounter(data.GetUpdateCounter());
    } else {
        throw std::runtime_error("Clock is not configured!");
    }
}

void RawClock::OpenSharedMemory(ara::core::StringView path, std::uint32_t fileFlags, std::uint32_t accessFlags)
{
    fd_ = posixwrapper::shm_open(ara::core::String(path).c_str(), fileFlags, accessFlags);
    if (fd_ == -1) {
        ara::core::String errorMessage
            = "Could not open " + ara::core::String(path) + " " + std::strerror(posixwrapper::geterrno());
        throw std::runtime_error(errorMessage.c_str());
    }
}

void RawClock::AllocateSharedMemory(ara::core::StringView path)
{
    // obtain stats of the shared memory
    struct stat statbuf;
    if (posixwrapper::fstat(fd_, &statbuf) == -1) {
        ara::core::String errorMessage
            = "Could not get file stats " + ara::core::String(path) + " " + std::strerror(posixwrapper::geterrno());
        throw std::runtime_error(errorMessage.c_str());
    }
    // check, if there is enough memory allocated to store a ClockDataMemory object.
    if (static_cast<std::size_t>(statbuf.st_size) < sizeof(RawClock::DataSharedMemory)) {
        if (posixwrapper::posix_fallocate(fd_, statbuf.st_size, sizeof(RawClock::DataSharedMemory) - statbuf.st_size)
            == -1) {
            ara::core::String errorMessage = "Could not allocate memory " + ara::core::String(path) + " "
                + std::strerror(posixwrapper::geterrno());
            throw std::runtime_error(errorMessage.c_str());
        }
    }
}

void RawClock::MapSharedMemory(ara::core::StringView identifier, std::uint32_t accessFlags)
{
    clockData_ = std::unique_ptr<RawClock::DataSharedMemory, std::function<void(RawClock::DataSharedMemory*)>>(
        static_cast<RawClock::DataSharedMemory*>(
            posixwrapper::mmap(nullptr, sizeof(RawClock::DataSharedMemory), accessFlags, MAP_SHARED, fd_, 0)),
        [](RawClock::DataSharedMemory* ptr) {
            if (ptr != MAP_FAILED && ptr != nullptr) {
                posixwrapper::munmap(ptr, sizeof(RawClock::DataSharedMemory));
            }
        });
    if (clockData_.get() == MAP_FAILED) {
        clockData_ = nullptr;
        ara::core::String errorMessage
            = "Mapping failed /" + ara::core::String(identifier) + " " + std::strerror(posixwrapper::geterrno());
        throw std::runtime_error(errorMessage.c_str());
    }
}

bool RawClock::ConfigureReadWrite(ara::core::StringView instanceSpecifier)
{
    ResetSharedMemoryMapping(instanceSpecifier);
    OpenSharedMemory(instanceSpecifier, O_CREAT | O_RDWR, S_IWUSR | S_IRUSR | S_IROTH);
    AllocateSharedMemory(instanceSpecifier);
    MapSharedMemory(instanceSpecifier, PROT_WRITE | PROT_READ);
    clockData_->InitSharedMemory();
    return true;
}

bool RawClock::ConfigureReadOnly(ara::core::StringView instanceSpecifier)
{
    ResetSharedMemoryMapping(instanceSpecifier);
    OpenSharedMemory(instanceSpecifier, O_RDWR, S_IWUSR | S_IRUSR | S_IROTH);
    MapSharedMemory(instanceSpecifier, PROT_READ | PROT_WRITE);
    return true;
}

}  // namespace internal
}  // namespace tsync
}  // namespace ara
