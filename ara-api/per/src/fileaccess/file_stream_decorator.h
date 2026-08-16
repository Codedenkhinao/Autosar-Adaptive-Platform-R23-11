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

#ifndef ARA_PER_FILEACCESS_FILE_STREAM_DECORATOR_H_
#define ARA_PER_FILEACCESS_FILE_STREAM_DECORATOR_H_

#include "file_stream.h"

#include <memory>

namespace ara
{
namespace per
{

class FileStreamDecorator : public IFileStream
{
public:
    explicit FileStreamDecorator(std::shared_ptr<IFileStream> stream)
        : stream_(std::move(stream))
    { }

    ara::core::Result<void> IsReady() const noexcept override
    {
        return stream_->IsReady();
    }

    int_type peek() noexcept override
    {
        return stream_->peek();
    }
    int_type get() noexcept override
    {
        return stream_->get();
    }
    pos_type tell() noexcept override
    {
        return stream_->tell();
    }

    void seek(pos_type const pos) noexcept override
    {
        stream_->seek(pos);
    }
    void seek(off_type const off, Origin const dir) noexcept override
    {
        stream_->seek(off, dir);
    }
    bool good() const noexcept override
    {
        return stream_->good();
    }
    bool eof() const noexcept override
    {
        return stream_->eof();
    }
    bool fail() const noexcept override
    {
        return stream_->fail();
    }
    bool bad() const noexcept override
    {
        return stream_->bad();
    }
    void clear() noexcept override
    {
        stream_->clear();
    }

    pos_type read(char* const s, std::size_t const n) noexcept override
    {
        return stream_->read(s, n);
    }
    void read(ara::core::String& string) noexcept override
    {
        stream_->read(string);
    }
    pos_type getline(char* const s, std::size_t const n, char const delim) noexcept override
    {
        return stream_->getline(s, n, delim);
    }

    pos_type write(char const* const s, std::size_t const n) noexcept override
    {
        return stream_->write(s, n);
    }
    void write(ara::core::StringView string) noexcept override
    {
        return stream_->write(string);
    }

    ara::core::Result<void> flush() noexcept override
    {
        return stream_->flush();
    }
    ara::core::Result<void> fsync() noexcept override
    {
        return stream_->fsync();
    }

protected:
    std::shared_ptr<IFileStream> stream_;

    ara::core::StringView GetPath() const noexcept override
    {
        return stream_->GetPath();
    }
};

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_FILEACCESS_FILE_STREAM_DECORATOR_H_
