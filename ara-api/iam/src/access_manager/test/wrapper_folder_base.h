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

/// @file Abstract base class for folders for testing purposes

#ifndef ARA_IAM_INTERNAL_TEST_WRAPPERFOLDERBASE_H
#define ARA_IAM_INTERNAL_TEST_WRAPPERFOLDERBASE_H

#include "boost/filesystem.hpp"

/// @brief Base class for folders for testing purposes
///
class WrapperFolderBase
{
public:
    /// @brief Get the path to folder
    ///
    /// @return Path to the folder
    const boost::filesystem::path& GetPath() const
    {
        return path_;
    }

    /// @brief Destroy the Base Folder Wrapper object and removes the created folder
    ///
    virtual ~WrapperFolderBase() = default;

protected:
    /// @brief Construct a new Base Folder Wrapper object
    ///
    WrapperFolderBase() = default;
    boost::filesystem::path path_;  ///< Path to the folder
};
#endif  // ARA_IAM_INTERNAL_TEST_WRAPPERFOLDERBASE_H
