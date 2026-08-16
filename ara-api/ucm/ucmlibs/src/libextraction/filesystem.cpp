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

#include "extraction/filesystem.h"

#include <dirent.h>
#include "boost/filesystem.hpp"
#include <fstream>
#include <fcntl.h>
#include <iostream>
#include <iterator>
#include <vector>
#include "boost/property_tree/json_parser.hpp"

using error_code = boost::system::error_code;
using copy_options = boost::filesystem::copy_options;

namespace ara
{
namespace ucm
{
namespace libs
{

const ara::core::String Filesystem::PATH_SEPARATOR("/");

ara::core::Vector<ara::core::String> Filesystem::GetSubdirectories(const ara::core::String& dir) const noexcept
{
    return Find(dir, DT_DIR);
}

ara::core::Vector<ara::core::String> Filesystem::GetFiles(const ara::core::String& dir) const noexcept
{
    return Find(dir, DT_REG);
}

ara::core::Vector<ara::core::String> Filesystem::GetFilesRecursive(const ara::core::String& dir) const noexcept
{
    ara::core::Vector<ara::core::String> entries;
    error_code ec;

    if (!boost::filesystem::is_directory(dir.c_str(), ec) || ec)
        return entries;

    auto iter = boost::filesystem::recursive_directory_iterator(dir.c_str(), ec);

    if (ec)
        return entries;

    while (iter != boost::filesystem::recursive_directory_iterator()) {
        if (boost::filesystem::is_regular_file(iter->status())) {
            entries.emplace_back(iter->path().native());
        }

        iter.increment(ec);

        if (ec)
            return entries;
    }

    return entries;
}

ara::core::Vector<ara::core::String> Filesystem::GetFilesRecursiveRelative(const ara::core::String& dir) const noexcept
{
    ara::core::Vector<ara::core::String> entries;
    error_code ec;

    if (!boost::filesystem::is_directory(dir.c_str(), ec) || ec)
        return entries;

    auto iter = boost::filesystem::recursive_directory_iterator(dir.c_str(), ec);

    if (ec)
        return entries;

    while (iter != boost::filesystem::recursive_directory_iterator()) {
        if (boost::filesystem::is_regular_file(iter->status())) {
            ara::core::String directory = iter->path().native();

            // Erase the front part of the path to make the path relative
            directory.erase(directory.find(dir.c_str()), dir.length());

            if (!directory.empty() && *directory.cbegin() == '/') {
                directory.erase(directory.begin());
            }

            entries.emplace_back(directory);
        }

        iter.increment(ec);

        if (ec)
            return entries;
    }

    return entries;
}

ara::core::Vector<ara::core::String> Filesystem::GetFilesStartingWith(const ara::core::String& dir,
    const ara::core::String& starting) const noexcept
{
    const ara::core::Vector<ara::core::String> files = GetFiles(dir);
    ara::core::Vector<ara::core::String> retFiles;
    for (auto const& file : files) {
        if (!ExtractFileName(file).compare(0, starting.size(), starting)) {
            retFiles.emplace_back(file);
        }
    }
    return retFiles;
}

ara::core::String Filesystem::BuildPath(const ara::core::String& base,
    const ara::core::String& additional) const noexcept
{
    return (base + PATH_SEPARATOR + additional);
}

ara::core::String Filesystem::ExtractFileName(const ara::core::String& path) const noexcept
{
    const ara::core::String application_name = trim(path, PATH_SEPARATOR);
    size_t last_path_separator_position(application_name.find_last_of(PATH_SEPARATOR));
    if (last_path_separator_position == ara::core::String::npos) {
        return application_name;
    } else {
        return application_name.substr(last_path_separator_position + 1, ara::core::String::npos);
    }
}

ara::core::String Filesystem::GetFilePrefix(const ara::core::String& path) const noexcept
{
    const size_t last_path_separator_position = path.find_last_of(PATH_SEPARATOR);
    if (last_path_separator_position == ara::core::String::npos) {
        return path;
    } else {
        return path.substr(0, last_path_separator_position);
    }
}

ara::core::Result<void> Filesystem::RemoveDirectory(const ara::core::String& targetDirectory) const noexcept
{
    if (!DoesDirectoryExist(targetDirectory)) {
        return ara::core::Result<void>::FromError({UcmFilesystemErrc::kNoSuchFileOrDirectory});
    }

    error_code ec;
    const auto numDeletedItems = boost::filesystem::remove_all(targetDirectory.c_str(), ec);

    if (ec || 0 == numDeletedItems) {
        return ara::core::Result<void>::FromError({UcmFilesystemErrc::kRemoveDirectory, ec.value()});
    }

    return {};
}

ara::core::Result<void> Filesystem::RemoveFile(const ara::core::String& targetFile) const noexcept
{
    error_code ec;
    if (!boost::filesystem::is_regular_file(targetFile.c_str(), ec)) {
        return ara::core::Result<void>::FromError({UcmFilesystemErrc::kNoSuchFileOrDirectory, ec.value()});
    }

    if (!boost::filesystem::remove(targetFile.c_str(), ec)) {
        return ara::core::Result<void>::FromError({UcmFilesystemErrc::kRemoveFile, ec.value()});
    }

    return {};
}

bool Filesystem::DoesDirectoryExist(const ara::core::String& directoryPath) const noexcept
{
    error_code ec;
    return boost::filesystem::is_directory(directoryPath.c_str(), ec) && !ec;
}

ara::core::Result<uint64_t> Filesystem::GetFreeDiskSpace(const ara::core::String& path) const noexcept
{
    error_code ec;
    const boost::filesystem::space_info info = boost::filesystem::space(path.c_str(), ec);

    if (ec) {
        return ara::core::Result<uint64_t>::FromError({UcmFilesystemErrc::kGetFreeDiskSpace, ec.value()});
    }

    return info.available;
}

ara::core::Result<void> Filesystem::MoveDirectory(const ara::core::String& sourceDirectory,
    const ara::core::String& targetDirectory) const noexcept
{
    error_code ec;

    if (!DoesDirectoryExist(sourceDirectory) || DoesDirectoryExist(targetDirectory)) {
        return ara::core::Result<void>::FromError({UcmFilesystemErrc::kNoSuchFileOrDirectory});
    }

    if (!boost::filesystem::create_directory(targetDirectory.c_str(), ec) || ec) {
        return ara::core::Result<void>::FromError({UcmFilesystemErrc::kCreateDirectory, ec.value()});
    }

    ara::core::Vector<boost::filesystem::path> pathsToRename;

    ec.clear();
    const auto dirIterator = boost::filesystem::recursive_directory_iterator(sourceDirectory.c_str(), ec);

    if (ec) {
        return ara::core::Result<void>::FromError({UcmFilesystemErrc::kCreateDirectoryIterator, ec.value()});
    }

    for (const auto& entry : dirIterator) {
        pathsToRename.emplace_back(entry.path());
    }

    for (auto const& entryPath : pathsToRename) {
        ec.clear();
        const auto entryPathStr = entryPath.string();
        const auto filename = lexically_relative(entryPath, sourceDirectory.c_str());
        const auto targetpath = BuildPath(targetDirectory, filename.string());

        // boost rename operation is already recursive. Therefore we need to check if a file has
        // already been moved
        if (DoesDirectoryExist(entryPathStr) || DoesFileExist(entryPathStr)) {
            boost::filesystem::rename(entryPath, targetpath.c_str(), ec);

            if (ec) {
                return ara::core::Result<void>::FromError({UcmFilesystemErrc::kRenameFile, ec.value()});
            }
        }
    }
    return {};
}

ara::core::Result<uint64_t> Filesystem::GetDirectorySize(const ara::core::String& path) const noexcept
{
    if (!DoesDirectoryExist(path)) {
        return ara::core::Result<uint64_t>::FromError({UcmFilesystemErrc::kNoSuchFileOrDirectory});
    }

    error_code ec;
    uint64_t directory_size = 0;

    auto iterator = boost::filesystem::recursive_directory_iterator(path.c_str(), ec);
    if (ec) {
        return ara::core::Result<uint64_t>::FromError({UcmFilesystemErrc::kCreateDirectoryIterator, ec.value()});
    }

    for (; iterator != boost::filesystem::recursive_directory_iterator(); ++iterator) {

        ec.clear();
        const bool isRegularFile = boost::filesystem::is_regular_file(*iterator, ec);

        if (ec) {
            return ara::core::Result<uint64_t>::FromError({UcmFilesystemErrc::kDetectRegularFile, ec.value()});
        } else if (isRegularFile) {
            directory_size += boost::filesystem::file_size(*iterator);
        }
    }

    return directory_size;
}

ara::core::Result<void> Filesystem::CopyDirectory(const ara::core::String& sourceDirectory,
    const ara::core::String& targetDirectory) const noexcept
{
    if (!DoesDirectoryExist(sourceDirectory) || DoesDirectoryExist(targetDirectory)) {
        return ara::core::Result<void>::FromError({UcmFilesystemErrc::kNoSuchFileOrDirectory});
    }

    error_code ec;

    if (!boost::filesystem::create_directory(targetDirectory.c_str(), ec) || ec) {
        return ara::core::Result<void>::FromError({UcmFilesystemErrc::kCreateDirectory, ec.value()});
    }

    ec.clear();
    const auto dirIterator = boost::filesystem::recursive_directory_iterator(sourceDirectory.c_str(), ec);

    if (ec) {
        return ara::core::Result<void>::FromError({UcmFilesystemErrc::kCreateDirectoryIterator, ec.value()});
    }

    for (const auto& entry : dirIterator) {
        ec.clear();

        const auto& entryPath = entry.path();
        const auto filename = lexically_relative(entryPath, sourceDirectory.c_str());
        const auto targetpath = BuildPath(targetDirectory, filename.string());

        boost::filesystem::copy(
            entryPath, targetpath.c_str(), copy_options::recursive | copy_options::overwrite_existing, ec);

        if (ec) {
            return ara::core::Result<void>::FromError({UcmFilesystemErrc::kCopyDirectory, ec.value()});
        }
    }
    return {};
}

ara::core::Result<void> Filesystem::CopyFile(const ara::core::String& sourceFile,
    const ara::core::String& targetFile) const noexcept
{
    if (!DoesFileExist(sourceFile)) {
        return ara::core::Result<void>::FromError({UcmFilesystemErrc::kNoSuchFileOrDirectory});
    }

    if (DoesFileExist(targetFile)) {
        return ara::core::Result<void>::FromError({UcmFilesystemErrc::kFileAlreadyExists});
    }

    error_code ec;

    if (!boost::filesystem::is_regular_file(sourceFile.c_str(), ec) || ec) {
        return ara::core::Result<void>::FromError({UcmFilesystemErrc::kDetectRegularFile, ec.value()});
    }

    ec.clear();
    boost::filesystem::copy_file(sourceFile.c_str(), targetFile.c_str(), ec);

    if (ec) {
        return ara::core::Result<void>::FromError({UcmFilesystemErrc::kCopyFile, ec.value()});
    }

    return {};
}

bool Filesystem::DoesFileExist(const ara::core::String& filePath) const noexcept
{
    error_code ec;
    return boost::filesystem::is_regular_file(filePath.c_str(), ec) && !ec;
}

bool Filesystem::IsOwnerExecutable(const ara::core::String& filePath) const noexcept
{
    const error_code ec;
    const boost::filesystem::file_status s = boost::filesystem::status(filePath.c_str());
    const boost::filesystem::perms p = s.permissions();
    return {static_cast<bool>(p & boost::filesystem::owner_exe)};
}

ara::core::Vector<ara::core::String> Filesystem::Find(const ara::core::String& dir, unsigned char type) const noexcept
{
    ara::core::Vector<ara::core::String> entries;
    error_code ec;

    if (!boost::filesystem::is_directory(dir.c_str(), ec) || ec)
        return entries;

    auto iter = boost::filesystem::directory_iterator(dir.c_str(), ec);

    if (ec)
        return entries;

    while (iter != boost::filesystem::directory_iterator()) {
        if ((type == DT_DIR && boost::filesystem::is_directory(iter->status()))
            || (type == DT_REG && boost::filesystem::is_regular_file(iter->status()))) {
            entries.emplace_back(iter->path().native());
        }

        iter.increment(ec);

        if (ec)
            return entries;
    }

    return entries;
}

bool Filesystem::isCurrentOrParentDir(const ara::core::String& dirname) const noexcept
{
    return dirname == "." || dirname == "..";
}

boost::filesystem::path Filesystem::lexically_relative(const boost::filesystem::path& target,
    const boost::filesystem::path& base) const noexcept
{
    using boost::filesystem::path;
    namespace detail = boost::filesystem::detail;

    std::pair<path::iterator, path::iterator> mm = mismatch(target.begin(), target.end(), base.begin(), base.end());
    if (mm.first == target.begin() && mm.second == base.begin())
        return path();
    if (mm.first == target.end() && mm.second == base.end())
        return detail::dot_path();
    path tmp;
    for (; mm.second != base.end(); ++mm.second)
        tmp /= detail::dot_dot_path();
    for (; mm.first != target.end(); ++mm.first)
        tmp /= *mm.first;
    return tmp;
}

ara::core::String Filesystem::trim(const ara::core::String& text, const ara::core::String& chars_to_trim) const noexcept
{
    size_t first_char(text.find_first_not_of(chars_to_trim));
    size_t last_char(text.find_last_not_of(chars_to_trim));
    if (first_char == 0 && last_char == text.length() - 1) {
        return text;
    } else if ((first_char == ara::core::String::npos && last_char == ara::core::String::npos)
        || (last_char < first_char)) {
        // This string is either empty or contains nothing but trimmable characters
        return ara::core::String();
    } else {
        return text.substr(first_char, last_char - first_char + 1);
    }
}

std::pair<boost::filesystem::path::iterator, boost::filesystem::path::iterator> Filesystem::mismatch(
    boost::filesystem::path::iterator it1,
    boost::filesystem::path::iterator it1end,
    boost::filesystem::path::iterator it2,
    boost::filesystem::path::iterator it2end) const noexcept
{
    for (; it1 != it1end && it2 != it2end && *it1 == *it2;) {
        ++it1;
        ++it2;
    }
    return std::make_pair(it1, it2);
}

bool Filesystem::CreateDirectory(ara::core::String const& dir) const noexcept
{
    return boost::filesystem::create_directories(dir.c_str());
}

bool Filesystem::UpdateCampaignHistoryFile(const ara::core::String& filePath,
    const ara::core::String& data) const noexcept
{
    boost::filesystem::fstream fs(filePath.c_str(), std::ios_base::out | std::ios_base::ate);
    if (!fs.is_open() || !fs.good()) {
        fs.close();
        return false;
    }

    /// check if history is empty
    /// if not, don't create a new array of objects, just add a new member inside the existing array
    /// otherwise the History file will have multiple root elements which is not a valid JSON schema
    if (fs.tellg() == 0) {
        /// serialize data into JSON file
        fs << data.c_str();
        fs.close();
        return true;
    }

    /// UCM History file contains already some former update sequence(s)
    /// So, there is a need to remove the last ']' of the file
    /// + to remove the first '[' of the new update sequence
    /// ==> Necessary trick to add a member in an existing array
    /// without having to parse each time the History file in order to place it in a rapidJson object
    ara::core::String strBuffer{data};
    /// remove the first (and only) '[' of the buffer
    strBuffer.erase(strBuffer.begin());
    /// set the cursor to be right after the last '}' delimiting last object
    fs.seekg(-2, fs.cur);
    fs.put(',');
    fs << strBuffer;
    fs.close();
    return true;
}

bool Filesystem::ReadFromFile(const ara::core::String& filePath, ara::core::String& data) const noexcept
{
    std::ifstream ifs(filePath.c_str());
    if (!ifs.is_open() || !ifs.good()) {
        ifs.close();
        return false;
    }

    data = ara::core::String(std::istreambuf_iterator<char>(ifs), {});
    ifs.close();
    return true;
}

bool Filesystem::ChangeFilePermissions(const ara::core::String& filePath,
    const boost::filesystem::perms prms) const noexcept
{
    try {
        boost::filesystem::permissions({filePath.c_str()}, prms);
    } catch (const boost::filesystem::filesystem_error&) {
        return false;
    }

    return true;
}

bool Filesystem::PreallocateFile(const ara::core::String& filePath,
    const std::uint64_t size,
    int& fileDescriptor) const noexcept
{
    fileDescriptor = open(filePath.c_str(), O_RDWR | O_CREAT, 0);
    switch (posix_fallocate64(fileDescriptor, 0, size)) {
    case EBADF:
    case EFBIG:
    case EINTR:
    case EINVAL:
    case ENODEV:
    case ESPIPE:  // no return value for these errors
    case ENOSPC:  // error: no enough space
        unlink(filePath.c_str());  // delete file: though ENOSPC is returned, the file is created
        return false;
    default:
        // Added to fix the compilation warning
        break;
    }

    return true;
}

bool Filesystem::WriteToFile(const int fileDescriptor, const ara::core::Vector<uint8_t>& buffer) const noexcept
{
    return write(fileDescriptor, buffer.data(), buffer.size()) != -1;
}

bool Filesystem::ParsePtreeFromFile(const ara::core::String& manifestPath,
    boost::property_tree::ptree& manifestTree) const noexcept
{
    try {
        boost::property_tree::read_json(manifestPath.c_str(), manifestTree);
    } catch (const boost::property_tree::file_parser_error& error) {
        return false;
    }
    return true;
}

}  //  namespace libs
}  //  namespace ucm
}  //  namespace ara
