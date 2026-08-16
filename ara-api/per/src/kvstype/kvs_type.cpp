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

#include "ara/per/kvstype/kvs_type.h"
#include "ara/per/kvstype/internal_access.h"

#include "kvs_type_impl.h"
#include "ara/per/utility/smartptr.h"

#include "ara/core/string.h"

#include <memory>
#include <utility>

using ara::core::Result;
using ara::per::smartptr::make_unique;

namespace ara
{
namespace per
{
namespace kvstype
{

bool operator==(const KvsType& l, const KvsType& r) noexcept
{
    if (l.GetKey() != r.GetKey()) {
        return false;
    }
    if (l.GetType() != r.GetType()) {
        return false;
    }
    if (InternalAccess::GetInternalValue(l).GetSize() != InternalAccess::GetInternalValue(r).GetSize()) {
        return false;
    }

    return l.SerializeKvsData() == r.SerializeKvsData();
}

KvsType::KvsType(const KvsType& src) noexcept
{
    if (src.implPtr_) {
        implPtr_ = make_unique<Impl>(*src.implPtr_);
    }
}

KvsType& KvsType::operator=(const KvsType& src) noexcept
{
    if (!src.implPtr_) {
        implPtr_.reset();
    } else if (!implPtr_) {
        implPtr_ = make_unique<Impl>(*src.implPtr_);
    } else {
        *implPtr_ = *src.implPtr_;
    }

    return *this;
}

// Please, do not remove these methods definitions.
// If you try to declare them as default in header file,
// you'll get a compilation error because there's only fwd declaration for Impl there.
KvsType::KvsType(KvsType&&) noexcept = default;
KvsType& KvsType::operator=(KvsType&&) noexcept = default;
KvsType::~KvsType() = default;

// Constructor with no type creates an empty object
KvsType::KvsType() noexcept
    : implPtr_(Impl::perfectForwardCreate())
{ }

// Specialized constructors

KvsType::KvsType(bool value) noexcept
    : implPtr_(Impl::perfectForwardCreate(value))
{ }

KvsType::KvsType(std::int8_t value) noexcept
    : implPtr_(Impl::perfectForwardCreate(value))
{ }

KvsType::KvsType(std::int16_t value) noexcept
    : implPtr_(Impl::perfectForwardCreate(value))
{ }

KvsType::KvsType(std::int32_t value) noexcept
    : implPtr_(Impl::perfectForwardCreate(value))
{ }

KvsType::KvsType(std::int64_t value) noexcept
    : implPtr_(Impl::perfectForwardCreate(value))
{ }

KvsType::KvsType(std::uint8_t value) noexcept
    : implPtr_(Impl::perfectForwardCreate(value))
{ }

KvsType::KvsType(std::uint16_t value) noexcept
    : implPtr_(Impl::perfectForwardCreate(value))
{ }

KvsType::KvsType(std::uint32_t value) noexcept
    : implPtr_(Impl::perfectForwardCreate(value))
{ }

KvsType::KvsType(std::uint64_t value) noexcept
    : implPtr_(Impl::perfectForwardCreate(value))
{ }

KvsType::KvsType(float value) noexcept
    : implPtr_(Impl::perfectForwardCreate(value))
{ }

KvsType::KvsType(double value) noexcept
    : implPtr_(Impl::perfectForwardCreate(value))
{ }

KvsType::KvsType(const ara::core::String& value) noexcept
    : implPtr_(Impl::perfectForwardCreate(value))
{ }

KvsType::KvsType(const char* value) noexcept
    : implPtr_(Impl::perfectForwardCreate(value))
{ }

KvsType::KvsType(void* data, std::size_t len) noexcept
    : implPtr_(Impl::perfectForwardCreate(data, len))
{ }

Result<bool> KvsType::GetBool() const noexcept
{
    return implPtr_->GetBool();
}

Result<std::int32_t> KvsType::GetSInt() const noexcept
{
    return implPtr_->GetInt();
}

Result<std::int64_t> KvsType::GetSInt64() const noexcept
{
    return implPtr_->GetInt64();
}

Result<std::uint32_t> KvsType::GetUInt() const noexcept
{
    return implPtr_->GetUInt();
}

Result<std::uint64_t> KvsType::GetUInt64() const noexcept
{
    return implPtr_->GetUInt64();
}

Result<float> KvsType::GetFloat() const noexcept
{
    return implPtr_->GetFloat();
}

Result<double> KvsType::GetDouble() const noexcept
{
    return implPtr_->GetDouble();
}

Result<ara::core::String> KvsType::GetString() const noexcept
{
    return implPtr_->GetString();
}

Result<void> KvsType::GetBinary(void* data, std::size_t len) const noexcept
{
    return implPtr_->GetBinary(data, len);
}

Result<void> KvsType::AddArrayItem(const KvsType& kvs) noexcept
{
    return implPtr_->AddArrayItem(kvs);
}

ara::core::String KvsType::GetKey() const noexcept
{
    return implPtr_->GetKey();
}

KvsType::Status KvsType::GetStatus() const noexcept
{
    return implPtr_->GetStatus();
}

KvsType::Type KvsType::GetType() const noexcept
{
    return implPtr_->GetType();
}

bool KvsType::IsSignedInteger() const noexcept
{
    return implPtr_->IsInteger();
}

bool KvsType::IsUnsignedInteger() const noexcept
{
    return implPtr_->IsUnsignedInteger();
}

void KvsType::LogState() const noexcept
{
    implPtr_->LogState();
}

void KvsType::SetKey(const ara::core::String& name) noexcept
{
    implPtr_->SetKey(name);
}

Result<KvsType> KvsType::DeSerializeKvsData(const ara::core::String& kvsStrObj) noexcept
{
    return ara::per::kvsparser::deserializeKvsTypeFromString(kvsStrObj);
}

Result<ara::core::String> KvsType::SerializeKvsData() const noexcept
{
    // TODO: remove this convertion while switching to ara::core::types
    auto result = ara::per::kvsparser::serializeKvsTypeToString(*this);
    return result ? Result<ara::core::String>::FromValue(result.Value())
                  : Result<ara::core::String>::FromError(result.Error());
}

// private functions follow

Result<KvsType> KvsType::GetNextArrayItem() noexcept
{
    return implPtr_->GetNextArrayItem();
}

std::size_t KvsType::GetNumberOfArrayItems() const noexcept
{
    return implPtr_->GetNumberOfArrayItems();
}

void KvsType::ResetArrayItemGetter() noexcept
{
    implPtr_->ResetArrayItemGetter();
}

}  // namespace kvstype
}  // namespace per
}  // namespace ara
