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

#include "encrypted_file_stream_decorator.h"

#include "ara/core/result.h"

#include <algorithm>

namespace
{
char transformChar(char c)
{
    if (!std::isalpha(c))
        return c;

    return std::isupper(c) ? 'a' + 'z' - std::tolower(c) : 'A' + 'Z' - std::toupper(c);
}
}  // namespace

namespace ara
{
namespace per
{

int_type EncryptedFileStreamDecorator::peek() noexcept
{
    char c = static_cast<char>(FileStreamDecorator::peek());
    return static_cast<int_type>(transformChar(c));
}

int_type EncryptedFileStreamDecorator::get() noexcept
{
    char c = static_cast<char>(FileStreamDecorator::get());
    return static_cast<int_type>(transformChar(c));
}

pos_type EncryptedFileStreamDecorator::read(char* const s, std::size_t const n) noexcept
{
    ara::core::String data(n, 0);

    pos_type result = FileStreamDecorator::read(&(*data.begin()), n);
    std::transform(data.begin(), data.end(), s, transformChar);

    return result;
}

pos_type EncryptedFileStreamDecorator::getline(char* const s, std::size_t const n, char const delim) noexcept
{
    ara::core::Vector<char> data(n);
    pos_type result = FileStreamDecorator::getline(data.data(), n, transformChar(delim));
    std::transform(data.begin(), data.end(), s, transformChar);

    return result;
}

void EncryptedFileStreamDecorator::read(ara::core::String& string) noexcept
{
    FileStreamDecorator::read(string);
    std::transform(string.begin(), string.end(), string.begin(), transformChar);
}

pos_type EncryptedFileStreamDecorator::write(char const* const s, std::size_t const n) noexcept
{
    ara::core::String data(s, s + n);
    std::transform(data.begin(), data.end(), data.begin(), transformChar);

    return FileStreamDecorator::write(data.data(), data.length());
}

void EncryptedFileStreamDecorator::write(ara::core::StringView string) noexcept
{
    ara::core::String data(string);
    std::transform(data.begin(), data.end(), data.begin(), transformChar);

    FileStreamDecorator::write(data);
}

}  // namespace per
}  // namespace ara
