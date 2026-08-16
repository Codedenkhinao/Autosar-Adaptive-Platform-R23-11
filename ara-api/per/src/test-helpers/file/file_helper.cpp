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

#include "ara/per/test/file/file_helper.h"

#include <algorithm>
#include <fstream>
#include <random>

#include <boost/filesystem.hpp>

namespace fs = boost::filesystem;
using ara::core::String;

namespace ara
{
namespace per
{

void FileHelper::CreateFile(String const& filename)
{
    std::fstream file;
    file.open(filename.c_str(), std::fstream::out | std::fstream::trunc);
}

void FileHelper::WriteToFile(String const& filename, String const& content)
{
    std::fstream file;
    file.open(filename.c_str(), std::fstream::out | std::fstream::trunc);
    file.write(content.data(), content.size());
}

String FileHelper::ReadFromFile(String const& filename)
{
    std::ifstream file(filename.c_str());
    std::string contents((std::istream_iterator<char>(file)), std::istream_iterator<char>());
    return String(contents.begin(), contents.end());
}

void FileHelper::CorruptFile(String const& filename)
{
    auto contents = ReadFromFile(filename);
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(contents.begin(), contents.end(), g);
    WriteToFile(filename, contents);
}

std::uint64_t FileHelper::FileSize(ara::core::String const& filename)
{
    return fs::file_size(filename.c_str());
}

void FileHelper::DeleteFile(String const& filename)
{
    boost::system::error_code error;
    fs::remove(filename.c_str(), error);
}

void FileHelper::CreateFolder(String const& folder)
{
    boost::system::error_code error;
    fs::create_directory(folder.c_str(), error);
}

void FileHelper::DeleteFolder(String const& folder)
{
    boost::system::error_code error;
    fs::remove_all(folder.c_str(), error);
}

bool FileHelper::PathExists(String const& path)
{
    boost::system::error_code error;
    return fs::exists(path.c_str(), error);
}

bool FileHelper::IsPathAbsolute(String const& path)
{
    return fs::path(path.c_str()).is_absolute();
}

String FileHelper::MakePathAbsolute(String const& path)
{
    auto p = fs::path(path.c_str());
    auto absolute = p.is_absolute() ? p.string() : (fs::current_path() / p).string();
    return String(absolute.begin(), absolute.end());
}

ara::core::Vector<ara::core::String> FileHelper::GetRedundantPaths(std::size_t count, ara::core::String fullFilePath)
{
    if (!count) {
        return {};
    }

    ara::core::Vector<ara::core::String> databases;
    databases.reserve(count);

    for (std::size_t i = 0; databases.size() < count; ++i) {
        ara::core::String path = ara::core::String(fullFilePath) + std::to_string(i) + ".copy";
        databases.push_back(path);
    }

    return databases;
}

ScopedFile::ScopedFile(String const& filename)
    : filename_(filename)
{
    FileHelper::CreateFile(filename_);
}

ScopedFile::~ScopedFile()
{
    FileHelper::DeleteFile(filename_);
}

ScopedFolder::ScopedFolder(String const& folder)
    : folder_(folder)
{
    FileHelper::CreateFolder(folder_);
}

ScopedFolder::~ScopedFolder()
{
    FileHelper::DeleteFolder(folder_);
}

ScopedFileLock::ScopedFileLock(String const& filename)
    : filename_(filename)
{
    if (filename_.empty())
        return;

    if (FileHelper::PathExists(filename.c_str())) {
        boost::system::error_code error;
        fs::rename(filename.c_str(), (filename + ".locked").c_str(), error);
    }
}

ScopedFileLock::~ScopedFileLock()
{
    if (filename_.empty())
        return;

    if (FileHelper::PathExists(filename_ + ".locked")) {
        boost::system::error_code error;
        fs::rename((filename_ + ".locked").c_str(), filename_.c_str(), error);
    }
}

}  // namespace per
}  // namespace ara
