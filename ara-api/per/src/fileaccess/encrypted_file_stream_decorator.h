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

#ifndef ARA_PER_FILEACCESS_ENCRYPTED_FILE_STREAM_DECORATOR_H_
#define ARA_PER_FILEACCESS_ENCRYPTED_FILE_STREAM_DECORATOR_H_

#include "file_stream_decorator.h"

#include "ara/core/string.h"
#include "ara/core/string_view.h"

#include <memory>

namespace ara
{
namespace per
{

///
/// @uptrace{SWS_PER_00210, 54938ccc959c6dab82c1e4ceab0043d9caabaecb}
///
/// @uptrace{SWS_PER_00211, 470c3927eacb6924af5ee1a348d664b89f12e6bd}
class EncryptedFileStreamDecorator : public FileStreamDecorator
{
public:
    EncryptedFileStreamDecorator(std::shared_ptr<IFileStream> stream, ara::core::StringView cypherParams)
        : FileStreamDecorator(stream)
        , cypherParams_(cypherParams)
    { }

    int_type peek() noexcept override;
    int_type get() noexcept override;

    pos_type read(char* const s, std::size_t const n) noexcept override;
    void read(ara::core::String& string) noexcept override;
    pos_type getline(char* const s, std::size_t const n, char const delim) noexcept override;

    pos_type write(char const* const s, std::size_t const n) noexcept override;
    void write(ara::core::StringView string) noexcept override;

private:
    ara::core::String cypherParams_;
};

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_FILEACCESS_ENCRYPTED_FILE_STREAM_DECORATOR_H_
