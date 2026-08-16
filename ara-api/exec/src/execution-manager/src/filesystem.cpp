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

#include "ara/exec/internal/filesystem.h"
#include "ara/exec/internal/filesystem_exception.h"
#include "ara/exec/internal/logger.h"

#include <cstring>
#include <sys/stat.h>
#include <dirent.h>

namespace ara
{
namespace exec
{
namespace internal
{

const ara::core::String Filesystem::PATH_SEPARATOR("/");

namespace
{

/// @brief Finds both files or subdirectories at the given path.
///
/// @tparam DT A type of the searching node. Only DT_DIR and DT_REG are valid values.
/// @param dirPath  A path to a directory where to search for both files or subdirectories.
/// @returns A vector of strings containing the file/sub-directory names.
/// @throws FilesystemException in case of error.
/// @note This call wrappes the opendir and readdir system calls.
template <unsigned char DT>
ara::core::Vector<ara::core::String> Find(const ara::core::String& dirPath);

/// @brief Checks if the passed dir entry has the specified type.
///
/// @tparam DT A type of the searching node. Only DT_DIR and DT_REG are valid values.
/// @param dirEntry A pointer to struct dirent of a node which should be checked for the specified type.
/// @param dirBase  A base path to the checking node.
/// @returns True is the passed dir entry has the specified type, false otherwise.
/// @throws FilesystemException in case of error.
template <unsigned char DT>
bool IsSameType(const dirent* dirEntry, const ara::core::String& dirBase);

/// @brief Checks if current or parent directory.
///
/// @param nodeName A name of a node.
/// @returns True if any of those directory, false otherwise.
bool IsCurrentOrParentDir(const ara::core::String& nodeName);

/// @brief Eliminate characters from the left and right end of a string.
///
/// Trims all characters occuring in charsToTrim from the left and right end of text. text is modified.
///
/// More formally: At either end of text the longest substring consisting only of characters listed in charsToTrim is
/// removed.
///
/// @param[inout] text The string to be trimmed
/// @param[in] charsToTrim the character to remove.
void trim(ara::core::String& text, const ara::core::String& charsToTrim);

ara::log::Logger& GetLogger() noexcept
{
    static ara::log::Logger& logger = ara::log::CreateLogger("EMFS", "EM Filesytem", ara::exec::internal::kLogLevel);
    return logger;
}

}  // namespace

ara::core::Vector<ara::core::String> Filesystem::GetSubdirectories(const ara::core::String& path)
{
    return Find<DT_DIR>(path);
}

ara::core::Vector<ara::core::String> Filesystem::GetFiles(const ara::core::String& path)
{
    return Find<DT_REG>(path);
}

ara::core::Vector<ara::core::String> Filesystem::GetFilesStartingWith(const ara::core::String& path,
    const ara::core::String& prefix)
{
    ara::core::Vector<ara::core::String> filePaths = GetFiles(path);
    ara::core::Vector<ara::core::String> filePathsFiltered;
    for (auto filePath : filePaths) {
        if (ExtractFileName(filePath).compare(0, prefix.size(), prefix) == 0) {
            filePathsFiltered.push_back(filePath);
        }
    }
    return filePathsFiltered;
}

ara::core::String Filesystem::BuildPath(const ara::core::String& base, const ara::core::String& additional)
{
    ara::core::String path(base);
    path += PATH_SEPARATOR;
    path += additional;
    return path;
}

ara::core::String Filesystem::ExtractFileName(const ara::core::String& path)
{
    ara::core::String nodeName(path);
    trim(nodeName, PATH_SEPARATOR);
    size_t const position = nodeName.find_last_of(PATH_SEPARATOR);
    if (position != ara::core::String::npos) {
        nodeName = nodeName.substr(position + 1, ara::core::String::npos);
    }
    return nodeName;
}

bool Filesystem::FileExists(const ara::core::String& path) noexcept
{
    GetLogger().LogDebug() << "Checking whether file" << path << "exists.";

    struct stat buffer;
    bool fileExists = (stat(path.c_str(), &buffer) == 0);

    if (fileExists) {
        GetLogger().LogDebug() << "File" << path << "exists.";
    } else {
        GetLogger().LogDebug() << "File" << path << "does not exist.";
    }

    return fileExists;
}

namespace
{

template <unsigned char DT>
ara::core::Vector<ara::core::String> Find(const ara::core::String& dirPath)
{
    DIR* const dirStream = opendir(dirPath.c_str());
    if (dirStream == NULL) {
        throw FilesystemException(dirPath, errno);
    }

    ara::core::Vector<ara::core::String> dirList;
    bool isSearching = true;
    while (isSearching == true) {
        const dirent* dirEntry = readdir(dirStream);
        if (dirEntry == NULL) {
            isSearching = false;
            continue;
        }
        if (IsCurrentOrParentDir(dirEntry->d_name)) {
            continue;
        }
        if (not IsSameType<DT>(dirEntry, dirPath)) {
            continue;
        }
        const ara::core::String childNodePath = Filesystem::BuildPath(dirPath, dirEntry->d_name);
        dirList.push_back(childNodePath);
    }

    return dirList;
}

template <unsigned char DT>
bool IsSameType(const dirent* const dirEntry, const ara::core::String& dirBase)
{
    static_assert(DT == DT_REG || DT == DT_DIR, "Only DT_REG and DT_DIR are supported.");

    if (DT_UNKNOWN != dirEntry->d_type) {
        return DT == dirEntry->d_type;
    }

    const ara::core::String nodePath = Filesystem::BuildPath(dirBase, dirEntry->d_name);
    struct stat nodeStat;
    std::memset(&nodeStat, 0, sizeof nodeStat);
    if (stat(nodePath.c_str(), &nodeStat) != 0) {
        throw FilesystemException(nodePath, errno);
    }

    return ((DT_DIR == DT && S_ISDIR(nodeStat.st_mode) != 0) || (DT_REG == DT && S_ISREG(nodeStat.st_mode != 0)));
}

bool IsCurrentOrParentDir(const ara::core::String& nodeName)
{
    return (nodeName == ".") || (nodeName == "..");
}

void trim(ara::core::String& text, const ara::core::String& charsToTrim)
{
    std::size_t firstChar = text.find_first_not_of(charsToTrim);
    std::size_t lastChar = text.find_last_not_of(charsToTrim);
    if (firstChar == 0 && lastChar == text.length() - 1) {
        return;
    } else if ((firstChar == ara::core::String::npos && lastChar == ara::core::String::npos)
        || (lastChar < firstChar)) {
        // This string is either empty or contains nothing but trimmable characters
        text = ara::core::String();
    } else {
        text = text.substr(firstChar, lastChar - firstChar + 1);
    }
}

}  //  namespace

}  //  namespace internal
}  //  namespace exec
}  //  namespace ara
