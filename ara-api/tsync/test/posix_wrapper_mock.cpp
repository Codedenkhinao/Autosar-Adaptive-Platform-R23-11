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

#include "posix_wrapper_mock.h"
#include <functional>

namespace ara
{
namespace tsync
{
namespace internal
{
namespace posixwrapper
{

namespace
{
std::function<int(int)> close_callback;
std::function<int()> geterrno_callback;
std::function<int(const char*, int, mode_t)> shm_open_callback;
std::function<int(const char*)> shm_unlink_callback;
std::function<int(int, off_t, off_t)> posix_fallocate_callback;
std::function<void*(void*, size_t, int, int, int, off_t)> mmap_callback;
std::function<int(void*, size_t)> munmap_callback;
std::function<int(sem_t* sem, int pshared, unsigned int value)> sem_init_callback;
std::function<int(sem_t* sem)> sem_post_callback;
std::function<int(sem_t* sem)> sem_wait_callback;
std::function<int(int fd, struct stat* buf)> fstat_callback;
} /* namespace */

PosixWrapperMock::PosixWrapperMock()
{
    close_callback = [this](int fd) { return this->close(fd); };
    geterrno_callback = [this]() { return this->geterrno(); };
    shm_open_callback
        = [this](const char* pathname, int oflag, mode_t mode) { return this->shm_open(pathname, oflag, mode); };
    shm_unlink_callback = [this](const char* pathname) { return this->shm_unlink(pathname); };
    posix_fallocate_callback
        = [this](int fd, off_t offset, off_t len) { return this->posix_fallocate(fd, offset, len); };
    mmap_callback = [this](void* addr, size_t length, int prot, int flags, int fd, off_t offset) {
        return this->mmap(addr, length, prot, flags, fd, offset);
    };
    munmap_callback = [this](void* addr, size_t length) { return this->munmap(addr, length); };
    sem_init_callback
        = [this](sem_t* sem, int pshared, unsigned int value) { return this->sem_init(sem, pshared, value); };
    sem_post_callback = [this](sem_t* sem) { return this->sem_post(sem); };
    sem_wait_callback = [this](sem_t* sem) { return this->sem_wait(sem); };
    fstat_callback = [this](int fd, struct stat* buf) { return this->fstat(fd, buf); };
}

int close(int fd)
{
    return close_callback(fd);
}

int geterrno()
{
    return geterrno_callback();
}

void* mmap(void* addr, size_t length, int prot, int flags, int fd, off_t offset)
{
    return mmap_callback(addr, length, prot, flags, fd, offset);
}

int munmap(void* addr, size_t length)
{
    return munmap_callback(addr, length);
}

int shm_open(const char* pathname, int oflag, mode_t mode)
{
    return shm_open_callback(pathname, oflag, mode);
}

int shm_unlink(const char* pathname)
{
    return shm_unlink_callback(pathname);
}

int posix_fallocate(int fd, off_t offset, off_t len)
{
    return posix_fallocate_callback(fd, offset, len);
}

int sem_init(sem_t* sem, int pshared, unsigned int value)
{
    return sem_init_callback(sem, pshared, value);
}

int sem_post(sem_t* sem)
{
    return sem_post_callback(sem);
}

int sem_wait(sem_t* sem)
{
    return sem_wait_callback(sem);
}

int fstat(int fd, struct stat* buf)
{
    return fstat_callback(fd, buf);
}

}  // namespace posixwrapper
}  // namespace internal
}  // namespace tsync
}  // namespace ara
