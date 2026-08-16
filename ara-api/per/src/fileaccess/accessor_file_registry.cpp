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

#include "accessor_file_registry.h"

#include "ara/core/string.h"
#include "ara/core/string_view.h"

#include <mutex>
#include <set>

namespace
{

class FileNameRegistry
{
public:
    bool IsFileNameLocked(ara::core::StringView name) const noexcept
    {
        std::lock_guard<std::mutex> lock(m_);
        return 0 < names_.count(ara::core::String(name));
    }

    bool TryLockFileName(ara::core::StringView name) noexcept
    {
        std::lock_guard<std::mutex> lock(m_);

        ara::core::String const filename(name);
        if (!names_.count(filename)) {
            names_.insert(filename);
            return true;
        }

        return false;
    }

    void ReleaseFileName(ara::core::StringView name) noexcept
    {
        std::lock_guard<std::mutex> lock(m_);
        names_.erase(ara::core::String(name));
    }

private:
    mutable std::mutex m_;
    std::set<ara::core::String> names_;
};

FileNameRegistry g_usedFileNames;
}  // namespace

namespace ara
{
namespace per
{

bool IsFileNameLocked(ara::core::StringView name)
{
    return g_usedFileNames.IsFileNameLocked(name);
}

bool TryLockFileName(ara::core::StringView name)
{
    return g_usedFileNames.TryLockFileName(name);
}

void ReleaseFileName(ara::core::StringView name)
{
    return g_usedFileNames.ReleaseFileName(name);
}

}  // namespace per
}  // namespace ara
