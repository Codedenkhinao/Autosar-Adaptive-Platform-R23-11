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

#ifndef ARA_PER_KVSPARSER_JSON_READ_HANDLER_H_
#define ARA_PER_KVSPARSER_JSON_READ_HANDLER_H_

#include <list>
#include <memory>
#include <stack>

#include "ara/core/result.h"
#include "ara/per/kvstype/kvs_type.h"

#include "ara/per/kvsparser/json_parser.h"
#include "rapidjson/reader.h"

namespace ara
{
namespace per
{
namespace kvsparser
{

/// @brief State machine for parsing the KVS JSON format.
///
/// Implements rapidjson's "event" API.
class JsonReadHandler
{
public:
    /// @brief This method is used to get Result containig either parsed items or error code.
    /// should be used only once after parsing process is finished.
    ara::core::Result<kvs_items_t> GetResult();

    /// @brief This method is used for enabling/disabling crc usage.
    void UseCRC(bool use);

    /// @brief Callback for JSON "Bool".
    ///
    /// @param b
    /// @returns whether the operation was successful
    bool Bool(bool b);

    /// @brief Callback for JSON Int (32b).
    ///
    /// @param i
    /// @returns whether the operation was successful
    bool Int(std::int32_t i);

    /// @brief Callback for JSON Int (64b).
    ///
    /// @param i
    /// @returns whether the operation was successful
    bool Int64(std::int64_t i);

    /// @brief Callback for JSON Uint (32b).
    ///
    /// @param u
    /// @returns whether the operation was successful
    bool Uint(std::uint32_t u);

    /// @brief Callback for JSON Uint (64b).
    ///
    /// @param u
    /// @returns whether the operation was successful
    bool Uint64(std::uint64_t u);

    /// @brief Callback for JSON double (and float).
    ///
    /// @param d
    /// @returns whether the operation was successful
    bool Double(double d);

    /// @brief Callback for JSON strings.
    ///
    /// Depending on the current key state, this has different meanings:
    /// If the state is kMainObject and key state is either 'kKey' or 'kDocumentation',
    /// update these fields in the KvsType object that is created currently.
    /// Else, interpret update the value of the KvsType.
    ///
    /// @param str the current string
    /// @returns whether the operation was successful
    bool String(const char* str, rapidjson::SizeType, bool);

    /// @brief Callback for "null" objects, not used.
    ///
    /// @returns whether the operation was successful
    bool Null();

    /// @brief Callback for JSON keys.
    ///
    /// Supported keys: 'key', 'checksum', 'version', 'documentation'.
    /// Special handling for the 'value'-key
    ///
    /// @param str the current string (representing a key)
    /// @returns whether the operation was successful
    bool Key(const char* str, rapidjson::SizeType, bool);

    /// @brief Start reading in a new JSON object.
    ///
    /// @returns whether the operation was successful
    bool StartObject();

    /// @brief End reading in a new JSON object.#
    ///
    /// Supported cases:
    /// End of main-object -> object is ready, store the object.
    /// End of value-oject -> value was parsed, some other key-value pairs can still be found.
    ///
    /// @returns whether the operation was successful
    bool EndObject(rapidjson::SizeType);

    /// @brief No special handling for arrays implemented.
    ///
    /// @returns true
    bool StartArray();

    /// @brief No special handling for arrays implemented.
    ///
    /// @returns true
    bool EndArray(rapidjson::SizeType);

    /// @brief RawNumber not supported.
    ///
    /// @returns false
    bool RawNumber(const char*, rapidjson::SizeType, bool);

private:
    /// @brief Calculates the checksum of item anew, compares the resulting
    /// checksum to the checksum already stored in item.checksum_ and updates the Status accordingly
    ///
    /// @param item The source object for CRC calculation
    bool CompareCrcAndUpdateStatus(ara::per::kvstype::KvsType& item);
    /// @brief Enum that holds parser state constants
    enum class State
    {
        kInit,  ///< default state, no object parsing on-going
        kMainObject,  ///< KVS-object found, expect one of "KeyState" to be found
        kValueObject,  ///< Internal object containing numerical/string/binary value
        kValueList  ///< List of value objects
    };

    /// @brief Enum with constants that hold information on the current key
    enum class KeyState
    {
        kNotActive,  ///< Key is not active
        kKey,  ///< Key with name "key"
        kValue,  ///< key with name "value"
        kChecksum,  ///< key with name "checksum"
        kDocumentation,  ///< key with name "documentation"
        kVersion  ///< key with name version
    };

    /// @brief Holds the current parser state
    State currentState_ = State::kInit;

    /// @brief Holds the current key state
    KeyState keyState_ = KeyState::kNotActive;

    /// @brief The KVS object is constructed in steps, this stores the partial object during the process.
    std::unique_ptr<ara::per::kvstype::KvsType> newItem_;

    /// @brief Ready objects are stored here
    kvs_items_t storingOrder_;

    /// @brief The parser stack of objects
    std::stack<std::unique_ptr<ara::per::kvstype::KvsType>> objectStack_;

    /// @brief The parser stack of corresponding States
    std::stack<State> objectParseStateStack_;

    /// @brief This variable is used to hold the state of each parsed kvs pair.
    bool isCorrupted_ = false;

    /// @brief This variable is used to store error information if any operation failed during parse process
    std::unique_ptr<ara::core::ErrorCode> error_;

    /// @brief This variable is used to control crc calculation and further check.
    bool useCRC_ = false;
};

}  // namespace kvsparser
}  // namespace per
}  // namespace ara

#endif  // ARA_PER_KVSPARSER_JSON_READ_HANDLER_H_
