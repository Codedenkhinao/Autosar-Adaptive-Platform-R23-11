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

#include "ara/tsync/internal/specifier_mapping.h"
#include "ara/core/instance_specifier.h"
#include "ara/tsync/internal/posix_wrapper.h"
#include "ara/core/array.h"
#include "ara/core/abort.h"
#include <cstring>
#include <mutex>

namespace ara
{
namespace tsync
{
namespace internal
{

struct SpecifierMapping::DataSharedMemory
{
    static constexpr std::uint8_t kMaxSupportedClocks = 16;
    static constexpr std::uint8_t kMaxLocationLength = 128;

    using specifier_type = ara::core::Array<ara::core::Array<char, kMaxLocationLength>, 16>;

    specifier_type specifiers_;
    sem_t sem_;

    void InitSharedMemory();
    void lock();
    void unlock();
};

void SpecifierMapping::DataSharedMemory::InitSharedMemory()
{
    if (posixwrapper::sem_init(&sem_, 1, 0) == -1) {
        ara::core::Abort("Could not initialize semaphore! " + *(std::strerror(posixwrapper::geterrno())));
    }
}

void SpecifierMapping::DataSharedMemory::lock()
{
    if (posixwrapper::sem_wait(&sem_) == -1) {
        ara::core::Abort("sem_wait failed" + *(std::strerror(posixwrapper::geterrno())));
    }
}

void SpecifierMapping::DataSharedMemory::unlock()
{
    if (posixwrapper::sem_post(&sem_) == -1) {
        ara::core::Abort("sem_post failed" + *(std::strerror(posixwrapper::geterrno())));
    }
}

SpecifierMapping::SpecifierMapping(const ara::core::InstanceSpecifier& specifier)
{
    if (clockData_->specifiers_.size() > DataSharedMemory::kMaxSupportedClocks) {
        ara::core::Abort("Amount of clocks exceeds the maximum!");
    }

    ara::core::String path("/tsync_mapping");
    OpenSharedMemory(path, O_CREAT | O_RDWR, S_IWUSR | S_IRUSR | S_IROTH);
    AllocateSharedMemory(path);
    MapSharedMemory(path, PROT_WRITE | PROT_READ);
    clockData_->InitSharedMemory();

    if (specifier.ToString().length() >= DataSharedMemory::kMaxLocationLength) {
        ara::core::Abort("Location exceeds the maximum length!");
    }

    // add specifier to the mappings
    static std::uint8_t specifierIndex = 0;
    std::copy(
        specifier.ToString().begin(), specifier.ToString().end(), clockData_->specifiers_[specifierIndex].begin());
    clockData_->specifiers_[specifierIndex][specifier.ToString().length()] = '\0';
    ++specifierIndex;

    clockData_->unlock();
}

ara::core::String SpecifierMapping::GetLocation(const ara::core::InstanceSpecifier& instanceSpecifier)
{
    ara::core::String path("/tsync_mapping");
    OpenSharedMemory(path, O_RDWR, S_IWUSR | S_IRUSR | S_IROTH);
    MapSharedMemory(path, PROT_WRITE | PROT_READ);
    std::lock_guard<SpecifierMapping::DataSharedMemory> lock(*clockData_);

    // read specifier
    for (auto specifierIndex = 0; specifierIndex < SpecifierMapping::DataSharedMemory::kMaxSupportedClocks;
         ++specifierIndex) {
        ara::core::InstanceSpecifier specifier(clockData_->specifiers_[specifierIndex].begin());
        if (specifier == instanceSpecifier) {
            return ara::core::String(
                clockData_->specifiers_[specifierIndex].end() - DataSharedMemory::kMaxLocationLength);
        }
    }
    return ara::core::String("");
}

void SpecifierMapping::OpenSharedMemory(ara::core::StringView path, std::uint32_t fileFlags, std::uint32_t accessFlags)
{
    ara::core::String p(path);
    fd_ = posixwrapper::shm_open(p.c_str(), fileFlags, accessFlags);
    if (fd_ == -1) {
        ara::core::String errorMessage
            = "Could not open " + p + " " + std::string(std::strerror(posixwrapper::geterrno()));
        ara::core::Abort(errorMessage.c_str());
    }
}

void SpecifierMapping::AllocateSharedMemory(ara::core::StringView path)
{
    // obtain stats of the shared memory
    struct stat statbuf;
    if (posixwrapper::fstat(fd_, &statbuf) == -1) {
        ara::core::String errorMessage
            = "Could not get file stats for " + ara::core::String(path) + " " + std::strerror(posixwrapper::geterrno());
        ara::core::Abort(errorMessage.c_str());
    }
    // check, if there is enough memory allocated to store a DataSharedMemory object.
    if (static_cast<std::size_t>(statbuf.st_size) < sizeof(SpecifierMapping::DataSharedMemory)) {
        if (posixwrapper::posix_fallocate(
                fd_, statbuf.st_size, sizeof(SpecifierMapping::DataSharedMemory) - statbuf.st_size)
            == -1) {
            ara::core::String errorMessage = "Could not allocate memory at " + ara::core::String(path) + " "
                + std::strerror(posixwrapper::geterrno());
            ara::core::Abort(errorMessage.c_str());
        }
    }
}

void SpecifierMapping::MapSharedMemory(ara::core::StringView identifier, std::uint32_t accessFlags)
{
    clockData_
        = std::unique_ptr<SpecifierMapping::DataSharedMemory, std::function<void(SpecifierMapping::DataSharedMemory*)>>(
            static_cast<SpecifierMapping::DataSharedMemory*>(posixwrapper::mmap(
                nullptr, sizeof(SpecifierMapping::DataSharedMemory), accessFlags, MAP_SHARED, fd_, 0)),
            [](SpecifierMapping::DataSharedMemory* ptr) {
                if (ptr != MAP_FAILED && ptr != nullptr) {
                    posixwrapper::munmap(ptr, sizeof(SpecifierMapping::DataSharedMemory));
                }
            });
    if (clockData_.get() == MAP_FAILED) {
        clockData_ = nullptr;
        ara::core::String errorMessage
            = "Mapping failed /" + ara::core::String(identifier) + " " + std::strerror(posixwrapper::geterrno());
        ara::core::Abort(errorMessage.c_str());
    }
}

}  // namespace internal
}  // namespace tsync
}  // namespace ara
