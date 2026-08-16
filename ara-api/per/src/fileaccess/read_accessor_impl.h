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

#ifndef ARA_PER_FILEACCESS_READ_ACCESSOR_IMPL_H_
#define ARA_PER_FILEACCESS_READ_ACCESSOR_IMPL_H_

#include <memory>
#include <fstream>
#include <list>

#include "ara/core/result.h"
#include "ara/core/string.h"
#include "ara/core/string_view.h"

#include "ara/per/read_accessor.h"
#include "ara/per/fileaccess/per_managed_physical_file.h"

#include "file_stream.h"

namespace ara
{
namespace per
{

/// @brief The ReadAccessorImpl class implementation ReadAccessor interface for reading from given file
class ReadAccessorImpl : public ReadAccessor
{
public:
    /// @brief Constructor for ReadAccessor.
    ///
    /// @uptrace{SWS_PER_00461, 0000000000000000000000000000000000000000}
    ReadAccessorImpl() = default;

    ~ReadAccessorImpl() override;

    /// @brief Move constructor for ReadAccessor.
    ///
    /// @uptrace{SWS_PER_00413, dfa8de682adbe4fafe3b22cd85915afd20d7cc0c}
    /// @threadsafety{re-entrant}
    /// @param[in] ra The ReadAccessor object to be moved.
    ReadAccessorImpl(ReadAccessorImpl&& ra) noexcept = delete;

    /// @brief The copy constructor for ReadAccessor shall not be used.
    ///
    /// @uptrace{SWS_PER_00415, dcfa401f9292299d3aa0c4fa8a1919893deaf0db}
    ReadAccessorImpl(const ReadAccessorImpl&) = delete;

    /// @brief Initialize an object for reading from given file.
    ///
    /// @param stream stream to operate
    ara::core::Result<void> Init(std::shared_ptr<IFileStream> stream);

    /// @brief Move assignment operator for ReadAccessor.
    ///
    /// @uptrace{SWS_PER_00414, c5f77c02745daabaccf06f4607e6cd191c6235ad}
    /// @threadsafety{re-entrant}
    /// @param[in] ra The ReadAccessor object to be moved.
    /// @returns The moved ReadAccessor object.
    ReadAccessorImpl& operator=(ReadAccessorImpl&& ra) & noexcept = delete;

    /// @brief The copy assignment operator for ReadAccessor shall not be used.
    ///
    /// @uptrace{SWS_PER_00416, d2a521aa15934c0534ba4b9b623256306ac67ccf}
    ReadAccessorImpl& operator=(const ReadAccessorImpl&) = delete;

    ara::core::Result<ara::core::String> ReadLine(char const delimiter) noexcept override;
    uint64_t GetPosition() const noexcept override;
    ara::core::Result<void> SetPosition(uint64_t position) noexcept override;
    ara::core::Result<uint64_t> MovePosition(Origin origin, int64_t offset) noexcept override;
    ara::core::Result<ara::core::String> ReadText(uint64_t n) noexcept override;
    ara::core::Result<char> PeekChar() const noexcept override;
    ara::core::Result<char> GetChar() noexcept override;
    ara::core::Result<ara::core::Byte> PeekByte() const noexcept override;
    ara::core::Result<ara::core::Byte> GetByte() noexcept override;
    ara::core::Result<ara::core::String> ReadText() noexcept override;
    ara::core::Result<ara::core::Vector<ara::core::Byte>> ReadBinary() noexcept override;
    ara::core::Result<ara::core::Vector<ara::core::Byte>> ReadBinary(uint64_t n) noexcept override;
    uint64_t GetSize() const noexcept override;

    bool good() const noexcept override;
    bool IsEof() const noexcept override;
    bool fail() const noexcept override;
    bool bad() const noexcept override;
    bool operator!() const noexcept override;
    explicit operator bool() const noexcept override;
    void clear() noexcept override;

private:
    /// @brief The underlying file stream
    std::shared_ptr<IFileStream> stream_;
};

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_FILEACCESS_READ_ACCESSOR_IMPL_H_
