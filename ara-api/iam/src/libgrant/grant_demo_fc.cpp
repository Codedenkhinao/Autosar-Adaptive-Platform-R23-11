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
#include "ara/iam/ifc/grant/grant_demo_fc.h"
#include "ara/iam/ifc/grant/grant_constants.h"
#include "ara/core/string.h"

namespace ara
{
namespace iam
{
namespace ifc
{
namespace grant
{
const char* GrantDemoFC::kTypeStr = "GrantDemoFC";

GrantDemoFC::GrantDemoFC()
    : GrantProcess(GrantDemoFC::kGrantType)
    , demoFile_(ara::core::nullopt)
{ }

GrantDemoFC::GrantDemoFC(const ara::exec::ProcessSpecifier& process, const ara::core::InstanceSpecifier demoFile)
    : GrantProcess(GrantDemoFC::kGrantType, process)
    , demoFile_(demoFile)
{ }

GrantDemoFC& GrantDemoFC::operator=(const GrantDemoFC& other)
{
    GrantProcess::operator=(other);
    demoFile_ = other.demoFile_;
    return *this;
}

GrantDemoFC& GrantDemoFC::operator=(GrantDemoFC&& other)
{
    if (this != &other) {
        GrantProcess::operator=(std::move(other));
        demoFile_ = std::move(other.demoFile_);
    }
    return *this;
}

bool GrantDemoFC::operator==(const GrantDemoFC& other) const
{
    return (GrantProcess::operator==(other) && this->demoFile_ == other.demoFile_);
}

ara::core::Result<std::size_t> GrantDemoFC::Write(char* buf, const std::size_t buf_length) const
{
    return this->SerializeWrite(buf, buf_length);
}

ara::core::Result<std::size_t> GrantDemoFC::SerializeWrite(char* buf, const std::size_t buf_length) const
{
    using res = ara::core::Result<std::size_t>;

    std::size_t buf_length_remaining = buf_length;

    // Write Header
    // Value of buf_length_remaining and buf will be modified by SerializeWriteHeader
    const ara::core::Result<std::size_t> resHeader = Grant::SerializeWriteHeader(buf, buf_length_remaining);

    if (!resHeader.HasValue()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    // Write own data
    Poco::Buffer<char> buffer(buf, buf_length_remaining);
    Poco::BasicMemoryBinaryWriter<char> writer(buffer);

    if (!this->Serialize(writer).HasValue()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }
    return writer.stream().charsWritten() + resHeader.Value();
}

ara::core::Result<void> GrantDemoFC::Serialize(Poco::BasicMemoryBinaryReader<char>& reader)
{
    using res = ara::core::Result<void>;

    if (!GrantProcess::Serialize(reader).HasValue()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    std::string demoFileStr;
    reader >> demoFileStr;

    if (!reader.good()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    const ara::core::Result<ara::core::InstanceSpecifier> demoFileInstance
        = ara::core::InstanceSpecifier::Create(demoFileStr.c_str());

    if (!demoFileInstance.HasValue()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    this->demoFile_ = *demoFileInstance;
    return res::FromValue();
}

ara::core::Result<void> GrantDemoFC::Serialize(Poco::BasicMemoryBinaryWriter<char>& writer) const
{
    using res = ara::core::Result<void>;

    if (!GrantProcess::Serialize(writer).HasValue()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    if (!this->demoFile_.has_value()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    const std::string demoFileStr(ara::core::String(this->demoFile_->ToString()).c_str());
    writer << demoFileStr;

    if (!writer.good()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    return res::FromValue();
}

ara::core::Result<GrantDemoFC> GrantDemoFC::SerializeRead(const char* buf,
    const std::size_t buf_length,
    std::size_t* bytes_read)
{
    using res = ara::core::Result<GrantDemoFC>;

    if (bytes_read) {
        *bytes_read = 0;
    }

    const ara::core::Result<std::pair<EGrantType, std::size_t>> resHeader = Grant::SerializeReadHeader(buf, buf_length);

    if (!resHeader.HasValue()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    if (resHeader->first != GrantDemoFC::kGrantType) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    GrantDemoFC result;
    Poco::Buffer<char> buffer(buf + resHeader->second, buf_length - resHeader->second);
    Poco::BasicMemoryBinaryReader<char> reader(buffer);

    if (!result.Serialize(reader).HasValue()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    if (bytes_read) {
        *bytes_read = (buf_length - static_cast<std::size_t>(reader.available()));
    }

    return result;
}

ara::core::Result<GrantDemoFC> GrantDemoFC::ParseJson(const apd::manifestreader::ManifestNode& grantNode)
{
    using res = ara::core::Result<GrantDemoFC>;

    // Expected entries
    // "type": "DemoFCGrant",
    // "DemoFile": "DemoFile/Object/42"

    // Check if the "type" (Grant::kJsonTypeAttributeName) is set to "GrantDemoFC" (GrantDemoFC::kTypeStr)
    const auto grantType = grantNode.GetValue<ara::core::String>(grant::Grant::kJsonTypeAttributeName);
    if (!grantType.HasValue() || grantType.Value() != GrantDemoFC::kTypeStr) {
        return ara::core::Result<GrantDemoFC>::FromError(
            ara::iam::ifc::grant::GrantSerializationErrc::kInvalidArgument);
    }

    // Parse the grant
    GrantDemoFC result;

    // Parse the data from the vase class.
    // If the data is not correct and/or parts are missing the created
    // GrantDemoFC instance shall not be returned.
    ara::core::Result<void> resultBaseClass = result.GrantProcess::ParseJson(grantNode);
    if (!resultBaseClass.HasValue()) {
        return res::FromError(resultBaseClass.Error());
    }

    // Parse the additional attributes from this class
    // If the data is not correct and/or parts are missing the created
    // GrantDemoFC instance shall not be returned.
    const auto demoFileStr = grantNode.GetValue<ara::core::String>("DemoFile");
    if (!demoFileStr.HasValue()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    ara::core::Result<ara::core::InstanceSpecifier> demoFile
        = ara::core::InstanceSpecifier::Create(demoFileStr.Value());

    if (!demoFile.HasValue()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }
    result.demoFile_ = std::move(demoFile).Value();

    // Parsing completed
    return result;
}

std::int32_t GrantDemoFC::Compare(const Grant& other) const
{
    // Compare base class
    const std::int32_t cmpType = this->GrantProcess::Compare(other);
    if (0 != cmpType) {
        return cmpType;
    }

    // If the comparision of the base class returns zero, then both instances
    // of other and *this can be dynamically casted to the current class (GrantDemoFC).
    //
    // If cmpType is nonzero, *this and other may be of the same type, but the comparison
    // of the base class already allowed some sort of order.

    // -> Compare GrantDemoFC
    const GrantDemoFC& otherGrantDemoFC = dynamic_cast<const GrantDemoFC&>(other);
    if (this->demoFile_ < otherGrantDemoFC.demoFile_) {
        return -1;
    }

    if (otherGrantDemoFC.demoFile_ < this->demoFile_) {
        return +1;
    }

    return 0;
}

ara::core::String GrantDemoFC::ToString() const
{
    ara::core::String result;
    result += "GrantDemoFC - ";

    result += GrantProcess::ToStringInternal();

    if (this->demoFile_.has_value()) {
        result += "; DemoFile=\"";
        result += this->demoFile_->ToString();
        result += "\"";
    }
    return result;
}

}  // namespace grant
}  // namespace ifc
}  // namespace iam
}  // namespace ara
