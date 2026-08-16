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

#ifndef ARA_PER_FILEACCESS_FILE_STREAM_H_
#define ARA_PER_FILEACCESS_FILE_STREAM_H_

#include <memory>
#include <fstream>

#include "ara/core/result.h"
#include "ara/core/string.h"
#include "ara/core/string_view.h"

#include "ara/per/read_accessor.h"
#include "ara/per/char_traits_wrapper.h"

namespace ara
{
namespace per
{

class IFileStream
{
public:
    virtual ~IFileStream() = default;

    virtual ara::core::Result<void> IsReady() const noexcept = 0;
    virtual ara::core::StringView GetPath() const noexcept = 0;

    virtual int_type peek() noexcept = 0;
    virtual int_type get() noexcept = 0;
    virtual pos_type tell() noexcept = 0;

    virtual void seek(pos_type const pos) noexcept = 0;
    virtual void seek(off_type const off, Origin const dir) noexcept = 0;
    virtual bool good() const noexcept = 0;
    virtual bool eof() const noexcept = 0;
    virtual bool fail() const noexcept = 0;
    virtual bool bad() const noexcept = 0;
    virtual void clear() noexcept = 0;

    virtual pos_type read(char* const s, std::size_t const n) noexcept = 0;
    virtual void read(ara::core::String& string) noexcept = 0;
    virtual pos_type getline(char* const s, std::size_t const n, char const delim) noexcept = 0;

    virtual pos_type write(char const* const s, std::size_t const n) noexcept = 0;
    virtual void write(ara::core::StringView string) noexcept = 0;

    virtual ara::core::Result<void> flush() noexcept = 0;
    virtual ara::core::Result<void> fsync() noexcept = 0;
};

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_FILEACCESS_FILE_STREAM_H_
