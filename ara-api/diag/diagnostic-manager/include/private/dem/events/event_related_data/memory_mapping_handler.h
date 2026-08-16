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

#ifndef MEMORY_MAPPING_HANDLER_H_
#define MEMORY_MAPPING_HANDLER_H_

#include "ara/log/logger.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace eventdata
{

enum class MemMapError
{
    kEMemMapNoError = 0x00,
    kEMemMapSizeError = 0x01,
    kEMemMapNotEnabled = 0x02
};

/// @note Mapped file must have size at least 1
class MemoryMappingHandler
{
public:
    explicit MemoryMappingHandler(const char* path_to_file);
    virtual ~MemoryMappingHandler();
    MemMapError write(const unsigned offset, const unsigned char* const data, const unsigned length);
    bool mmap_enabled_{false};  // to check if mapping is active or not

protected:
    int file_desc_{-1};
    void* memory_area_ptr_{nullptr};
    size_t file_length_{0};
    bool InitMapFile(const char* path_to_map);

    /// @brief For logging errors during file handling
    log::Logger& logger_;
};

}  // namespace eventdata
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // MEMORY_MAPPING_HANDLER_H_
