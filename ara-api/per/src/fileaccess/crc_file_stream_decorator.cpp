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

#include "crc_file_stream_decorator.h"
#include "checksum_calculator.h"

#include "ara/per/per_error_domain.h"

#include "ara/core/result.h"

#include "ara/per/utility/logging.h"

#include <boost/filesystem.hpp>
#include <algorithm>

namespace fs = boost::filesystem;
using boost::system::error_code;
using ara::core::Result;
using ara::core::String;
using ara::per::utility::logger;

namespace ara
{
namespace per
{

ara::core::Result<void> CrcFileStreamDecorator::IsReady() const noexcept
{
    auto checkRes = CheckCrc();

    if (!checkRes) {
        return checkRes;
    }

    return FileStreamDecorator::IsReady();
}

ara::core::Result<void> CrcFileStreamDecorator::flush() noexcept
{
    auto flushRes = FileStreamDecorator::flush();

    if (!flushRes) {
        return flushRes;
    }

    return WriteCrc();
}

ara::core::Result<void> CrcFileStreamDecorator::fsync() noexcept
{
    auto fsyncRes = FileStreamDecorator::fsync();

    if (!fsyncRes) {
        return fsyncRes;
    }

    return WriteCrc();
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00539, 467ae6f67d07f955f46323e81168d29ca9885e00}
ara::core::Result<void> CrcFileStreamDecorator::CheckCrc() const noexcept
{
    if (!IsExist(stream_->GetPath())) {
        logger().LogError() << "File <" << stream_->GetPath() << "> does not exist";
        return ara::core::Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
    }

    if (!IsExist(crcFilename_)) {
        // if target file is empty and there is no crc file, then there is a newly created file -> check passed
        if (IsEmpty(stream_->GetPath())) {
            return {};
        }

        // if there is no crc file -> check failed
        logger().LogError() << "Crc file <" << crcFilename_ << "> does not exist";
        return ara::core::Result<void>::FromError(PerErrc::kIntegrityCorrupted);
    }

    // if crc is wrong -> check failed
    auto calculatedCrcRes = utils::CalculateCRCForFile(stream_->GetPath());
    auto loadedCrcRes = utils::LoadCRCForFile(crcFilename_);

    if (!calculatedCrcRes) {
        return ara::core::Result<void>(calculatedCrcRes.Error());
    }

    if (!loadedCrcRes) {
        return ara::core::Result<void>(loadedCrcRes.Error());
    }
    if (loadedCrcRes.Value() != calculatedCrcRes.Value()) {
        logger().LogError() << "Crc check for file <" << stream_->GetPath() << "> with crc file <" << crcFilename_
                            << "> failed";
    }
    return loadedCrcRes.Value() == calculatedCrcRes.Value() ? Result<void>::FromValue()
                                                            : Result<void>::FromError(PerErrc::kIntegrityCorrupted);
}

ara::core::Result<void> CrcFileStreamDecorator::WriteCrc() const noexcept
{
    auto calculatedCrcRes = utils::CalculateCRCForFile(stream_->GetPath());
    if (!calculatedCrcRes) {
        return ara::core::Result<void>(calculatedCrcRes.Error());
    }

    return utils::StoreCRCForFile(crcFilename_, calculatedCrcRes.Value());
}

bool CrcFileStreamDecorator::IsEmpty(ara::core::StringView path) const noexcept
{
    return fs::file_size(ara::core::String(path).c_str()) == 0;
}

bool CrcFileStreamDecorator::IsExist(ara::core::StringView path) const noexcept
{
    error_code error;
    auto info = fs::status(ara::core::String(path).c_str(), error);
    return fs::exists(info) && fs::is_regular_file(info);
}

}  // namespace per
}  // namespace ara
