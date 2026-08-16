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

#include "ara/per/kvstype/kvs_type_impl_internal_type.h"

#include <cstring>
#include <iostream>
#include <vector>

#include "ara/per/per_error_domain.h"

#include "ara/core/abort.h"

using ara::core::Result;
using ara::per::PerErrc;

namespace ara
{
namespace per
{
namespace kvstype
{

KvsTypeInternalType::KvsTypeInternalType(InternalType type)
    : type_(type)
    , list_()
    , listIter_(list_.end())
    , kvsobjectsList_()
    , kvsTypeIter_(kvsobjectsList_.end())
    , stringArrayList_()
    , stringArrayIter_(stringArrayList_.end())
{ }

KvsTypeInternalType::KvsTypeInternalType()
    : KvsTypeInternalType(InternalType::kNotSet)
{ }

KvsTypeInternalType::KvsTypeInternalType(double aDouble)
    : KvsTypeInternalType(InternalType::kDouble)
{
    Add(aDouble);
}

KvsTypeInternalType::KvsTypeInternalType(std::int64_t aInteger)
    : KvsTypeInternalType(InternalType::kInt64)
{
    Add(aInteger);
}

KvsTypeInternalType::KvsTypeInternalType(std::uint64_t aUnsignedInteger)
    : KvsTypeInternalType(InternalType::kUInt64)
{
    Add(aUnsignedInteger);
}

KvsTypeInternalType::KvsTypeInternalType(bool aBoolean)
    : KvsTypeInternalType(InternalType::kBool)
{
    Add(aBoolean);
}

KvsTypeInternalType::KvsTypeInternalType(const ara::core::String& aString)
    : KvsTypeInternalType(InternalType::kString)
{
    Add(aString);
}

Result<void> KvsTypeInternalType::Add(double d) noexcept
{
    if (type_ == InternalType::kNotSet) {
        type_ = InternalType::kDouble;
    } else if (type_ != InternalType::kDouble) {
        return Result<void>::FromError(PerErrc::kDataTypeMismatch);
    }

    Types tmp(d);
    list_.push_back(tmp);
    resetGetter();

    return Result<void>::FromValue();
}

Result<void> KvsTypeInternalType::Add(std::int64_t i) noexcept
{
    if (type_ == InternalType::kNotSet) {
        type_ = InternalType::kInt64;
    } else if (type_ != InternalType::kInt64) {
        return Result<void>::FromError(PerErrc::kDataTypeMismatch);
    }

    Types tmp(i);
    list_.push_back(tmp);
    resetGetter();

    return Result<void>::FromValue();
}

Result<void> KvsTypeInternalType::Add(std::uint64_t u) noexcept
{
    if (type_ == InternalType::kNotSet) {
        type_ = InternalType::kUInt64;
    } else if (type_ != InternalType::kUInt64) {
        return Result<void>::FromError(PerErrc::kDataTypeMismatch);
    }

    Types tmp(u);
    list_.push_back(tmp);
    resetGetter();

    return Result<void>::FromValue();
}

Result<void> KvsTypeInternalType::Add(bool b) noexcept
{
    if (type_ == InternalType::kNotSet) {
        type_ = InternalType::kBool;
    } else if (type_ != InternalType::kBool) {
        return Result<void>::FromError(PerErrc::kDataTypeMismatch);
    }

    Types tmp(b);
    tmp.uBool_ = b;
    list_.push_back(tmp);
    resetGetter();

    return Result<void>::FromValue();
}

Result<void> KvsTypeInternalType::Add(const ara::core::String& str) noexcept
{
    if (type_ == InternalType::kNotSet) {
        type_ = InternalType::kString;
    } else if (type_ != InternalType::kString) {
        return Result<void>::FromError(PerErrc::kDataTypeMismatch);
    }

    stringArrayList_.push_back(str);
    resetGetter();

    return Result<void>::FromValue();
}

Result<void> KvsTypeInternalType::Add(const KvsType& aKvsObj) noexcept
{
    if (type_ == InternalType::kNotSet) {
        type_ = InternalType::kObject;
    } else if (type_ != InternalType::kObject) {
        return Result<void>::FromError(PerErrc::kDataTypeMismatch);
    }

    this->kvsobjectsList_.push_back(aKvsObj);
    resetGetter();

    return Result<void>::FromValue();
}

Result<bool> KvsTypeInternalType::GetBool() const noexcept
{
    return type_ == InternalType::kBool ? Result<bool>::FromValue(list_.front().uBool_)
                                        : Result<bool>::FromError(PerErrc::kDataTypeMismatch);
}

Result<double> KvsTypeInternalType::GetDouble() const noexcept
{
    return type_ == InternalType::kDouble ? Result<double>::FromValue(list_.front().uDouble_)
                                          : Result<double>::FromError(PerErrc::kDataTypeMismatch);
}

Result<std::int64_t> KvsTypeInternalType::GetInt() const noexcept
{
    return type_ == InternalType::kInt64 ? Result<std::int64_t>::FromValue(list_.front().uInt_)
                                         : Result<std::int64_t>::FromError(PerErrc::kDataTypeMismatch);
}

Result<std::uint64_t> KvsTypeInternalType::GetUint() const noexcept
{
    return type_ == InternalType::kUInt64 ? Result<std::uint64_t>::FromValue(list_.front().uUint_)
                                          : Result<std::uint64_t>::FromError(PerErrc::kDataTypeMismatch);
}

Result<ara::core::String> KvsTypeInternalType::GetString() const noexcept
{
    return type_ == InternalType::kString ? Result<ara::core::String>::FromValue(stringArrayList_.front())
                                          : Result<ara::core::String>::FromError(PerErrc::kDataTypeMismatch);
}

Result<bool> KvsTypeInternalType::GetBoolNext() noexcept
{
    if (type_ != InternalType::kBool) {
        return Result<bool>::FromError(PerErrc::kDataTypeMismatch);
    }

    return getNext().Bind([](Types value) { return value.uBool_; });
}

Result<double> KvsTypeInternalType::GetDoubleNext() noexcept
{
    if (type_ != InternalType::kDouble) {
        return Result<double>::FromError(PerErrc::kDataTypeMismatch);
    }

    return getNext().Bind([](Types value) { return value.uDouble_; });
}

Result<std::int64_t> KvsTypeInternalType::GetIntNext() noexcept
{
    if (type_ != InternalType::kInt64) {
        return Result<std::int64_t>::FromError(PerErrc::kDataTypeMismatch);
    }

    return getNext().Bind([](Types value) { return value.uInt_; });
}

Result<std::uint64_t> KvsTypeInternalType::GetUintNext() noexcept
{
    if (type_ != InternalType::kUInt64) {
        return Result<std::uint64_t>::FromError(PerErrc::kDataTypeMismatch);
    }

    return getNext().Bind([](Types value) { return value.uUint_; });
}

Result<KvsType> KvsTypeInternalType::GetKvsTypeNext() noexcept
{
    switch (type_) {
    case InternalType::kObject: {
        if (kvsobjectsList_.empty()) {
            ara::core::Abort("Empty list");
        }
        if (kvsTypeIter_ == kvsobjectsList_.end()) {
            ara::core::Abort("Type not found");
        }
        return Result<KvsType>::FromValue(*kvsTypeIter_++);
    }
    case InternalType::kDouble:
        return getNext().Bind([](Types value) { return KvsType(value.uDouble_); });
    case InternalType::kInt64:
        return getNext().Bind([](Types value) { return KvsType(value.uInt_); });
    case InternalType::kUInt64:
        return getNext().Bind([](Types value) { return KvsType(value.uUint_); });
    case InternalType::kBool:
        return getNext().Bind([](Types value) { return KvsType(value.uBool_); });
    case InternalType::kString:
        return GetStringNext().Bind([](ara::core::String const& value) { return KvsType(value); });
    case InternalType::kNotSet:
        break;
    default:
        ara::core::Abort("Invalid type");
    }

    return Result<KvsType>::FromError(PerErrc::kDataTypeMismatch);
}

Result<ara::core::String> KvsTypeInternalType::GetStringNext() noexcept
{
    if (type_ != InternalType::kString) {
        return Result<ara::core::String>::FromError(PerErrc::kDataTypeMismatch);
    }

    if (stringArrayList_.empty()) {
        ara::core::Abort("Empty array");
    }

    if (stringArrayIter_ == stringArrayList_.end()) {
        ara::core::Abort("String not found");
    }

    return Result<ara::core::String>::FromValue(*stringArrayIter_++);
}

std::size_t KvsTypeInternalType::GetSize() const noexcept
{
    if (type_ == InternalType::kObject) {
        return kvsobjectsList_.size();
    } else if (type_ == InternalType::kString) {
        return stringArrayList_.size();
    } else {
        return list_.size();
    }
}

KvsTypeInternalType::InternalType KvsTypeInternalType::GetType() const noexcept
{
    return type_;
}

void KvsTypeInternalType::resetGetter() noexcept
{
    listIter_ = list_.begin();
    kvsTypeIter_ = kvsobjectsList_.begin();
    stringArrayIter_ = stringArrayList_.begin();
}

void KvsTypeInternalType::SetParsedAsArray(bool value) noexcept
{
    parsedAsArray_ = value;
}

bool KvsTypeInternalType::GetParsedAsArray() const noexcept
{
    return parsedAsArray_;
}

Result<KvsTypeInternalType::Types> KvsTypeInternalType::getNext()
{
    if (list_.empty()) {
        ara::core::Abort("Empty list");
    }

    if (listIter_ == list_.end()) {
        ara::core::Abort("Item not found");
    }

    return Result<KvsTypeInternalType::Types>::FromValue(*listIter_++);
}

}  // namespace kvstype
}  // namespace per
}  // namespace ara
