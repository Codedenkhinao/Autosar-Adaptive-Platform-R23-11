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

#include "dem/events/event_related_data/memory_mapping_handler.h"

// file handling
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/unistd.h>

// memory mapping
#include <sys/mman.h>

// error handling and logging
#include <string.h>
#include <iostream>
#include <errno.h>

#include "ara/log/logger.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace eventdata
{

MemoryMappingHandler::MemoryMappingHandler(const char* path_to_file)
    : logger_(log::CreateLogger("MMHL", "Memory mapping logger instance"))
{
    // open file for reading, should it be specified in cfg?
    if (strcmp("", path_to_file) != 0) {
        mmap_enabled_ = InitMapFile(path_to_file);
    }
}

bool MemoryMappingHandler::InitMapFile(const char* path_to_map)
{
    logger_.LogInfo() << "MemoryMappingHandler constructor called...";

    file_desc_ = open(path_to_map, O_RDWR);

    if (file_desc_ == -1) {
        logger_.LogError() << "Unable to open specified memory file...";
        return false;
    }

    // get file information
    struct stat status_buffer_
    { };
    if (fstat(file_desc_, &status_buffer_) == -1) {
        logger_.LogError() << "Unable to establish file information...";
        return false;
    } else {
        file_length_ = status_buffer_.st_size;
        logger_.LogInfo() << "File size: " << file_length_;
    }

    memory_area_ptr_ = mmap(NULL,  // address (not specified -> more portable)
        file_length_,  // file size
        PROT_READ | PROT_WRITE,  // file protecion
        MAP_SHARED,  // visibility
        file_desc_,
        0);  // offset

    if (memory_area_ptr_ == MAP_FAILED) {
        logger_.LogError() << "Unable to map file to memory...";
        logger_.LogError() << "Error(" << errno << "): " << strerror(errno);

        memory_area_ptr_ = nullptr;

        if (errno == 22) {
            logger_.LogError() << "File size must be > 0!";
        }

        return false;
    }
    return true;
}

MemMapError MemoryMappingHandler::write(const unsigned offset, const uint8_t* const data, const unsigned length)
{
    MemMapError result = MemMapError::kEMemMapNotEnabled;

    if (mmap_enabled_) {
        if (file_length_ >= offset + length) {
            uint8_t* map = static_cast<uint8_t*>(memory_area_ptr_) + offset;
            memcpy(map, data, length);
            result = MemMapError::kEMemMapNoError;
        } else {
            result = MemMapError::kEMemMapSizeError;
        }
    }

    return result;
}

MemoryMappingHandler::~MemoryMappingHandler()
{
    /* close file now it is mapped */
    if (memory_area_ptr_) {
        logger_.LogInfo() << "unmapping";
        if (munmap(memory_area_ptr_, file_length_) == -1) {
            logger_.LogError() << "Error un-mapping file...";
        }
    }
    if (file_desc_ != -1) {
        close(file_desc_);
    }
}

}  // namespace eventdata
}  // namespace dem
}  // namespace diag
}  // namespace ara
