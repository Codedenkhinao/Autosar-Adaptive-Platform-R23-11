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

#include "ara/tsync/internal/posix_wrapper.h"

namespace ara
{
namespace tsync
{
namespace internal
{
namespace posixwrapper
{

int close(int fd)
{
    return ::close(fd);
}

int geterrno()
{
    return errno;
}

int shm_open(const char* pathname, int oflag, mode_t mode)
{
    return ::shm_open(pathname, oflag, mode);
}

int munmap(void* addr, size_t length)
{
    return ::munmap(addr, length);
}

int shm_unlink(const char* pathname)
{
    return ::shm_unlink(pathname);
}

int posix_fallocate(int fd, off_t offset, off_t len)
{
    return ::posix_fallocate(fd, offset, len);
}

void* mmap(void* addr, size_t length, int prot, int flags, int fd, off_t offset)
{
    return ::mmap(addr, length, prot, flags, fd, offset);
}

int sem_init(sem_t* sem, int pshared, unsigned int value)
{
    return ::sem_init(sem, pshared, value);
}

int sem_post(sem_t* sem)
{
    return ::sem_post(sem);
}

int sem_wait(sem_t* sem)
{
    return ::sem_wait(sem);
}

int fstat(int fd, struct stat* buf)
{
    return ::fstat(fd, buf);
}

}  // namespace posixwrapper
}  // namespace internal
}  // namespace tsync
}  // namespace ara
