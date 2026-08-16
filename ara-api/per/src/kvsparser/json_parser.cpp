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

#include "ara/per/kvsparser/json_parser.h"

#include <sstream>

#include "rapidjson/ostreamwrapper.h"
#include "rapidjson/prettywriter.h"
#include "rapidjson/reader.h"
#include "rapidjson/stringbuffer.h"

#include "ara/core/string.h"
#include "ara/core/abort.h"

#include "apd/crc/buffer.h"

#include "ara/per/file_storage.h"

#include "json_read_handler.h"

#include "ara/per/kvsparser/readaccessor_wrapper.h"
#include "ara/per/kvstype/internal_access.h"
#include "ara/per/kvstype/kvs_type_impl_internal_type.h"

#include "ara/per/utility/smartptr.h"
#include "ara/per/utility/logging.h"

#include "writeaccessor_wrapper.h"

using ara::core::Result;
using ara::core::String;

using ara::per::kvstype::KvsType;
using ara::per::kvstype::InternalAccess;
using ara::per::smartptr::make_unique;
using ara::per::utility::logger;

#define REPORTED_ERROR(TYPE, CODE) auto json_error_reporter_ = [] { return ara::core::Result<TYPE>::FromError(CODE); };

#define ABORT_IF_FAILED(EXPR)     \
    {                             \
        auto result = (EXPR);     \
        if (!result)              \
            ara::core::Abort(""); \
    }

namespace
{

/// @brief Forward declaration of writeValueObject helper function
template <class T>
Result<void> writeValueObject(rapidjson::PrettyWriter<T>& writer, KvsType const& type, bool useCrc);

/// @brief A helper function for writing a root KvsType object to a json file.
///
/// @tparam T the rapidjson stream implementation @writer shall be wrapped around
/// @param writer the PrettyWriter the root @a object shall be written to
/// @param object the KvsType root object that shall be written to @a writer
///
/// @returns Default Result object in case of success
///          Result containing error otherwise
template <class T>
Result<void> writeObject(rapidjson::PrettyWriter<T>& writer, KvsType const& object, bool calculateCRC)
{
    // Before writing the object, update CRCs
    ara::per::kvsparser::checksum_type_t checksum = 0;
    if ((object.GetStatus() != KvsType::Status::kIntegrityCorrupted) && (calculateCRC)) {
        auto calculated = ara::per::kvsparser::CalculateChecksum(object);
        if (!calculated)
            return Result<void>::FromError(calculated.Error());
        checksum = calculated.Value();
    }

    ABORT_IF_FAILED(writer.StartObject());

    ABORT_IF_FAILED(writer.Key("key"));
    ABORT_IF_FAILED(writer.String(object.GetKey().c_str()));

    // Write the value as a separate object
    ABORT_IF_FAILED(writer.Key("value"));
    {
        ABORT_IF_FAILED(writer.StartObject());
        ABORT_IF_FAILED(writeValueObject<T>(writer, object, calculateCRC).HasValue());
        ABORT_IF_FAILED(writer.EndObject());
    }
    if (calculateCRC) {
        ABORT_IF_FAILED(writer.Key("checksum"));
        ABORT_IF_FAILED(writer.Uint(checksum));
    }
    // Write documentation if it has been set
    if (!InternalAccess::GetDocumentation(object).empty()) {
        // write documentation
        ABORT_IF_FAILED(writer.Key("documentation"));
        ABORT_IF_FAILED(writer.String(InternalAccess::GetDocumentation(object).c_str()));
    }

    ABORT_IF_FAILED(writer.EndObject());

    return Result<void>::FromValue();
}

/// @brief A helper function for writing a value object to the Json file.
///
/// @tparam T the rapidjson stream implementation @writer shall be wrapped around
/// @param writer the PrettyWriter the value @a object shall be written to
/// @param object the KvsType value object that shall be written to @a writer
///
/// @returns Default Result object in case of success
///          Result containing error otherwise
template <class T>
Result<void> writeValueObject(rapidjson::PrettyWriter<T>& writer, KvsType const& type, bool useCrc)
{
    bool array_written = false;
    ara::core::String key = InternalAccess::getKvsTypeAsString(type, type.GetType());

    // If there is more than one value, write an array syntax
    if ((InternalAccess::GetInternalValue(type).GetSize() > 1)
        || (InternalAccess::GetType(type) == KvsType::Type::kObject)
        || (InternalAccess::GetInternalValue(type).GetParsedAsArray())) {
        key.append("[]");
    }

    ABORT_IF_FAILED(writer.Key(key.c_str()));

    if ((InternalAccess::GetInternalValue(type).GetSize() > 1)
        || (InternalAccess::GetInternalValue(type).GetParsedAsArray())) {
        ABORT_IF_FAILED(writer.StartArray());
        array_written = true;
    }

    switch (InternalAccess::GetInternalType(type)) {
    case KvsType::Type::kSInt8:
    case KvsType::Type::kSInt16:
    case KvsType::Type::kSInt32:
        InternalAccess::GetInternalValue(type).resetGetter();
        for (std::uint32_t i = 0; i < InternalAccess::GetInternalValue(type).GetSize(); i++) {
            auto next = InternalAccess::GetInternalValue(type).GetIntNext();
            ABORT_IF_FAILED(next);
            ABORT_IF_FAILED(writer.Int(static_cast<std::int32_t>(next.Value())));
        }
        break;

    case KvsType::Type::kUInt8:
    case KvsType::Type::kUInt16:
    case KvsType::Type::kUInt32:
        InternalAccess::GetInternalValue(type).resetGetter();
        for (std::uint32_t i = 0; i < InternalAccess::GetInternalValue(type).GetSize(); i++) {
            auto next = InternalAccess::GetInternalValue(type).GetUintNext();
            ABORT_IF_FAILED(next);
            ABORT_IF_FAILED(writer.Uint(static_cast<std::uint32_t>(next.Value())));
        }
        break;

    case KvsType::Type::kSInt64:
        InternalAccess::GetInternalValue(type).resetGetter();
        for (std::uint32_t i = 0; i < InternalAccess::GetInternalValue(type).GetSize(); i++) {
            auto next = InternalAccess::GetInternalValue(type).GetIntNext();
            ABORT_IF_FAILED(next);
            ABORT_IF_FAILED(writer.Int64(next.Value()));
        }
        break;

    case KvsType::Type::kUInt64:
        InternalAccess::GetInternalValue(type).resetGetter();
        for (std::uint32_t i = 0; i < InternalAccess::GetInternalValue(type).GetSize(); i++) {
            auto next = InternalAccess::GetInternalValue(type).GetUintNext();
            ABORT_IF_FAILED(next);
            ABORT_IF_FAILED(writer.Uint64(next.Value()));
        }
        break;

    case KvsType::Type::kFloat:
    case KvsType::Type::kDouble:
        InternalAccess::GetInternalValue(type).resetGetter();
        for (std::uint32_t i = 0; i < InternalAccess::GetInternalValue(type).GetSize(); i++) {
            auto next = InternalAccess::GetInternalValue(type).GetDoubleNext();
            ABORT_IF_FAILED(next);
            ABORT_IF_FAILED(writer.Double(next.Value()));
        }
        break;

    case KvsType::Type::kBoolean:
        InternalAccess::GetInternalValue(type).resetGetter();
        for (std::uint32_t i = 0; i < InternalAccess::GetInternalValue(type).GetSize(); i++) {
            auto next = InternalAccess::GetInternalValue(type).GetBoolNext();
            ABORT_IF_FAILED(next);
            ABORT_IF_FAILED(writer.Bool(next.Value()));
        }
        break;

    case KvsType::Type::kString:
    case KvsType::Type::kBinary:
        InternalAccess::GetInternalValue(type).resetGetter();
        for (std::uint32_t i = 0; i < InternalAccess::GetInternalValue(type).GetSize(); i++) {
            auto nextString = InternalAccess::GetInternalValue(type).GetStringNext();
            ABORT_IF_FAILED(nextString);
            ABORT_IF_FAILED(writer.String(nextString.Value().c_str()));
        }
        break;

    case KvsType::Type::kObject:
        if (!array_written) {
            ABORT_IF_FAILED(writer.StartArray());
        }
        InternalAccess::GetInternalValue(type).resetGetter();
        for (std::uint32_t i = 0; i < InternalAccess::GetInternalValue(type).GetSize(); i++) {
            auto nextObj = InternalAccess::GetInternalValue(type).GetKvsTypeNext();
            ABORT_IF_FAILED(nextObj);
            ABORT_IF_FAILED(writeObject<T>(writer, nextObj.Value(), useCrc));
        }
        if (!array_written) {
            ABORT_IF_FAILED(writer.EndArray());
        }
        break;

    default:
        ABORT_IF_FAILED(writer.String("JsonParser::writeValue - error, should not get here"));
        break;
    }

    if ((InternalAccess::GetInternalValue(type).GetSize() > 1)
        || (InternalAccess::GetInternalValue(type).GetParsedAsArray())) {
        ABORT_IF_FAILED(writer.EndArray());
    }

    // If got here, all is good
    return Result<void>::FromValue();
}

ara::per::kvsparser::checksum_type_t CalculateDbCRC32(ara::per::kvsparser::kvs_items_t const& kvsData)
{
    using namespace ara::per::kvsparser;
    checksum_type_t checksum = 0;
    bool first = true;

    for (auto& object : kvsData) {
        if (first) {
            checksum = CalculateChecksum(object).Value();
            first = false;
            continue;
        }
        checksum = CalculateChecksum(object, first, checksum).Value();
    }

    return checksum;
}

}  // namespace

namespace ara
{
namespace per
{
namespace kvsparser
{

constexpr auto kChecksumDbKey = "db_checksum";

/// @uptrace{SWS_PER_00539, 467ae6f67d07f955f46323e81168d29ca9885e00}
ara::core::Result<kvs_items_t> parseKvsJson(const ManagedFile& file)
{
    kvs_items_t result;
    bool crcProtected = file.IsCrcProtected();
    auto streamRes = file.GetInputStream();

    if (!streamRes) {
        return Result<kvs_items_t>::FromError(streamRes.Error());
    }
    auto stream = std::move(streamRes).Value();

    ReadAccessorWrapper readAccessorWrapper(UniqueHandle<ReadAccessor>(std::move(stream)));
    JsonReadHandler handler;
    handler.UseCRC(crcProtected);
    rapidjson::Reader reader;

    reader.Parse(readAccessorWrapper, handler);

    if (reader.HasParseError()) {
        // This means json is invalid
        logger().LogError() << "Json is invalid for requested file <" << file.GetPath() << ">";
        return Result<kvs_items_t>::FromError(ara::per::PerErrc::kIntegrityCorrupted);
    }

    auto handlerResult = handler.GetResult();
    if (!handlerResult) {
        return Result<kvs_items_t>::FromError(handlerResult.Error());
    }

    result = std::move(handlerResult).Value();
    checksum_type_t checksumDb = 0;

    for (auto it = result.begin(); it != result.end(); ++it) {
        if (it->GetKey() == kChecksumDbKey) {
            checksumDb = it->GetUInt().Value();
            result.erase(it);
            break;
        }
    }

    // check db checksum if configured
    if (crcProtected && CalculateDbCRC32(result) != checksumDb) {
        logger().LogError() << "Integrity of requested file <" << file.GetPath() << "> is corrupted";
        return Result<kvs_items_t>::FromError(PerErrc::kIntegrityCorrupted);
    }

    return Result<kvs_items_t>::FromValue(result);
}

Result<kvs_items_t> parseKvsJsonFromString(String const& data)
{
    rapidjson::StringStream ss(data.c_str());

    JsonReadHandler handler;
    rapidjson::Reader reader;
    reader.Parse(ss, handler);

    auto result = handler.GetResult();
    return result ? Result<kvs_items_t>::FromValue(std::move(result).Value())
                  : Result<kvs_items_t>::FromError(result.Error());
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
ara::core::Result<void> writeKvsJson(kvs_items_t const& kvsData, ManagedFile& file)
{
    if (file.IsReadOnly()) {
        logger().LogError() << "Requested file <" << file.GetPath() << "> is read-only";
        return ara::core::Result<void>::FromError(ara::per::PerErrc::kIllegalWriteAccess);
    }

    bool crcProtected = file.IsCrcProtected();

    auto streamRes = file.GetOutputStream();
    if (!streamRes) {
        return Result<void>::FromError(streamRes.Error());
    }
    auto stream = std::move(streamRes).Value();

    WriteAccessorWrapper writeAccessorWrapper(UniqueHandle<ReadWriteAccessor>(std::move(stream)));
    rapidjson::PrettyWriter<WriteAccessorWrapper> writer(writeAccessorWrapper);

    // KVS Values stored to a Json array
    auto isStarted = writer.StartArray();
    if (!isStarted) {
        logger().LogError() << "Writing failed for requested file <" << file.GetPath() << ">";
        return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
    }

    // Iterate through all objects, maintaining the order they were read from the file or added run time.
    for (auto& object : kvsData) {
        auto isWritten = writeObject<WriteAccessorWrapper>(writer, object, crcProtected);
        if (!isWritten) {
            logger().LogError() << "Writing failed for requested file <" << file.GetPath() << ">";
            return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
        }
    }

    // add checksum for db if configured
    if (crcProtected) {
        auto checksum = CalculateDbCRC32(kvsData);
        KvsType checksumDb(checksum);
        checksumDb.SetKey(kChecksumDbKey);
        auto isWritten = writeObject<WriteAccessorWrapper>(writer, checksumDb, crcProtected);
        if (!isWritten) {
            logger().LogError() << "Writing failed for requested file <" << file.GetPath() << ">";
            return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
        }
    }

    auto isEnded = writer.EndArray();
    if (!isEnded) {
        logger().LogError() << "Writing failed for requested file <" << file.GetPath() << ">";
        return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
    }
    return {};
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
ara::core::Result<void> writeKvsJsonInitData(kvs_items_t const& kvsData, ManagedFile& file)
{
    bool crcProtected = file.IsCrcProtected();

    ara::core::Span<ara::core::Byte> nullbuffer;
    auto streamRes = file.GetOutputStreamInitData(std::ios_base::out, nullbuffer);
    if (!streamRes) {
        return Result<void>::FromError(streamRes.Error());
    }
    auto stream = std::move(streamRes).Value();

    WriteAccessorWrapper writeAccessorWrapper(UniqueHandle<ReadWriteAccessor>(std::move(stream)));
    rapidjson::PrettyWriter<WriteAccessorWrapper> writer(writeAccessorWrapper);

    // KVS Values stored to a Json array
    auto isStarted = writer.StartArray();
    if (!isStarted) {
        return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
    }

    // Iterate through all objects, maintaining the order they were read from the file or added run time.
    for (auto& object : kvsData) {
        auto isWritten = writeObject<WriteAccessorWrapper>(writer, object, crcProtected);
        if (!isWritten) {
            return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
        }
    }

    // add checksum for db if configured
    if (crcProtected) {
        auto checksum = CalculateDbCRC32(kvsData);
        KvsType checksumDb(checksum);
        checksumDb.SetKey(kChecksumDbKey);
        auto isWritten = writeObject<WriteAccessorWrapper>(writer, checksumDb, crcProtected);
        if (!isWritten) {
            return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
        }
    }

    auto isEnded = writer.EndArray();
    if (!isEnded) {
        return Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
    }
    return {};
}

Result<KvsType> deserializeKvsTypeFromString(String const& str)
{
    rapidjson::StringStream ss(str.c_str());

    JsonReadHandler handler;
    rapidjson::Reader reader;
    reader.Parse(ss, handler);

    auto result = handler.GetResult();
    return result ? Result<KvsType>::FromValue(*result.Value().begin()) : Result<KvsType>::FromError(result.Error());
}

Result<String> serializeKvsTypeToString(kvstype::KvsType const& kvsObject)
{
    std::stringbuf buffer;
    std::ostream os(&buffer);
    rapidjson::OStreamWrapper osw(os);
    rapidjson::PrettyWriter<rapidjson::OStreamWrapper> writer(osw);

    ABORT_IF_FAILED(writeObject(writer, kvsObject, false));

    return Result<String>::FromValue(buffer.str());
}

Result<checksum_type_t> CalculateChecksum(KvsType const& object, bool isFirstCall, checksum_type_t startValue)
{
    rapidjson::StringBuffer tempStringBuffer;
    rapidjson::PrettyWriter<rapidjson::StringBuffer> writer(tempStringBuffer);

    ABORT_IF_FAILED(writer.StartObject());

    ABORT_IF_FAILED(writer.Key("key"));
    ABORT_IF_FAILED(writer.String(object.GetKey().c_str()));

    ABORT_IF_FAILED(writer.Key("value"));
    {
        ABORT_IF_FAILED(writer.StartObject());
        ABORT_IF_FAILED(writeValueObject<rapidjson::StringBuffer>(writer, object, true));
        ABORT_IF_FAILED(writer.EndObject());
    }

    ABORT_IF_FAILED(writer.EndObject());

    if (nullptr == tempStringBuffer.GetString()) {
        ara::core::Abort("Checkcksum base string not found");
    }

    ara::core::String checksumBase(tempStringBuffer.GetString());
    apd::crc::Buffer checksumBuffer{checksumBase.begin(), checksumBase.end()};
    apd::crc::BufferView checksumBufferView{checksumBuffer};
    checksum_type_t checksum = apd::crc::CRC::CalculateCRC32(checksumBufferView, isFirstCall, startValue);

    return Result<checksum_type_t>::FromValue(checksum);
}

}  // namespace kvsparser
}  // namespace per
}  // namespace ara
