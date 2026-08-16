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

#include "kvs_type_impl.h"

#include <cassert>
#include <iomanip>
#include <sstream>
#include <string>
#include <type_traits>

#include "ara/core/map.h"
#include "ara/core/abort.h"
#include "ara/per/per_error_domain.h"

#include "ara/per/utility/logging.h"

using ara::core::Result;
using ara::per::kvstype::KvsType;
using ara::per::PerErrc;
using ara::per::utility::logger;

namespace
{

const ara::core::Map<ara::core::String, KvsType::Type> kKvsTypeToStringMap{{"sint8", KvsType::Type::kSInt8},
    {"sint16", KvsType::Type::kSInt16},
    {"sint32", KvsType::Type::kSInt32},
    {"sint64", KvsType::Type::kSInt64},
    {"uint8", KvsType::Type::kUInt8},
    {"uint16", KvsType::Type::kUInt16},
    {"uint32", KvsType::Type::kUInt32},
    {"uint64", KvsType::Type::kUInt64},
    {"bool", KvsType::Type::kBoolean},
    {"float", KvsType::Type::kFloat},
    {"double", KvsType::Type::kDouble},
    {"string", KvsType::Type::kString},
    {"binary", KvsType::Type::kBinary},
    {"object", KvsType::Type::kObject}};

const ara::core::Map<KvsType::Type, ara::core::String> kStringFromKvsTypeMap{{KvsType::Type::kSInt8, "sint8"},
    {KvsType::Type::kSInt16, "sint16"},
    {KvsType::Type::kSInt32, "sint32"},
    {KvsType::Type::kSInt64, "sint64"},
    {KvsType::Type::kUInt8, "uint8"},
    {KvsType::Type::kUInt16, "uint16"},
    {KvsType::Type::kUInt32, "uint32"},
    {KvsType::Type::kUInt64, "uint64"},
    {KvsType::Type::kBoolean, "bool"},
    {KvsType::Type::kFloat, "float"},
    {KvsType::Type::kDouble, "double"},
    {KvsType::Type::kString, "string"},
    {KvsType::Type::kBinary, "binary"},
    {KvsType::Type::kObject, "object"}};

ara::core::String GetKvsTypeAsString(const KvsType::Type type)
{
    auto found = kStringFromKvsTypeMap.find(type);
    return found == kStringFromKvsTypeMap.end() ? ara::core::String("getKvsTypeAsString_not_found") : found->second;
}

KvsType::Type GetKvsTypeFromString(ara::core::String const& str)
{
    auto found = kKvsTypeToStringMap.find(str);
    return found == kKvsTypeToStringMap.end() ? KvsType::Type::kNotSupported : found->second;
}

ara::core::String GetStatusAsString(KvsType::Status status)
{
    switch (status) {
    case KvsType::Status::kNotFound:
        return "Status::kNotFound";
    case KvsType::Status::kIntegrityCorrupted:
        return "Status::kIntegrityCorrupted";
    case KvsType::Status::kSuccess:
        return "Status::kSuccess";
    case KvsType::Status::kGeneralError:
        return "Status::kGeneralError:";
    default:
        ara::core::Abort("Invalid Status");
    }

    // suppress compiler warning 'control reaches end of non-void function'
    return "";
}

ara::core::String GetCastErrorMessage(ara::core::String const& key,
    KvsType::Status status,
    KvsType::Type type,
    KvsType::Type target,
    ara::core::String const& additional_info = "")
{
    std::stringstream ss;
    ss << "Incorrect cast requested:"
       << "\n\t key:" << key << "\n\t status:" << GetStatusAsString(status) << "\n\t type:" << GetKvsTypeAsString(type)
       << "\n\t target type:" << GetKvsTypeAsString(target);

    if (!additional_info.empty()) {
        ss << "\n\t " << additional_info;
    }

    return ss.str();
}

}  // namespace

namespace ara
{
namespace per
{
namespace kvstype
{

KvsType::Impl::Impl()
    : key_("")
    , checksum_(0)
    , status_(Status::kNotFound)
    , internalValue_()
    , internalType_(Type::kObject)
    , documentation_("")
{ }

KvsType::Impl::Impl(bool value)
    : key_("")
    , checksum_(0)
    , status_(Status::kSuccess)
    , internalValue_(value)
    , internalType_(Type::kBoolean)
    , documentation_("")
{ }

KvsType::Impl::Impl(std::int8_t value)
    : key_("")
    , checksum_(0)
    , status_(Status::kSuccess)
    , internalValue_(static_cast<std::int64_t>(value))
    , internalType_(Type::kSInt8)
    , documentation_("")
{ }

KvsType::Impl::Impl(std::int16_t value)
    : key_("")
    , checksum_(0)
    , status_(Status::kSuccess)
    , internalValue_(static_cast<std::int64_t>(value))
    , internalType_(Type::kSInt16)
    , documentation_("")
{ }

KvsType::Impl::Impl(std::int32_t value)
    : key_("")
    , checksum_(0)
    , status_(Status::kSuccess)
    , internalValue_(static_cast<std::int64_t>(value))
    , internalType_(Type::kSInt32)
    , documentation_("")
{ }

KvsType::Impl::Impl(std::int64_t value)
    : key_("")
    , checksum_(0)
    , status_(Status::kSuccess)
    , internalValue_(static_cast<std::int64_t>(value))
    , internalType_(Type::kSInt64)
    , documentation_("")
{ }

KvsType::Impl::Impl(std::uint8_t value)
    : key_("")
    , checksum_(0)
    , status_(Status::kSuccess)
    , internalValue_(static_cast<std::uint64_t>(value))
    , internalType_(Type::kUInt8)
    , documentation_("")
{ }

KvsType::Impl::Impl(std::uint16_t value)
    : key_("")
    , checksum_(0)
    , status_(Status::kSuccess)
    , internalValue_(static_cast<std::uint64_t>(value))
    , internalType_(Type::kUInt16)
    , documentation_("")
{ }

KvsType::Impl::Impl(std::uint32_t value)
    : key_("")
    , checksum_(0)
    , status_(Status::kSuccess)
    , internalValue_(static_cast<std::uint64_t>(value))
    , internalType_(Type::kUInt32)
    , documentation_("")
{ }

KvsType::Impl::Impl(std::uint64_t value)
    : key_("")
    , checksum_(0)
    , status_(Status::kSuccess)
    , internalValue_(static_cast<std::uint64_t>(value))
    , internalType_(Type::kUInt64)
    , documentation_("")
{ }

KvsType::Impl::Impl(float value)
    : key_("")
    , checksum_(0)
    , status_(Status::kSuccess)
    , internalValue_(value)
    , internalType_(Type::kFloat)
    , documentation_("")
{ }

KvsType::Impl::Impl(double value)
    : key_("")
    , checksum_(0)
    , status_(Status::kSuccess)
    , internalValue_(value)
    , internalType_(Type::kDouble)
    , documentation_("")
{ }

KvsType::Impl::Impl(const ara::core::String& value)
    : key_("")
    , checksum_(0)
    , status_(Status::kSuccess)
    , internalValue_(value)
    , internalType_(Type::kString)
    , documentation_("")
{ }

KvsType::Impl::Impl(const char* value)
    : key_("")
    , checksum_(0)
    , status_(Status::kSuccess)
    , internalValue_(ara::core::String(value))
    , internalType_(Type::kString)
    , documentation_("")
{ }

KvsType::Impl::Impl(void* data, std::size_t len)
    : key_("")
    , checksum_(0)
    , status_(Status::kSuccess)
    , internalValue_()
    , internalType_(Type::kBinary)
    , documentation_("")
{
    unsigned char* data_as_char = static_cast<unsigned char*>(data);
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (std::size_t i = 0; i < len; ++i) {
        ss << std::setw(2) << static_cast<unsigned>(data_as_char[i]);
    }
    internalValue_.Add(ss.str());
}

Result<bool> KvsType::Impl::GetBool() const noexcept
{
    if (GetType() != Type::kBoolean) {
        logger().LogError() << GetCastErrorMessage(GetKey(), GetStatus(), GetType(), Type::kBoolean);
        return Result<bool>::FromError(PerErrc::kDataTypeMismatch);
    }
    return internalValue_.GetBool();
}

Result<std::int32_t> KvsType::Impl::GetInt() const noexcept
{
    if (!IsInteger()) {
        logger().LogError() << GetCastErrorMessage(GetKey(), GetStatus(), GetType(), Type::kSInt32);
        return Result<std::int32_t>::FromError(PerErrc::kDataTypeMismatch);
    }
    return internalValue_.GetInt().Bind([](std::int64_t value) { return static_cast<std::int32_t>(value); });
}

Result<std::int64_t> KvsType::Impl::GetInt64() const noexcept
{
    if (!IsInteger()) {
        logger().LogError() << GetCastErrorMessage(GetKey(), GetStatus(), GetType(), Type::kSInt64);
        return Result<std::int64_t>::FromError(PerErrc::kDataTypeMismatch);
    }
    return internalValue_.GetInt();
}

Result<std::uint32_t> KvsType::Impl::GetUInt() const noexcept
{
    if (!IsUnsignedInteger()) {
        logger().LogError() << GetCastErrorMessage(GetKey(), GetStatus(), GetType(), Type::kUInt32);
        return Result<std::uint32_t>::FromError(PerErrc::kDataTypeMismatch);
    }
    return internalValue_.GetUint().Bind([](std::uint64_t value) { return static_cast<std::uint32_t>(value); });
}

Result<std::uint64_t> KvsType::Impl::GetUInt64() const noexcept
{
    if (!IsUnsignedInteger()) {
        logger().LogError() << GetCastErrorMessage(GetKey(), GetStatus(), GetType(), Type::kUInt64);
        return Result<std::uint64_t>::FromError(PerErrc::kDataTypeMismatch);
    }
    return internalValue_.GetUint();
}

Result<float> KvsType::Impl::GetFloat() const noexcept
{
    if (GetType() != Type::kDouble && GetType() != Type::kFloat) {
        logger().LogError() << GetCastErrorMessage(GetKey(), GetStatus(), GetType(), Type::kFloat);
        return Result<float>::FromError(PerErrc::kDataTypeMismatch);
    }
    return internalValue_.GetDouble().Bind([](double value) { return static_cast<float>(value); });
}

Result<double> KvsType::Impl::GetDouble() const noexcept
{
    if (GetType() != Type::kDouble && GetType() != Type::kFloat) {
        logger().LogError() << GetCastErrorMessage(GetKey(), GetStatus(), GetType(), Type::kDouble);
        return Result<double>::FromError(PerErrc::kDataTypeMismatch);
    }
    return internalValue_.GetDouble();
}

Result<ara::core::String> KvsType::Impl::GetString() const noexcept
{
    if (GetType() != Type::kString) {
        logger().LogError() << GetCastErrorMessage(GetKey(), GetStatus(), GetType(), Type::kString);
        return Result<ara::core::String>::FromError(PerErrc::kDataTypeMismatch);
    }
    return internalValue_.GetString();
}

Result<void> KvsType::Impl::GetBinary(void* data, std::size_t len) const noexcept
{
    if (GetType() != Type::kBinary) {
        logger().LogError() << GetCastErrorMessage(GetKey(), GetStatus(), GetType(), Type::kBinary);
        return Result<void>::FromError(PerErrc::kDataTypeMismatch);
    }

    // Safety checks for clear errors
    if (data == nullptr) {
        logger().LogError() << GetCastErrorMessage(
            GetKey(), GetStatus(), GetType(), Type::kBinary, "target ptr is a nullptr");
        return Result<void>::FromError(PerErrc::kDataTypeMismatch);
    }

    if (len == 0) {
        logger().LogError() << GetCastErrorMessage(
            GetKey(), GetStatus(), GetType(), Type::kBinary, "requested size is 0");
        return Result<void>::FromError(PerErrc::kDataTypeMismatch);
    }

    // The Requested and stored size must be the same.
    // A byte becomes 2 bytes when converted to hex presentation -> len x2
    auto got_string = internalValue_.GetString();
    if (!got_string) {
        return Result<void>::FromError(got_string.Error());
    }

    auto string_value = std::move(got_string).Value();
    if ((2 * len) != string_value.length()) {
        logger().LogError() << GetCastErrorMessage(
            GetKey(), GetStatus(), GetType(), Type::kBinary, "stored length and requested length do not match");
        return Result<void>::FromError(PerErrc::kDataTypeMismatch);
    }

    unsigned char* array = static_cast<unsigned char*>(data);
    for (std::uint32_t i = 0; i < string_value.length(); i = i + 2) {
        std::uint16_t var = 0;
        std::stringstream ss;
        ss << std::hex << string_value.substr(i, 2);
        ss >> var;
        array[i / 2] = static_cast<std::uint8_t>(var);
    }

    return Result<void>::FromValue();
}

Result<void> KvsType::Impl::AddArrayItem(const KvsType& kvs) noexcept
{
    auto result = AddArrayItemInternal(kvs);
    status_ = result ? KvsType::Status::kSuccess : KvsType::Status::kIntegrityCorrupted;
    return result;
}

Result<void> KvsType::Impl::AddArrayItemInternal(const KvsType& kvs) noexcept
{
    // TODO: return result of callees
    if (GetType() == Type::kObject) {
        return internalValue_.Add(kvs);
    }

    switch (kvs.GetType()) {
    case KvsType::Type::kSInt8:
    case KvsType::Type::kSInt16:
    case KvsType::Type::kSInt32:
    case KvsType::Type::kSInt64: {
        auto value = kvs.GetSInt64();
        return value ? internalValue_.Add(value.Value()) : Result<void>::FromError(value.Error());
    }
    case KvsType::Type::kUInt8:
    case KvsType::Type::kUInt16:
    case KvsType::Type::kUInt32:
    case KvsType::Type::kUInt64: {
        auto value = kvs.GetUInt64();
        return value ? internalValue_.Add(value.Value()) : Result<void>::FromError(value.Error());
    }
    case KvsType::Type::kBoolean: {
        auto value = kvs.GetBool();
        return value ? internalValue_.Add(value.Value()) : Result<void>::FromError(value.Error());
    }
    case KvsType::Type::kDouble:
    case KvsType::Type::kFloat: {
        auto value = kvs.GetDouble();
        return value ? internalValue_.Add(value.Value()) : Result<void>::FromError(value.Error());
    }
    case KvsType::Type::kString: {
        auto value = kvs.GetString();
        return value ? internalValue_.Add(value.Value()) : Result<void>::FromError(value.Error());
    }
    case KvsType::Type::kObject:
    // TODO: test how binary is serialized
    case KvsType::Type::kBinary:
        return internalValue_.Add(kvs);
    // TODO: do we really should to report error for kNotSet
    case KvsType::Type::kNotSet:
    case KvsType::Type::kNotSupported:
        break;
    default:
        ara::core::Abort("Invalid datatype");
    }
    return Result<void>::FromError(PerErrc::kDataTypeMismatch);
}

ara::core::String KvsType::Impl::GetKey() const noexcept
{
    return key_;
}

KvsType::Status KvsType::Impl::GetStatus() const noexcept
{
    return status_;
}

KvsType::Type KvsType::Impl::GetType() const noexcept
{
    return internalType_;
}

bool KvsType::Impl::IsInteger() const noexcept
{
    switch (internalType_) {
    case KvsType::Type::kSInt8:
    case KvsType::Type::kSInt16:
    case KvsType::Type::kSInt32:
    case KvsType::Type::kSInt64:
        return true;
    default:
        return false;
    }
}

bool KvsType::Impl::IsUnsignedInteger() const noexcept
{
    switch (internalType_) {
    case KvsType::Type::kUInt8:
    case KvsType::Type::kUInt16:
    case KvsType::Type::kUInt32:
    case KvsType::Type::kUInt64:
        return true;
    default:
        return false;
    }
}

void KvsType::Impl::LogState() const noexcept
{
    logger().LogDebug() << "========== KVS Object ==========";
    logger().LogDebug() << "m_key:" << key_;
    logger().LogDebug() << "m_checksum:" << checksum_;
    logger().LogDebug() << "m_status:" << static_cast<std::int32_t>(status_);
    logger().LogDebug() << "m_internal_type:" << getKvsTypeAsString(internalType_);
    logger().LogDebug() << "m_documentation:" << documentation_;
    logger().LogDebug() << "objects:" << internalValue_.GetSize();
    logger().LogDebug() << "internal_value_.GetSize():" << internalValue_.GetSize();
    logger().LogDebug() << "========== end of object ==========";
}

void KvsType::Impl::SetKey(const ara::core::String& name) noexcept
{
    key_ = name;
}

Result<KvsType> KvsType::Impl::GetNextArrayItem()
{
    return internalValue_.GetKvsTypeNext();
}

std::size_t KvsType::Impl::GetNumberOfArrayItems() const noexcept
{
    return internalValue_.GetSize();
}

void KvsType::Impl::ResetArrayItemGetter()
{
    internalValue_.resetGetter();
}

ara::core::String KvsType::Impl::getKvsTypeAsString(const Type type)
{
    return GetKvsTypeAsString(type);
}

KvsType::Type KvsType::Impl::getKvsTypeFromString(const ara::core::String& str)
{
    return GetKvsTypeFromString(str);
}

}  // namespace kvstype
}  // namespace per
}  // namespace ara
