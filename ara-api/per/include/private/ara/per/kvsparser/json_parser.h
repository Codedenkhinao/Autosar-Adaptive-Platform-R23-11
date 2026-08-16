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

#ifndef ARA_PER_KVSPARSER_JSON_PARSER_H_
#define ARA_PER_KVSPARSER_JSON_PARSER_H_

#include "ara/per/kvstype/kvs_type.h"
#include "ara/per/fileaccess/per_managed_physical_file.h"

#include "apd/crc/crc.h"
#include "ara/core/result.h"
#include "ara/core/string.h"

#include <list>
#include <memory>
#include <fstream>

namespace ara
{
namespace per
{
namespace kvsparser
{

/// @brief Internal presentation type for KVSType objects list
using kvs_items_t = std::list<ara::per::kvstype::KvsType>;

/// @brief Parses a json document, which is expected to follow the KVS-schema.
///
/// @param file a source file
///
/// @returns Result containing list of KVSType pointers in the same order they were read in case of success
///          Result containing error otherwise
/// @returns PerErrc::kIntegrityCorrupted in case of wrong crc
ara::core::Result<kvs_items_t> parseKvsJson(const ManagedFile& file);

/// @brief Parses a json document, which is expected to follow the KVS-schema.
///
/// @param data is a json string to be parsed
///
/// @returns Result containing list of KVSType pointers in the same order they were read in case of success
///          Result containing error otherwise
ara::core::Result<kvs_items_t> parseKvsJsonFromString(ara::core::String const& data);

/// @brief Writes the list of KVSObjects to a file following the KVS-Schema.
///
/// @param kvsData the list of KVS objects to be saved
/// @param file a target file
///
/// @returns Default Result object in case of success
///          Result containing error otherwise
ara::core::Result<void> writeKvsJson(kvs_items_t const& kvsData, ManagedFile& file);

/// @brief Writes the list of KVSObjects to a file following the KVS-Schema and skip IsReadOnly check.
/// This method should ONLY be used to write init data to read-only files.
///
/// @param kvsData the list of KVS objects to be saved
/// @param file a target file
///
/// @returns Default Result object in case of success
///          Result containing error otherwise
ara::core::Result<void> writeKvsJsonInitData(kvs_items_t const& kvsData, ManagedFile& file);

/// @brief Tries to parse a KvsType object from given serialized format.
///
/// The given string should follow the json format for a KvsType.
///
/// @param str the json string to be parsed
///
/// @returns Result containing parsed KvsType in case of success
///          Result containing Error otherwise
ara::core::Result<ara::per::kvstype::KvsType> deserializeKvsTypeFromString(ara::core::String const& str);

/// @brief Serializes a KVS object to string.
///
/// @param kvsObject the KvsType object to be serialized
///
/// @returns Result with serialized the string representation of given @a kvsObject if succeeded
///          Result with Error otherwise
ara::core::Result<ara::core::String> serializeKvsTypeToString(ara::per::kvstype::KvsType const& kvsObject);
/// @brief Internal presentation type for the checksum, currently crc32.
using checksum_type_t = std::uint32_t;

/// @brief A helper for calculating the checksum from the string repr. of an object.
///
/// @uptrace{SWS_PER_00318, 46f59027eae4e240e8fb6a8128b68e3c90e5c09css}
/// @param object the KvsType object of which a CRC shall be calculated
/// @returns Result containing CRC checksum of given @a object in case of success
ara::core::Result<checksum_type_t> CalculateChecksum(ara::per::kvstype::KvsType const& object,
    bool isFirstCall = true,
    checksum_type_t startValue = apd::crc::CRC::startValueCrc32);

}  // namespace kvsparser
}  // namespace per
}  // namespace ara

#endif  // ARA_PER_KVSPARSER_JSON_PARSER_H_
