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
#include "ara/iam/ifc/grant/grant_process.h"
#include "ara/iam/ifc/grant/grant_constants.h"

namespace ara
{
namespace iam
{
namespace ifc
{
namespace grant
{

GrantProcess::GrantProcess(const EGrantType kGrandType)
    : Grant(kGrandType)
{ }

GrantProcess::GrantProcess(const EGrantType kGrandType, const ara::exec::ProcessSpecifier& process)
    : Grant(kGrandType)
    , process_(process)
{ }

GrantProcess& GrantProcess::operator=(const GrantProcess& other)
{
    // Base class has to ensure that the real class type
    // is identical to the type other. Assigning different
    // child classes of GrantProcess is not allowed.

    process_ = other.process_;
    return *this;
}

GrantProcess& GrantProcess::operator=(GrantProcess&& other)
{
    // Base class has to ensure that the real class type
    // is identical to the type other. Assigning different
    // child classes of GrantProcess is not allowed.

    if (this != &other) {
        process_ = std::move(other.process_);
    }
    return *this;
}

bool GrantProcess::operator==(const GrantProcess& other) const
{
    return (this->Grant::operator==(other) && this->process_ == other.process_);
}

std::int32_t GrantProcess::Compare(const Grant& other) const
{
    // Compare base class
    const std::int32_t cmpType = this->Grant::Compare(other);
    if (0 != cmpType) {
        return cmpType;
    }

    // If the comparision of the base class returns zero, then both instances
    // of grant and *this can be dynamically casted to the current class (GrantProcess).
    //
    // If cmpType is nonzero, *this and other may be of the same type, but the comparison
    // of the base class already allowed some sort of order.

    // Compare GrantProcess
    const GrantProcess& otherGrantProcess = dynamic_cast<const GrantProcess&>(other);
    if (this->process_ < otherGrantProcess.process_) {
        return -1;
    }
    if (otherGrantProcess.process_ < this->process_) {
        return +1;
    }
    return 0;
}

ara::core::Result<void> GrantProcess::Serialize(Poco::BasicMemoryBinaryReader<char>& reader)
{
    using res = ara::core::Result<void>;

    std::string procssStr;
    reader >> procssStr;

    // Check for error during reading
    if (!reader.good()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    // Convert read string to real data type
    ara::core::Result<ara::exec::ProcessSpecifier> proc = ara::exec::ProcessSpecifier::Create(procssStr.c_str());
    if (!proc.HasValue()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }
    this->process_ = *proc;
    return res::FromValue();
}

ara::core::Result<void> GrantProcess::Serialize(Poco::BasicMemoryBinaryWriter<char>& writer) const
{
    using res = ara::core::Result<void>;

    const std::string procssStr(ara::core::String(this->process_.ToString()).c_str());
    writer << procssStr;

    // Check for error during writing
    if (!writer.good()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }

    return res::FromValue();
}

ara::core::String GrantProcess::ToStringInternal() const
{
    ara::core::String result;
    result += "Process=\"";
    result += this->process_.ToString();
    result += "\"";
    return result;
}

ara::core::Result<void> GrantProcess::ParseJson(const apd::manifestreader::ManifestNode& grantNode)
{
    using res = ara::core::Result<void>;

    // No entries loaded from json
    (void)grantNode;

    // process set to not set. Has to be updated later
    process_ = ara::exec::ProcessSpecifier();
    return res::FromValue();
}

}  // namespace grant
}  // namespace ifc
}  // namespace iam
}  // namespace ara
