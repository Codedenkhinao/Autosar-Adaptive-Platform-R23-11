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

#include "basic_file_stream.h"
#include "std_ios_base_adapter.h"
#include "ara/per/per_error_domain.h"
#include "ara/per/utility/logging.h"

#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

using ara::core::Result;
using ara::core::String;
using ara::per::utility::logger;

namespace ara
{
namespace per
{

ara::core::Result<std::shared_ptr<IFileStream>> BasicFileStream::Create(ara::core::StringView name,
    std::ios_base::openmode const& mode)
{
    return ara::core::Result<std::shared_ptr<IFileStream>>::FromValue(std::make_shared<BasicFileStream>(name, mode));
}

ara::core::Result<std::shared_ptr<IFileStream>> BasicFileStream::Create(ara::core::StringView name,
    std::ios_base::openmode const& mode,
    ara::core::Span<ara::core::Byte> buffer)
{
    return ara::core::Result<std::shared_ptr<IFileStream>>::FromValue(
        std::make_shared<BasicFileStream>(name, mode, buffer));
}

BasicFileStream::BasicFileStream(ara::core::StringView filename, std::ios_base::openmode const& mode)
    : filename_(filename)
{
    // Standard fstream creates new file with ios_base::in mode.
    // Standard fstream does NOT create new file with ios_base::in | ios_base::out mode.
    // For this case we need small workaround.
    if ((mode & std::ios_base::in) && (mode & std::ios_base::out)) {
        std::ifstream checker(filename_.c_str());
        if (!checker) {
            std::ofstream creator;
            creator.open(filename_.c_str(), std::ios_base::out);
        }
    }

    stream_.open(filename_.c_str(), mode);
    pos_ = stream_.tellg();

    assert(stream_.tellp() == pos_);
}

BasicFileStream::BasicFileStream(ara::core::StringView filename,
    std::ios_base::openmode const& mode,
    ara::core::Span<ara::core::Byte> buffer)
    : filename_(filename)
{
    // Standard fstream creates new file with ios_base::in mode.
    // Standard fstream does NOT create new file with ios_base::in | ios_base::out mode.
    // For this case we need small workaround.
    if ((mode & std::ios_base::in) && (mode & std::ios_base::out)) {
        std::ifstream checker(filename_.c_str());
        if (!checker) {
            std::ofstream creator;
            creator.open(filename_.c_str(), std::ios_base::out);
        }
    }

    if (!(buffer.data() == nullptr)) {
        stream_.rdbuf()->pubsetbuf(reinterpret_cast<char*>(buffer.data()), buffer.size());
    }

    stream_.open(filename_.c_str(), mode);
    pos_ = stream_.tellg();

    assert(stream_.tellp() == pos_);
}

int_type BasicFileStream::peek() noexcept
{
    stream_.seekg(pos_);
    return stream_.peek();
}

int_type BasicFileStream::get() noexcept
{
    stream_.seekg(pos_);
    int_type result = stream_.get();
    if (stream_.good()) {
        pos_ += 1;
    }
    return result;
}

pos_type BasicFileStream::tell() noexcept
{
    return pos_;
}

void BasicFileStream::seek(pos_type const pos) noexcept
{
    pos_ = pos;
}

void BasicFileStream::seek(off_type const off, Origin const dir) noexcept
{
    std::ios_base::seekdir sd = helper::ios_base_adapter::ToSeekdir(dir);
    pos_type savedpos = pos_;
    stream_.seekp(pos_);
    stream_.seekp(off, sd);
    pos_ = stream_.tellp();
    if (!stream_.good()) {
        pos_ = savedpos;
    }
}

bool BasicFileStream::good() const noexcept
{
    return stream_.good();
}

bool BasicFileStream::eof() const noexcept
{
    return stream_.eof();
}

bool BasicFileStream::fail() const noexcept
{
    return stream_.fail();
}

bool BasicFileStream::bad() const noexcept
{
    return stream_.bad();
}

void BasicFileStream::clear() noexcept
{
    return stream_.clear();
}

pos_type BasicFileStream::read(char* const s, std::size_t const n) noexcept
{
    stream_.seekg(pos_);
    auto const old_pos = pos_;
    stream_.read(s, n);
    if (stream_.eof() || stream_.fail()) {
        pos_type charsRead = stream_.gcount();
        pos_ = old_pos + charsRead;
        return charsRead;
    }
    pos_ = stream_.tellg();
    return pos_ - old_pos;
}

pos_type BasicFileStream::getline(char* const s, std::size_t const n, char const delim) noexcept
{
    stream_.seekg(pos_);
    auto const old_pos = pos_;
    stream_.getline(s, n, delim);
    if (stream_.eof() || stream_.fail()) {
        pos_type charsRead = stream_.gcount();
        pos_ = old_pos + charsRead;
        return charsRead;
    }
    pos_ = stream_.tellg();
    return pos_ - old_pos;
}

void BasicFileStream::read(ara::core::String& string) noexcept
{
    std::string read;

    stream_.seekg(pos_);
    stream_ >> read;
    pos_ = stream_.tellg();

    ara::core::String s(read.begin(), read.end());
    string.swap(s);
}

pos_type BasicFileStream::write(char const* const s, std::size_t const n) noexcept
{
    auto const old_pos = pos_;

    stream_.seekp(pos_);
    stream_.write(s, n);
    pos_ = stream_.tellp();

    if (stream_.fail() || stream_.bad()) {
        return 0;
    }

    return pos_ - old_pos;
}

void BasicFileStream::write(ara::core::StringView string) noexcept
{
    stream_.seekp(pos_);
    stream_ << string;
    pos_ = stream_.tellp();
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
Result<void> BasicFileStream::flush() noexcept
{
    stream_.seekp(pos_);
    stream_ << std::flush;
    pos_ = stream_.tellp();

    if (stream_.fail()) {
        logger().LogError() << "Flush of stream <" << filename_ << "> failed";
        return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
    }
    return Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
Result<void> BasicFileStream::fsync() noexcept
{
    auto flushed = flush();
    if (!flushed) {
        return flushed;
    }

    std::int32_t result = 0;
#if defined(_POSIX_SYNCHRONIZED_IO)
    auto fd = open(filename_.c_str(), O_APPEND);
    result = fdatasync(fd);
    close(fd);
#else
    auto fd = fopen(filename_.c_str(), "a");
    result = fflush(fd);
    fclose(fd);
#endif  // defined(_POSIX_SYNCHRONIZED_IO)
    if (result != 0) {
        logger().LogError() << "Sync of stream <" << filename_ << "> failed";
        return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
    }
    return Result<void>::FromValue();
}

}  // namespace per
}  // namespace ara
