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

#ifndef ARA_EXEC_INTERNAL_FILESYSTEM_H_
#define ARA_EXEC_INTERNAL_FILESYSTEM_H_

#include "ara/core/vector.h"
#include "ara/core/string.h"

namespace ara
{
namespace exec
{
namespace internal
{

class Filesystem
{
public:
    /// @brief Path separator used by this class to parse and create paths.
    static const ara::core::String PATH_SEPARATOR;

    /// @brief Gets the list of subdirectories at the path specified as parameter.
    ///
    /// @param path A path to a directory containing directories.
    /// @returns A vector of strings containing the subdirectories.
    /// @throws FilesystemException in case of error.
    static ara::core::Vector<ara::core::String> GetSubdirectories(const ara::core::String& path);

    /// @brief Gets the list of files at the path specified as parameter.
    ///
    /// @param path A path to a directory containing files.
    /// @returns A vector of strings containing the file names of the files available at the given path.
    /// @throws FilesystemException in case of error.
    static ara::core::Vector<ara::core::String> GetFiles(const ara::core::String& path);

    /// @brief Gets the list of files at the path specified as parameter starting with the given prefix.
    ///
    /// @param path   A path to a directory containing files.
    /// @param prefix A prefix of names of the files for filtering.
    /// @returns A vector of strings containing the file names of the files available at the given path
    /// and starting with the given prefix.
    /// @throws FilesystemException in case of error.
    static ara::core::Vector<ara::core::String> GetFilesStartingWith(const ara::core::String& path,
        const ara::core::String& prefix);

    /// @brief Builds the path string.
    ///
    /// @param base       A base path.
    /// @param additional A concatenating path.
    /// @returns A string containing the path.
    static ara::core::String BuildPath(const ara::core::String& base, const ara::core::String& additional);

    /// @brief Extracts the file name from the given path.
    ///
    /// @param path A path to a directory or file.
    /// @returns A string containing both the directory or file name.
    static ara::core::String ExtractFileName(const ara::core::String& path);

    /// @brief Check whether a specific file exists.
    /// @param path The file path to check.
    /// @return True if it exists, false if not.
    static bool FileExists(const ara::core::String& path) noexcept;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara
#endif  // ARA_EXEC_INTERNAL_OS_FILESYSTEM_H_
