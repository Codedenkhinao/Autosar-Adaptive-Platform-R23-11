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

#include "ara/exec/internal/filesys_init.h"
#include "ara/exec/internal/logger.h"

#include <cstring>
#include <sys/stat.h>
#include <unistd.h>

namespace ara
{
namespace exec
{
namespace internal
{

namespace
{
ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger = ara::log::CreateLogger("FSI", "FileSys Init", ara::exec::internal::kLogLevel);
    return logger;
}
}  // namespace

int FilesysInit::libmountErrCb(struct libmnt_table*, const char* filename, int line)
{
    if (filename) {
        GetLogger().LogWarn() << filename << "parse error: ignore entry at line:" << line;
    }
    return 0;
}

FilesysInit::FilesysInit() noexcept
    : mountCtx_(mnt_new_context(), mnt_free_context)
{ }

FilesysInit::~FilesysInit() noexcept
{ }

void FilesysInit::Initialize()
{
    mnt_init_debug(0);

    if (!mountCtx_) {
        GetLogger().LogError() << "Failed to initialize libmount.";
        return;
    }

    // Register C callback error handler for fstab parser
    mnt_context_set_tables_errcb(mountCtx_.get(), &FilesysInit::libmountErrCb);
}

void FilesysInit::MountSysDirs()
{
    LibmountIterType itr(mnt_new_iter(MNT_ITER_FORWARD), mnt_free_iter);
    if (!itr) {
        GetLogger().LogError() << "Failed to initialize libmount iterator.";
        return;
    }

    int mntrc, ignored;
    struct libmnt_fs* fs;

    while (LibmountNextMount(itr, fs, mntrc, ignored) == 0) {
        const char* tgt = mnt_fs_get_target(fs);

        if (tgt == nullptr) {
            continue;
        }

        if (ignored) {
            GetLogger().LogInfo() << tgt << ((ignored == 1) ? "ignored" : "already mounted");
        } else if (mnt_context_get_status(mountCtx_.get()) && IsMountExitSuccess(mntrc)) {
            GetLogger().LogInfo() << tgt << "successfully mounted";
        }
    }
}

int FilesysInit::LibmountNextMount(LibmountIterType const& libmntItr, struct libmnt_fs*& fs, int& mntrc, int& ignored)
{
    ignored = 0;
    mntrc = 0;

    struct libmnt_context* ctx = mountCtx_.get();

    mnt_reset_context(ctx);

    struct libmnt_table* fstab;
    int rc = mnt_context_get_fstab(ctx, &fstab);
    if (rc) {
        return rc;
    }

    rc = mnt_table_next_fs(fstab, libmntItr.get(), &fs);
    if (rc != 0) {
        // no more entries (or error)
        return rc;
    }

    const char* opt = mnt_fs_get_user_options(fs);
    const char* tgt = mnt_fs_get_target(fs);

    //  ignore swap
    if (mnt_fs_is_swaparea(fs) ||
        // ignore root filesystem
        (tgt && (std::strcmp(tgt, "/") == 0 || std::strcmp(tgt, "root") == 0)) ||
        // ignore noauto filesystems
        (opt && mnt_optstr_get_option(opt, "noauto", NULL, NULL) == 0)) {
        ignored = 1;
        return 0;
    }

    // Ignore already mounted filesystems.
    // Except mount information cannot be fetched because /proc is not mounted
    int mounted = 0;
    rc = mnt_context_is_fs_mounted(ctx, fs, &mounted);
    if (rc && (rc != -ENOENT)) {
        return rc;
    }

    if (mounted) {
        ignored = 2;
        return 0;
    }

    // Try to create mount point directory.
    // Instead of checking for existence first, just call mkdir and ignore
    // any error. Only log the (more uncommon) case of success, i.e. when
    // the mount point still needs creation.
    if (tgt != nullptr) {
        rc = mkdir(tgt, S_IRWXU | S_IRWXG | S_IRWXO);
        if (rc == 0) {
            GetLogger().LogInfo() << tgt << "mount point did not exist, created it";
        }
    }

    // do the mount
    rc = mnt_context_set_fs(ctx, fs);
    if (!rc) {
        rc = mnt_context_mount(ctx);
        mntrc = rc;
    }

    return 0;
}

bool FilesysInit::IsMountExitSuccess(const int& rc)
{
    struct libmnt_context* ctx = mountCtx_.get();
    if (rc == 0 && mnt_context_get_status(ctx) == 1) {
        // libmount success && syscall success
        return true;
    }

    const char* tgt = mnt_context_get_target(ctx);
    const char* src = mnt_context_get_source(ctx);

    const std::string tgtString = (tgt == nullptr) ? "" : tgt;
    const std::string srcString = (src == nullptr) ? "" : src;

    unsigned long uflags = 0;
    mnt_context_get_user_mflags(ctx, &uflags);
    int syserr = mnt_context_get_syscall_errno(ctx);

    // libmount errors (extra library checks)
    if (!syserr) {
        switch (rc) {
        case -EPERM:
            GetLogger().LogError() << "libmount error: only root can mount" << srcString << "on" << tgtString;
            return false;
        case -EBUSY:
            GetLogger().LogError() << "libmount error:" << srcString << "is already mounted";
            return false;
        case -MNT_ERR_NOFSTAB:
            if (mnt_context_is_swapmatch(ctx)) {
                GetLogger().LogError() << "libmount error: can't find" << (src ? src : tgtString) << "in"
                                       << mnt_get_fstab_path();
                return false;
            }
            // source/target explicitly defined
            if (tgt) {
                GetLogger().LogError() << "libmount error: can't find mountpoint" << tgt << "in"
                                       << mnt_get_fstab_path();
            } else {
                GetLogger().LogError() << "libmount error: can't find mount source" << srcString << "in"
                                       << mnt_get_fstab_path();
            }
            return false;
        case -MNT_ERR_NOSOURCE:
            if (uflags & MNT_MS_NOFAIL) {
                return false;
            }
            if (src) {
                GetLogger().LogError() << "libmount error: can't find" << src;
            } else {
                GetLogger().LogError() << "libmount error: mount source not defined";
            }
            return false;
        case -MNT_ERR_MOUNTOPT:
            GetLogger().LogError() << "libmount error: mount source not defined";
            return false;
        case -MNT_ERR_LOOPDEV:
            GetLogger().LogError() << "libmount error: failed to setup loop device" << srcString;
            return false;
        default:
            GetLogger().LogError() << "libmount error:" << tgtString << "mount failed, unknown reason";
            return false;
        }
    } else {
        // mount(2) syscall success, but something else failed (probably error in mtab processing)
        if (rc < 0) {
            GetLogger().LogError() << "mount(2) syscall success, but something else failed" << srcString;
        }
        return false;
    }

    struct stat st;
    unsigned long mflags = 0;
    mnt_context_get_mflags(ctx, &mflags);

    // mount(2) errors (extra syscall checks)
    switch (syserr) {
    case EPERM:
        if (geteuid() == 0) {
            GetLogger().LogError() << "mount(2) error: permission denied";
        } else {
            GetLogger().LogError() << "mount(2) error: must be superuser to use mount";
        }
        break;
    case EBUSY: {
        struct libmnt_table* tb;

        if (mflags & MS_REMOUNT) {
            GetLogger().LogError() << "mount(2) error:" << tgtString << "is busy";
            break;
        }

        GetLogger().LogError() << "mount(2) error:" << srcString << "is already mounted or" << tgtString << "is busy";

        if (src && mnt_context_get_mtab(ctx, &tb) == 0) {
            LibmountIterType itr(mnt_new_iter(MNT_ITER_FORWARD), mnt_free_iter);
            if (!itr) {
                GetLogger().LogError() << "failed to initialize libmount iterator.";
            }

            struct libmnt_fs* fs;
            while (mnt_table_next_fs(tb, itr.get(), &fs) == 0) {
                const char *s = mnt_fs_get_srcpath(fs), *t = mnt_fs_get_target(fs);

                if (t && s && mnt_fs_streq_srcpath(fs, src)) {
                    GetLogger().LogError() << "mount(2) error:" << s << "is already mounted on" << t;
                }
            }
        }
    } break;
    case ENOENT:
        if (tgt && lstat(tgt, &st)) {
            GetLogger().LogError() << "mount(2) error: mount point" << tgt << "does not exist";
        } else if (tgt && stat(tgt, &st)) {
            GetLogger().LogError() << "mount(2) error: mount point" << tgt << "is a symbolic link to nowhere";
        } else if (src && stat(src, &st)) {
            if (uflags & MNT_MS_NOFAIL) {
                return true;
            }
            GetLogger().LogError() << "mount(2) error: special device" << src << "does not exist";
        } else {
            GetLogger().LogError() << "mount(2) error: code" << syserr;
        }
        break;
    case ENOTDIR:
        if (tgt && (stat(tgt, &st) || !S_ISDIR(st.st_mode))) {
            GetLogger().LogError() << "mount(2) error: mount point" << tgt << "is not a directory";
        } else if (src && stat(src, &st) && errno == ENOTDIR) {
            if (uflags & MNT_MS_NOFAIL) {
                return true;
            }
            GetLogger().LogError() << "mount(2) error: special device" << src
                                   << "does not exist (a path prefix is not a directory)";
        } else {
            GetLogger().LogError() << "mount(2) error: code" << syserr;
        }
        break;
    case EINVAL:
        if (mflags & MS_REMOUNT) {
            GetLogger().LogError() << "mount(2) error:" << tgtString << "not mounted or bad option";
        } else if (rc == -MNT_ERR_APPLYFLAGS) {
            GetLogger().LogError() << "mount(2) error:" << tgtString << "is not mountpoint or bad option";
        } else {
            GetLogger().LogError() << "mount(2) error: wrong fs type, bad option, bad superblock on " << srcString
                                   << "missing codepage or helper program, or other error";
        }
        break;
    case EMFILE:
        GetLogger().LogError() << "mount(2) error: mount table full";
        break;
    case EIO:
        GetLogger().LogError() << "mount(2) error:" << srcString << "can't read superblock";
        break;
    case ENODEV:
        if (mnt_context_get_fstype(ctx)) {
            GetLogger().LogError() << "mount(2) error: unknown filesystem type" << mnt_context_get_fstype(ctx);
        } else {
            GetLogger().LogError() << "mount(2) error: unknown filesystem type";
        }
        break;
    case ENOTBLK:
        if (uflags & MNT_MS_NOFAIL) {
            return true;
        }
        if (src && stat(src, &st)) {
            GetLogger().LogError() << "mount(2) error:" << src << "is not a block device, and stat(2) fails?";
        } else if (S_ISBLK(st.st_mode)) {
            GetLogger().LogError() << "mount(2) error: the kernel does not recognize" << srcString
                                   << "as a block device\n(maybe `modprobe driver'?)";
        } else if (S_ISREG(st.st_mode)) {
            GetLogger().LogError() << "mount(2) error:" << srcString << " is not a block device (maybe try `-o loop'?)";
        } else {
            GetLogger().LogError() << "mount(2) error:" << srcString << "is not a block device";
        }
        break;
    case ENXIO:
        if (uflags & MNT_MS_NOFAIL) {
            return true;
        }
        GetLogger().LogError() << "mount(2) error:" << srcString << "is not a valid block device";
        break;
    case EACCES:
    case EROFS:
        if (mflags & MS_RDONLY) {
            GetLogger().LogError() << "mount(2) error: cannot mount" << srcString << "read-only";
        } else if (mflags & MS_REMOUNT) {
            GetLogger().LogError() << "mount(2) error: cannot remount" << srcString
                                   << " read-write, is write-protected";
        } else if (mflags & MS_BIND) {
            GetLogger().LogError() << "mount(2) error: mount" << srcString << "on" << tgtString << "failed";
        }
        break;
    case ENOMEDIUM:
        GetLogger().LogError() << "mount(2) error: no medium found on" << srcString;
        break;

    default:
        GetLogger().LogError() << "mount(2) error: mount" << srcString << "on" << tgtString << "failed, unknown reason";
        break;
    }

    return false;
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
