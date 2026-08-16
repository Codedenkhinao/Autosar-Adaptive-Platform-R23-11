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

#include "Poco/BinaryReader.h"
#include "Poco/BinaryWriter.h"
#include "ara/iam/ifc/grant/grant.h"

namespace ara
{
namespace iam
{
namespace ifc
{
namespace grant
{
const char* Grant::kJsonTypeAttributeName = "type";

Grant::Grant(const EGrantType kGrandType)
    : kGrandType_(kGrandType)
{ }

Grant::Grant(const Grant& other)
    : kGrandType_(other.kGrandType_)
{ }
Grant::Grant(Grant&& other)
    : kGrandType_(std::move(other.kGrandType_))
{ }

std::int32_t Grant::Compare(const Grant& other) const
{
    // Comare items by value of kGrandType_

    const std::underlying_type<EGrantType>::type thisGrant
        = static_cast<std::underlying_type<EGrantType>::type>(this->kGrandType_);

    const std::underlying_type<EGrantType>::type otherGrant
        = static_cast<std::underlying_type<EGrantType>::type>(other.kGrandType_);

    return (thisGrant == otherGrant ? 0 : (thisGrant < otherGrant ? -1 : +1));
}

ara::core::Result<std::size_t> Grant::SerializeWriteHeader(char*& buf, std::size_t& buf_length) const
{
    using res = ara::core::Result<std::size_t>;

    // Create a memory writer to write the bytes
    Poco::Buffer<char> buffer(buf, buf_length);
    Poco::BasicMemoryBinaryWriter<char> writer(buffer);

    writer << static_cast<std::underlying_type<EGrantType>::type>(this->kGrandType_);

    if (!writer.good()) {
        // Some error occurred
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    // Update the number of avaliable bytes
    const std::size_t charsWritten = writer.stream().charsWritten();
    buf += charsWritten;
    buf_length -= charsWritten;
    return charsWritten;
}

ara::core::Result<std::pair<EGrantType, std::size_t>> Grant::SerializeReadHeader(const char* buf,
    const std::size_t buf_length)
{
    using res = ara::core::Result<std::pair<EGrantType, std::size_t>>;

    // Create a memory reader to read the bytes
    Poco::Buffer<char> buffer(buf, buf_length);
    Poco::BasicMemoryBinaryReader<char> reader(buffer);

    std::underlying_type<EGrantType>::type value;
    reader >> value;

    if (!reader.good()) {
        // Some error occurred
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    // Update the number of used bytes
    const std::size_t bytes_read = (buf_length - static_cast<std::size_t>(reader.available()));
    return std::make_pair(static_cast<EGrantType>(value), bytes_read);
}

ara::core::Result<EGrantType> Grant::ParseGrantType(const char* buf, const std::size_t buf_length)
{
    using res = ara::core::Result<EGrantType>;
    ara::core::Result<std::pair<EGrantType, std::size_t>> resHeader = Grant::SerializeReadHeader(buf, buf_length);
    if (!resHeader.HasValue()) {
        return res::FromError(resHeader.Error());
    }
    return res::FromValue(resHeader.Value().first);
}

bool Grant::operator==(const Grant& other) const
{
    return (this->kGrandType_ == other.kGrandType_);
}

}  // namespace grant
}  // namespace ifc
}  // namespace iam
}  // namespace ara
