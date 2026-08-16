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

#ifndef ARA_PER_READ_WRITE_ACCESSOR_IMPL_H_
#define ARA_PER_READ_WRITE_ACCESSOR_IMPL_H_

#include <fstream>
#include <functional>
#include <list>

#include "ara/per/read_write_accessor.h"
#include "ara/core/result.h"
#include "ara/core/string.h"
#include "ara/core/string_view.h"

#include "file_stream.h"

namespace ara
{
namespace per
{

///
/// @brief The ReadWriteAccessorImpl class implementation ReadWriteAccessor interface for reading/writing in given file
///
///
class ReadWriteAccessorImpl : public ReadWriteAccessor
{
public:
    using fsync_callback_t = std::function<ara::core::Result<void>()>;

    /// @brief Trivial default constructor
    ///
    /// @uptrace{SWS_PER_00462, 0000000000000000000000000000000000000000}
    ReadWriteAccessorImpl() = default;

    /// @brief Destroy given ReadAccessor object.
    ~ReadWriteAccessorImpl() override;

    /// @brief Move constructor for ReadWriteAccessor.
    ///
    /// @param[in] rwa The ReadWriteAccessor object to be moved.
    ReadWriteAccessorImpl(ReadWriteAccessorImpl&& rwa) noexcept = delete;

    /// @brief The copy constructor for ReadWriteAccessor shall not be used.
    ///
    ReadWriteAccessorImpl(const ReadWriteAccessorImpl&) = delete;

    /// @brief Create an object for reading and writing from given file.
    ///
    /// @param stream stream to operate
    /// @param fsyncCallback optional callback to call after fsync()
    ara::core::Result<void> Init(std::shared_ptr<IFileStream> stream, fsync_callback_t fsyncCallback = {});

    /// @brief Move assignment operator for ReadWriteAccessor.
    ///
    /// @param[in] rwa The ReadWriteAccessor object to be moved.
    /// @returns The moved ReadWriteAccessor object.
    ReadWriteAccessorImpl& operator=(ReadWriteAccessorImpl&& rwa) & noexcept = delete;

    /// @brief The copy assignment operator for ReadWriteAccessor shall not be used.
    ///
    ReadWriteAccessorImpl& operator=(const ReadWriteAccessorImpl&) = delete;

    ReadWriteAccessor& operator<<(ara::core::StringView s) noexcept override;
    ReadWriteAccessor& operator<<(ReadWriteAccessor& (*op)(ReadWriteAccessor&)) noexcept override;
    void flush() noexcept override;
    ara::core::Result<void> SyncToFile() noexcept override;
    ara::core::Result<void> SetFileSize(std::uint64_t size) noexcept override;
    ara::core::Result<ara::core::String> ReadLine(char const delimiter) noexcept override;

    uint64_t GetPosition() const noexcept override;
    ara::core::Result<void> SetPosition(uint64_t position) noexcept override;
    ara::core::Result<uint64_t> MovePosition(Origin origin, int64_t offset) noexcept override;
    ara::core::Result<ara::core::String> ReadText(uint64_t n) noexcept override;
    ara::core::Result<void> WriteText(ara::core::StringView s) noexcept override;
    ara::core::Result<char> PeekChar() const noexcept override;
    ara::core::Result<char> GetChar() noexcept override;
    ara::core::Result<ara::core::Byte> PeekByte() const noexcept override;
    ara::core::Result<ara::core::Byte> GetByte() noexcept override;
    ara::core::Result<ara::core::String> ReadText() noexcept override;
    ara::core::Result<ara::core::Vector<ara::core::Byte>> ReadBinary() noexcept override;
    ara::core::Result<ara::core::Vector<ara::core::Byte>> ReadBinary(uint64_t n) noexcept override;
    ara::core::Result<void> WriteBinary(ara::core::Span<const ara::core::Byte> b) noexcept override;
    uint64_t GetSize() const noexcept override;

    bool good() const noexcept override;
    bool IsEof() const noexcept override;
    bool fail() const noexcept override;
    bool bad() const noexcept override;
    bool operator!() const noexcept override;
    explicit operator bool() const noexcept override;
    void clear() noexcept override;
    static bool IsFileOpen(ara::core::StringView);

private:
    /// @brief The underlying file stream
    std::shared_ptr<IFileStream> stream_;
    fsync_callback_t fsyncCallback_;
};

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_READ_WRITE_ACCESSOR_IMPL_H_
