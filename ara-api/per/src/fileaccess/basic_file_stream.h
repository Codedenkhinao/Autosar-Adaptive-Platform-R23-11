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

#ifndef ARA_PER_FILEACCESS_BASIC_FILE_STREAM_H_
#define ARA_PER_FILEACCESS_BASIC_FILE_STREAM_H_

#include "file_stream.h"

#include <fstream>
#include <memory>

namespace ara
{
namespace per
{

class BasicFileStream : public IFileStream
{
public:
    static ara::core::Result<std::shared_ptr<IFileStream>> Create(ara::core::StringView name,
        std::ios_base::openmode const& mode);

    static ara::core::Result<std::shared_ptr<IFileStream>> Create(ara::core::StringView name,
        std::ios_base::openmode const& mode,
        ara::core::Span<ara::core::Byte> buffer);

    BasicFileStream(ara::core::StringView filename, std::ios_base::openmode const& mode);
    BasicFileStream(ara::core::StringView filename,
        std::ios_base::openmode const& mode,
        ara::core::Span<ara::core::Byte> buffer);

    ara::core::Result<void> IsReady() const noexcept
    {
        return {};
    }
    ara::core::StringView GetPath() const noexcept override
    {
        return filename_;
    }

    int_type peek() noexcept override;
    int_type get() noexcept override;
    pos_type tell() noexcept override;

    void seek(pos_type const pos) noexcept override;
    void seek(off_type const off, Origin const dir) noexcept override;
    bool good() const noexcept override;
    bool eof() const noexcept override;
    bool fail() const noexcept override;
    bool bad() const noexcept override;
    void clear() noexcept override;

    pos_type read(char* const s, std::size_t const n) noexcept override;
    pos_type getline(char* const s, std::size_t const n, char const delim) noexcept override;
    void read(ara::core::String& string) noexcept override;

    pos_type write(char const* const s, std::size_t const n) noexcept override;
    void write(ara::core::StringView string) noexcept override;

    ara::core::Result<void> flush() noexcept override;
    ara::core::Result<void> fsync() noexcept override;

protected:
    ara::core::String filename_;
    std::fstream stream_;
    pos_type pos_;
};

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_FILEACCESS_BASIC_FILE_STREAM_H_
