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

#ifndef ARA_PER_TEST_FILE_HELPER_H_
#define ARA_PER_TEST_FILE_HELPER_H_

#include "ara/core/string.h"
#include "ara/core/vector.h"
#include "ara/core/instance_specifier.h"

namespace ara
{
namespace per
{

/// @brief Helper for handling files in the tests
class FileHelper
{
public:
    static void CreateFile(ara::core::String const& filename);
    static void DeleteFile(ara::core::String const& filename);

    static void WriteToFile(ara::core::String const& filename, ara::core::String const& content);
    static ara::core::String ReadFromFile(ara::core::String const& filename);
    static void CorruptFile(ara::core::String const& filename);

    static std::uint64_t FileSize(ara::core::String const& filename);

    static void CreateFolder(ara::core::String const& folder);
    static void DeleteFolder(ara::core::String const& folder);

    static bool PathExists(ara::core::String const& path);
    static bool IsPathAbsolute(ara::core::String const& path);
    static ara::core::String MakePathAbsolute(ara::core::String const& path);
    static ara::core::Vector<ara::core::String> GetRedundantPaths(std::size_t count, ara::core::String fullFilePath);
};

class ScopedFile
{
public:
    explicit ScopedFile(ara::core::String const& filename);

    ScopedFile(ScopedFile const&) = delete;
    ScopedFile(ScopedFile&&) = delete;
    ScopedFile& operator=(ScopedFile const&) = delete;
    ScopedFile& operator=(ScopedFile&&) = delete;

    ~ScopedFile();

private:
    ara::core::String filename_;
};

class ScopedFolder
{
public:
    explicit ScopedFolder(ara::core::String const& folder);

    ScopedFolder(ScopedFolder const&) = delete;
    ScopedFolder(ScopedFolder&&) = delete;
    ScopedFolder& operator=(ScopedFolder const&) = delete;
    ScopedFolder& operator=(ScopedFolder&&) = delete;

    ~ScopedFolder();

private:
    ara::core::String folder_;
};

class ScopedFileLock
{
public:
    explicit ScopedFileLock(ara::core::String const& filename);

    ScopedFileLock(ScopedFileLock const&) = delete;
    ScopedFileLock(ScopedFileLock&&) = default;
    ScopedFileLock& operator=(ScopedFileLock const&) = delete;
    ScopedFileLock& operator=(ScopedFileLock&&) = default;

    ~ScopedFileLock();

private:
    ara::core::String filename_;
};

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_TEST_FILE_HELPER_H_
