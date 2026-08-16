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

#include "read_accessor_impl.h"
#include "std_ios_base_adapter.h"
#include "accessor_file_registry.h"
#include "ara/per/per_error_domain.h"
#include "ara/per/utility/logging.h"

using ara::core::Result;
using ara::core::String;
using ara::per::utility::logger;

namespace ara
{
namespace per
{

ReadAccessorImpl::~ReadAccessorImpl()
{
    if (stream_) {
        ReleaseFileName(stream_->GetPath());
    }
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00546, 073aab732a4508ce93b38114ffbcf96477d5d9eb}
ara::core::Result<void> ReadAccessorImpl::Init(std::shared_ptr<IFileStream> stream)
{
    if (!TryLockFileName(stream->GetPath())) {
        logger().LogError() << "File <" << stream->GetPath() << "> is still busy";
        return Result<void>::FromError(PerErrc::kResourceBusy);
    }

    if (stream->good()) {
        stream_ = stream;
        return Result<void>::FromValue();
    }
    logger().LogError() << "File stream <" << stream->GetPath() << "> is not in good state";
    return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00541, cc1494b54cd5b823ac83725a9e37fded152a7c58}
ara::core::Result<ara::core::String> ReadAccessorImpl::ReadLine(char const delimiter) noexcept
{
    using result_t = ara::core::Result<ara::core::String>;
    if (IsEof()) {
        logger().LogError() << "File position of file <" << stream_->GetPath() << "> is at end of file";
        return result_t::FromError(PerErrc::kIsEof);
    } else if (stream_->fail()) {
        logger().LogError() << "File stream <" << stream_->GetPath() << "> is not in good state";
        return result_t::FromError(PerErrc::kPhysicalStorageFailure);
    } else if (stream_->good()) {
        ara::core::Vector<char> result;
        int_type readResult;
        while (!IsEof() && ((readResult = stream_->get()) != delimiter)) {
            result.push_back(static_cast<char>(readResult));
            stream_->clear();
        }
        return result_t::FromValue(String(result.begin(), result.end()));
    } else {
        return result_t::FromError(PerErrc::kValidationFailed);
    }
}

uint64_t ReadAccessorImpl::GetPosition() const noexcept
{
    return static_cast<uint64_t>(stream_->tell());
}

/// Set the position in byte in the file from start
ara::core::Result<void> ReadAccessorImpl::SetPosition(uint64_t position) noexcept
{
    using result_t = Result<void>;
    if (position <= GetSize()) {
        stream_->seek(position);
        return result_t::FromValue();
    } else {
        logger().LogError() << "Requested file position <" << position
                            << "> is out of valid range. The expected range for file <" << stream_->GetPath()
                            << "> is 0 - <" << GetSize() << ">";
        return result_t::FromError(PerErrc::kInvalidPosition);
    }
}

/// Set the position in byte in the file in relation to the current position
ara::core::Result<uint64_t> ReadAccessorImpl::MovePosition(Origin origin, int64_t offset) noexcept
{
    using result_t = Result<uint64_t>;

    int64_t newposition = 0;
    switch (origin) {
    case Origin::kBeginning:
        newposition = 0 + offset;
        break;
    case Origin::kCurrent:
        newposition = GetPosition() + offset;
        break;
    case Origin::kEnd:
        newposition = GetSize() + offset;
        break;
    default:
        break;
    }
    if (newposition > static_cast<int64_t>(GetSize()) || newposition < 0) {
        logger().LogError() << "Requested file position <" << newposition
                            << "> is out of valid range. The expected range for file <" << stream_->GetPath()
                            << "> is 0 - <" << GetSize() << ">";
        return result_t::FromError(PerErrc::kInvalidPosition);
    }
    stream_->seek(offset, origin);
    return result_t::FromValue(GetPosition());
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00541, cc1494b54cd5b823ac83725a9e37fded152a7c58}
/// Read n characters into a String
ara::core::Result<ara::core::String> ReadAccessorImpl::ReadText(uint64_t n) noexcept
{
    using result_t = Result<String>;
    if (IsEof()) {
        logger().LogError() << "File position of file <" << stream_->GetPath() << "> is at end of file";
        return result_t::FromError(PerErrc::kIsEof);
    }
    if (stream_->fail()) {
        logger().LogError() << "File stream <" << stream_->GetPath() << "> is not in good state";
        return result_t::FromError(PerErrc::kPhysicalStorageFailure);
    } else if (stream_->good()) {
        ara::core::Vector<char> result;
        int_type readResult;
        uint64_t charactersRead = 0;
        while (!IsEof() && charactersRead < n) {
            readResult = stream_->get();
            result.push_back(static_cast<char>(readResult));
            charactersRead++;
            stream_->clear();
        }
        return result_t::FromValue(String(result.begin(), result.end()));
    } else {
        return result_t::FromError(PerErrc::kValidationFailed);
    }
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00541, cc1494b54cd5b823ac83725a9e37fded152a7c58}
ara::core::Result<char> ReadAccessorImpl::PeekChar() const noexcept
{
    using result_t = Result<char>;
    if (stream_->fail()) {
        logger().LogError() << "File stream <" << stream_->GetPath() << "> is in fail state";
        return result_t::FromError(PerErrc::kPhysicalStorageFailure);
    }
    if (!stream_->good()) {
        return result_t::FromError(PerErrc::kValidationFailed);
    }
    stream_->clear();
    if (IsEof()) {
        logger().LogError() << "File position of file <" << stream_->GetPath() << "> is at end of file";
        return result_t::FromError(PerErrc::kIsEof);
    }
    auto result = stream_->peek();
    return result_t::FromValue(static_cast<char>(result));
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00541, cc1494b54cd5b823ac83725a9e37fded152a7c58}
ara::core::Result<char> ReadAccessorImpl::GetChar() noexcept
{
    using result_t = Result<char>;
    if (stream_->fail()) {
        logger().LogError() << "File stream <" << stream_->GetPath() << "> is in fail state";
        return result_t::FromError(PerErrc::kPhysicalStorageFailure);
    }
    if (!stream_->good()) {
        return result_t::FromError(PerErrc::kValidationFailed);
    }
    auto result = stream_->get();
    stream_->clear();
    if (IsEof()) {
        logger().LogError() << "File position of file <" << stream_->GetPath() << "> is at end of file";
        return result_t::FromError(PerErrc::kIsEof);
    }
    return result_t::FromValue(static_cast<char>(result));
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00541, cc1494b54cd5b823ac83725a9e37fded152a7c58}
ara::core::Result<ara::core::Byte> ReadAccessorImpl::PeekByte() const noexcept
{
    using result_t = Result<ara::core::Byte>;
    if (stream_->fail()) {
        logger().LogError() << "File stream <" << stream_->GetPath() << "> is in fail state";
        return result_t::FromError(PerErrc::kPhysicalStorageFailure);
    }
    if (!stream_->good()) {
        return result_t::FromError(PerErrc::kValidationFailed);
    }
    stream_->clear();
    if (IsEof()) {
        logger().LogError() << "File position of file <" << stream_->GetPath() << "> is at end of file";
        return result_t::FromError(PerErrc::kIsEof);
    }
    auto result = stream_->peek();
    return result_t::FromValue(ara::core::Byte(result));
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00541, cc1494b54cd5b823ac83725a9e37fded152a7c58}
ara::core::Result<ara::core::Byte> ReadAccessorImpl::GetByte() noexcept
{
    using result_t = Result<ara::core::Byte>;
    if (stream_->fail()) {
        logger().LogError() << "File stream <" << stream_->GetPath() << "> is in fail state";
        return result_t::FromError(PerErrc::kPhysicalStorageFailure);
    }
    if (!stream_->good()) {
        return result_t::FromError(PerErrc::kValidationFailed);
    }
    auto result = stream_->get();
    stream_->clear();
    if (IsEof()) {
        logger().LogError() << "File position of file <" << stream_->GetPath() << "> is at end of file";
        return result_t::FromError(PerErrc::kIsEof);
    }
    return result_t::FromValue(ara::core::Byte(result));
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00541, cc1494b54cd5b823ac83725a9e37fded152a7c58}
ara::core::Result<ara::core::String> ReadAccessorImpl::ReadText() noexcept
{
    using result_t = Result<String>;
    if (IsEof()) {
        logger().LogError() << "File position of file <" << stream_->GetPath() << "> is at end of file";
        return result_t::FromError(PerErrc::kIsEof);
    }
    if (stream_->fail()) {
        logger().LogError() << "File stream <" << stream_->GetPath() << "> is not in good state";
        return result_t::FromError(PerErrc::kPhysicalStorageFailure);
    } else if (stream_->good()) {
        ara::core::Vector<char> result;
        int_type readResult;
        while (!IsEof()) {
            readResult = stream_->get();
            result.push_back(static_cast<char>(readResult));
            stream_->clear();
        }
        return result_t::FromValue(String(result.begin(), result.end()));
    } else {
        return result_t::FromError(PerErrc::kValidationFailed);
    }
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00541, cc1494b54cd5b823ac83725a9e37fded152a7c58}
ara::core::Result<ara::core::Vector<ara::core::Byte>> ReadAccessorImpl::ReadBinary() noexcept
{
    using result_t = ara::core::Result<ara::core::Vector<ara::core::Byte>>;

    if (IsEof()) {
        logger().LogError() << "File position of file <" << stream_->GetPath() << "> is at end of file";
        return result_t::FromError(PerErrc::kIsEof);
    }
    if (stream_->fail()) {
        logger().LogError() << "File stream <" << stream_->GetPath() << "> is not in good state";
        return result_t::FromError(PerErrc::kPhysicalStorageFailure);
    } else if (stream_->good()) {
        ara::core::Vector<ara::core::Byte> result;
        int_type readResult;
        while (!IsEof()) {
            readResult = stream_->get();
            result.push_back(ara::core::Byte(readResult));
            stream_->clear();
        }
        return result_t::FromValue(result);
    } else {
        return result_t::FromError(PerErrc::kValidationFailed);
    }
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00541, cc1494b54cd5b823ac83725a9e37fded152a7c58}
ara::core::Result<ara::core::Vector<ara::core::Byte>> ReadAccessorImpl::ReadBinary(uint64_t n) noexcept
{
    using result_t = ara::core::Result<ara::core::Vector<ara::core::Byte>>;

    if (IsEof()) {
        logger().LogError() << "File position of file <" << stream_->GetPath() << "> is at end of file";
        return result_t::FromError(PerErrc::kIsEof);
    }
    if (stream_->fail()) {
        logger().LogError() << "File stream <" << stream_->GetPath() << "> is not in good state";
        return result_t::FromError(PerErrc::kPhysicalStorageFailure);
    } else if (stream_->good()) {
        ara::core::Vector<ara::core::Byte> bytevec;
        int_type readResult;
        uint64_t bytesRead = 0;
        while (!IsEof() && bytesRead < n) {
            readResult = stream_->get();
            bytevec.push_back(ara::core::Byte(readResult));
            bytesRead++;
            stream_->clear();
        }
        return result_t::FromValue(bytevec.begin(), bytevec.end());
    } else {
        return result_t::FromError(PerErrc::kValidationFailed);
    }
}

uint64_t ReadAccessorImpl::GetSize() const noexcept
{
    pos_type savedpos = GetPosition();
    stream_->seek(0, Origin::kEnd);
    uint64_t result = GetPosition();
    stream_->seek(savedpos);
    return result;
}

/// no error happened
bool ReadAccessorImpl::good() const noexcept
{
    return stream_->good();
}

/// end of file reached
bool ReadAccessorImpl::IsEof() const noexcept
{
    if (GetPosition() == GetSize()) {
        return true;
    }
    return false;
}

/// error during operation
bool ReadAccessorImpl::fail() const noexcept
{
    return stream_->fail();
}

/// read/writing error in i/o operation
bool ReadAccessorImpl::bad() const noexcept
{
    return stream_->bad();
}

/// synonym of fail()
bool ReadAccessorImpl::operator!() const noexcept
{
    return stream_->fail() || stream_->bad();
}

/// synonym of !fail()
ReadAccessorImpl::operator bool() const noexcept
{
    return !fail();
}

/// clear error flags
void ReadAccessorImpl::clear() noexcept
{
    stream_->clear();
}

}  // namespace per
}  // namespace ara
