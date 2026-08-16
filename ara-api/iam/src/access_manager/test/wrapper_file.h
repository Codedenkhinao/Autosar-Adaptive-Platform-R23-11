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

/// @file Wrapper class for a temp file

#ifndef ARA_IAM_INTERNAL_TEST_WRAPPERFILE_H
#define ARA_IAM_INTERNAL_TEST_WRAPPERFILE_H

#include <string>
#include <boost/filesystem.hpp>
#include "wrapper_folder_base.h"

/// @brief Wrapper class for a file for testing purposes
///
class WrapperFile
{
public:
    /// @brief Construct a new File Wrapper object
    ///
    /// @param folder Parent folder
    /// @param name Filename
    /// @param createEmptyFile Create empty file
    WrapperFile(const WrapperFolderBase& folder, const char* name, const bool createEmptyFile = true);

    /// @brief Destroy the File Wrapper object and removes the created file
    ///
    virtual ~WrapperFile();

    /// @brief Deleted constructor
    ///
    WrapperFile(const WrapperFile&) = delete;

    /// @brief Deleted assignment
    ///
    WrapperFile& operator=(const WrapperFile&) = delete;

    /// @brief Write data to the file
    ///
    /// @param data Data
    void Write(const char* data) const;

    /// @brief Write data to the file
    ///
    /// @param data Data
    void Write(const std::string& data) const;

    /// @brief Get the Path to the file
    ///
    /// @return Path
    const boost::filesystem::path& GetPath() const
    {
        return path_;
    }

private:
    boost::filesystem::path path_;  ///< Path to the file
};
#endif  // ARA_IAM_INTERNAL_TEST_WRAPPERFILE_H
