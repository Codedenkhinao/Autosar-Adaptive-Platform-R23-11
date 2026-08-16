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

/**
 * \file
 */

#include "ara/com/internal/vsomeip/vsomeip_error.h"
#include <ara/com/internal/vsomeip/vsomeip_marshalling.h>
#include <functional>
#include <cassert>
#include <typeinfo>

//#pragma push_macro("NDEBUG")
//#define NDEBUG

namespace ara
{
namespace com
{
namespace internal
{
namespace vsomeip
{
namespace common
{
namespace error
{

ara::core::Map<ara::core::String, SerializeFunction> Factory::serializationFunctions;
ara::core::Map<std::uint8_t, DeserializeFunction> Factory::deserializationFunctions;

void Factory::registerSerializationFoo(
    //    const ara::com::ApplicationErrorException& error,
    const ara::core::String& errorTypeName,
    SerializeFunction serialize)
{
    Factory::serializationFunctions[errorTypeName] = serialize;
}

void Factory::registerDeserializationFoo(std::uint8_t errorCode, DeserializeFunction deserialize)
{
    Factory::deserializationFunctions[errorCode] = deserialize;
}

void Factory::serialize(const ara::com::ApplicationErrorException& error, ara::core::Vector<::vsomeip::byte_t>& dst)
{
    auto i = Factory::serializationFunctions.find(typeid(error).name());
    assert(i != Factory::serializationFunctions.end());
    i->second(error, dst);
}

std::exception_ptr Factory::deserialize(std::uint8_t errorCode, ::vsomeip::payload& payload)
{
    auto i = Factory::deserializationFunctions.find(errorCode);
    std::exception_ptr error;
    if (i != Factory::deserializationFunctions.end()) {
        error = i->second(payload);
    } else {
        // The error code is not a key in the map, it might mean that this error is not supported.
        // Set a general exception to indicate it to the application.
        error = std::make_exception_ptr(::ara::com::Exception(std::string("ErrorCode not found in the map!")));
    }
    return error;
}

}  // namespace error
}  // namespace common
}  // namespace vsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara

//#pragma pop_macro("NDEBUG")
