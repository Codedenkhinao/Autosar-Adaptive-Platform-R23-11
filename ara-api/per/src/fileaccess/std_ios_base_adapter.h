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

#ifndef ARA_PER_FILEACCESS_STD_IOS_BASE_ADAPTER_H_
#define ARA_PER_FILEACCESS_STD_IOS_BASE_ADAPTER_H_

#include <fstream>

#include "ara/per/file_storage.h"

namespace ara
{
namespace per
{
namespace helper
{
namespace ios_base_adapter
{

/// @brief Converts the internally used SeekDirection to the standard library seekdir
///
/// @param seek_dir The SeekDirection object that shall be convered to std::ios_base::seekdir
/// @return The appropriate std::ios_base::seekdir
std::ios_base::seekdir ToSeekdir(Origin const& seekDir);

/// @brief Directly converts the internally used OpenMode to the standard library openmode, establishing a 1:1 mapping
///
/// @param seek_dir The OpenMode object that shall be convered to std::ios_base::openmode
/// @return The appropriate std::ios_base::openmode
std::ios_base::openmode ConvertOpenmode(OpenMode const& openmode);

/// @brief Calculates the standard library seekdir from given SeekDirection object (OR op)
///
/// @param seek_dir The SeekDirection object that shall be convered to std::ios_base::seekdir
/// @return The appropriate std::ios_base::seekdir
std::ios_base::openmode ToOpenmode(OpenMode const& openmode);

}  // namespace ios_base_adapter
}  // namespace helper
}  // namespace per
}  // namespace ara

#endif  // ARA_PER_FILEACCESS_STD_IOS_BASE_ADAPTER_H_
