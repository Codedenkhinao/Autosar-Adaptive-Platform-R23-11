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
#include "checksum_calculator.h"
#include "ara/per/per_error_domain.h"
#include "ara/per/utility/logging.h"

#include "ara/core/string.h"
#include "apd/crc/buffer.h"
#include "apd/crc/crc.h"

#include <cstring>

using ara::core::Result;
using ara::core::String;
using ara::core::StringView;
using ara::per::utility::logger;

constexpr auto kCRCFileSuffix = ".crc";
constexpr auto kBufferSize = 1024;

namespace ara
{
namespace per
{
namespace utils
{

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
Result<std::uint32_t> CalculateCRCForFile(StringView filename)
{
    auto createRes = BasicFileStream::Create(filename, std::ios_base::in | std::ios_base::binary);

    if (!createRes) {
        logger().LogError() << "File stream for <" << filename << "> could not be created";
        return Result<std::uint32_t>::FromError(createRes.Error());
    }

    std::shared_ptr<IFileStream> file = createRes.Value();

    if (file->bad()) {
        logger().LogError() << "File stream for <" << filename << "> is in bad state";
        return Result<std::uint32_t>::FromError(PerErrc::kPhysicalStorageFailure);
    }

    char buffer[kBufferSize] = {};
    std::uint32_t checksum = apd::crc::CRC::startValueCrc32;

    for (bool isFirstCall = true; !file->eof(); isFirstCall = false) {
        if (auto read = file->read(buffer, kBufferSize)) {
            apd::crc::BufferView bufferView(reinterpret_cast<const std::uint8_t*>(buffer), read);
            checksum = apd::crc::CRC::CalculateCRC32(bufferView, isFirstCall, checksum);
        }
    }

    return ara::core::Result<std::uint32_t>::FromValue(checksum);
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
ara::core::Result<std::uint32_t> LoadCRCForFile(ara::core::StringView filename)
{
    auto createRes = BasicFileStream::Create(filename, std::ios_base::in);
    if (!createRes) {
        logger().LogError() << "File stream for <" << filename << "> could not be created";
        return Result<std::uint32_t>::FromError(createRes.Error());
    }
    std::shared_ptr<IFileStream> file = createRes.Value();

    if (file->fail()) {
        logger().LogError() << "File stream for <" << filename << "> is in fail state";
        return Result<std::uint32_t>::FromError(PerErrc::kPhysicalStorageFailure);
    }

    String crc;
    file->read(crc);

    return ara::core::Result<std::uint32_t>::FromValue(static_cast<std::uint32_t>(std::stoul(crc.c_str())));
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
ara::core::Result<void> StoreCRCForFile(ara::core::StringView filename, std::size_t crc)
{
    auto createRes = BasicFileStream::Create(filename, std::ios_base::out);

    if (!createRes) {
        logger().LogError() << "File stream for <" << filename << "> could not be created";
        return Result<void>::FromError(createRes.Error());
    }
    std::shared_ptr<IFileStream> file = createRes.Value();

    if (file->bad()) {
        logger().LogError() << "File stream for <" << filename << "> is in bad state";
        return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
    }

    file->write(String(std::to_string(crc)));
    file->fsync();

    return ara::core::Result<void>::FromValue();
}

String getCRCFileName(StringView filename)
{
    return String(filename) + kCRCFileSuffix;
}

bool isCRCFileName(StringView filename)
{
    const auto kSuffixSize = std::strlen(kCRCFileSuffix);
    return filename.size() < kSuffixSize ? false : filename.substr(filename.size() - kSuffixSize) == kCRCFileSuffix;
}

}  // namespace utils
}  // namespace per
}  // namespace ara
