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

#ifndef ARA_PER_FILEACCESS_CRC_FILE_STREAM_DECORATOR_H_
#define ARA_PER_FILEACCESS_CRC_FILE_STREAM_DECORATOR_H_

#include "file_stream_decorator.h"
#include "checksum_calculator.h"

#include "ara/core/string.h"
#include "ara/core/string_view.h"

#include <memory>

namespace ara
{
namespace per
{

class CrcFileStreamDecorator : public FileStreamDecorator
{
public:
    CrcFileStreamDecorator(std::shared_ptr<IFileStream> stream, ara::core::StringView crcFilename)
        : FileStreamDecorator(stream)
        , crcFilename_(crcFilename)
    { }

    ara::core::Result<void> IsReady() const noexcept override;
    ara::core::Result<void> flush() noexcept override;
    ara::core::Result<void> fsync() noexcept override;

private:
    ara::core::String crcFilename_;

    ara::core::Result<void> CheckCrc() const noexcept;
    ara::core::Result<void> WriteCrc() const noexcept;
    bool IsEmpty(ara::core::StringView path) const noexcept;
    bool IsExist(ara::core::StringView path) const noexcept;
};

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_FILEACCESS_CRC_FILE_STREAM_DECORATOR_H_
