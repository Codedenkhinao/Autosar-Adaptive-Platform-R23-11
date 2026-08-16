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

/// @file Abstract base

#include "wrapper_file.h"
#include <boost/filesystem/fstream.hpp>

WrapperFile::WrapperFile(const WrapperFolderBase& folder, const char* name, const bool createEmptyFile)
{
    path_ = folder.GetPath() / name;
    if (createEmptyFile) {
        boost::filesystem::ofstream stream(path_);
        stream.close();
    }
}

void WrapperFile::Write(const char* data) const
{
    boost::filesystem::ofstream stream(path_);
    stream << data;
    stream.close();
}

void WrapperFile::Write(const std::string& data) const
{
    this->Write(data.c_str());
}

WrapperFile::~WrapperFile()
{
    boost::system::error_code ec;
    boost::filesystem::remove(path_, ec);
    static_cast<void>(ec);
}
