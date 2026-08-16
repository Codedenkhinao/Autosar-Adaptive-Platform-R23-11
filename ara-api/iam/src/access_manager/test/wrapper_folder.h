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

/// @file Wrapper class for a folder

#ifndef ARA_IAM_INTERNAL_TEST_WRAPPERFOLDER_H
#define ARA_IAM_INTERNAL_TEST_WRAPPERFOLDER_H

#include <boost/filesystem/path.hpp>
/// @brief Class for a folder for testing purposes
///
class WrapperFolder : public WrapperFolderBase
{
public:
    /// @brief Construct a new Folder Wrapper object
    ///
    /// @param base_folder Parent folder
    /// @param name folder name
    WrapperFolder(const WrapperFolderBase& base_folder, const char* name)
        : WrapperFolder(base_folder.GetPath(), name)
    {
        // empty
    }

    /// @brief Construct a new Folder Wrapper object
    ///
    /// @param path Parent folder
    /// @param name Folder name
    WrapperFolder(const boost::filesystem::path& path, const char* name)
        : WrapperFolder(path / name)
    {
        // empty
    }

    /// @brief Construct a new Folder Wrapper object
    ///
    /// @param path Path to folder. If the path contains more than one folders to create only the last folder will be
    /// removed during cleanup
    explicit WrapperFolder(const boost::filesystem::path& path)
    {
        path_ = path;
        if (!boost::filesystem::create_directory(path_)) {
            throw std::exception();
        }
        this->path_ = path;
    }

    /// @brief Destroy the Folder Wrapper object and removes the created folder
    ///
    virtual ~WrapperFolder()
    {
        boost::system::error_code ec;
        boost::filesystem::remove(path_, ec);
        static_cast<void>(ec);
    }

    /// @brief Deleted constructor
    ///
    WrapperFolder(const WrapperFolder&) = delete;

    /// @brief Deleted assignment
    ///
    WrapperFolder& operator=(const WrapperFolder&) = delete;
};
#endif  // ARA_IAM_INTERNAL_TEST_WRAPPERFOLDER_H
