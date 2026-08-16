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

#include "uds_transport/uds_message_ext.h"

#include <algorithm>
using std::copy;
#include <iterator>
using std::ostream_iterator;

#include "ara/log/logger.h"
using namespace ara::log;
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;

namespace ara
{
namespace diag
{
namespace uds_transport
{

// ISO 14229-1:2013, Table 2
constexpr static uint8_t s_negativeResponseSid{0x7f};
constexpr static uint8_t s_positiveResponseSidOffset{0x40};

ara::log::LogStream& operator<<(ara::log::LogStream& stream, const UdsMessage& message)
{
    stream << HexFormat(message.GetSa()) << ", " << HexFormat(message.GetTa()) << ", ";

    for (auto i = message.GetPayload().begin(); i != message.GetPayload().end(); i++)
        stream << *i << ", ";

    return stream;
}

std::ostream& operator<<(std::ostream& stream, const UdsMessage& message)
{
    std::ios_base::fmtflags old_flags{stream.flags()};
    std::ios_base::fmtflags new_flags{old_flags | std::ios::right | std::ios::hex | std::ios::showbase};
    stream.flags(new_flags);
    std::streamsize old_width{stream.width()};

    stream << std::hex << message.GetSa() << ", " << message.GetTa() << ", ";
    std::ostream_iterator<int> oit(stream, ", ");
    std::copy(message.GetPayload().begin(), message.GetPayload().end(), oit);

    stream.flags(old_flags);
    stream.width(old_width);
    return stream;
}

bool operator==(const UdsMessage& left, const UdsMessage& right)
{
    if ((left.GetSa() == right.GetSa()) && (left.GetTa() == right.GetTa())
        && (left.GetPayload().size() == right.GetPayload().size())) {
        ByteVector::const_iterator leftIt(left.GetPayload().begin());
        ByteVector::const_iterator rightIt(right.GetPayload().begin());

        while (leftIt != left.GetPayload().end() && rightIt != right.GetPayload().end()) {
            if (*leftIt != *rightIt) {
                return false;
            }
            ++leftIt;
            ++rightIt;
        }
        return true;
    } else {
        return false;
    }
}

// ISO 14229-1:2013, Table 10
enum class RequestPduData : int
{
    ServiceRequestSidOffset = 0,
    DataOffset = 1,
};
// ISO 14229-1:2013, Table 9
enum class SubFunctionRequestPduData : int
{
    ServiceRequestSidOffset = 0,
    SubFunctionOffset = 1,
    DataOffset = 2,
};
// ISO 14229-1:2013, Table 3
enum class NegativeResponsePduData : int
{
    NegativeResponseSidOffset = 0,
    ServiceRequestSidOffset = 1,
    ResponseCodeOffset = 2,
};
// ISO 14229-1:2013, Table 16
enum class PositiveResponsePduData : int
{
    ServiceResponseSidOffset = 0,
    DataOffset = 1,
};
enum class SubFunctionPositiveResponsePduData : int
{
    ServiceResponseSidOffset = 0,
    SubFunctionOffset = 1,
    DataOffset = 2,
};

constexpr static bool IsNegativeResponseSid(const int sid) noexcept
{
    return sid == s_negativeResponseSid;
}

constexpr static bool IsPositiveResponseSid(const int sid) noexcept
{
    // ISO 14229-1:2013, Table 2
    return (sid >= 0x50 && sid <= 0x7E) || (sid >= 0xC3 && sid <= 0xC8) || (sid >= 0xFA && sid <= 0xFE);
}

constexpr static bool HasSubFunctionField(const int sid) noexcept
{
    return sid == 0x10  // SessionControl
        || sid == 0x11  // EcuReset
        || sid == 0x27  // SecurityAccess
        || sid == 0x28  // CommunicationControl
        || sid == 0x3E  // TesterPresent
        || sid == 0x83  // AccessTimingParameter
        || sid == 0x85  // ControlDtcSetting
        || sid == 0x86  // ResponseOnEvent
        || sid == 0x87  // LinkControl
        || sid == 0x2C  // DynamicallyDefineDataIdentifier
        || sid == 0x19  // ReadDtcInformation
        || sid == 0x31;  // RoutineControl
}

UdsMessageExt::UdsMessageExt(const Address source_address,
    const Address target_address,
    const uds_transport::ByteVector& payload)
    : UdsMessage(source_address, target_address, payload)
{ }

bool UdsMessageExt::IsNegativeResponseMessage() const
{
    const auto& payload = GetPayload();

    return !payload.empty()
        && IsNegativeResponseSid(payload.at(static_cast<int>(NegativeResponsePduData::NegativeResponseSidOffset)));
}

bool UdsMessageExt::IsPositiveResponseMessage() const
{
    const auto& payload = GetPayload();

    return !payload.empty()
        && IsPositiveResponseSid(payload.at(static_cast<int>(PositiveResponsePduData::ServiceResponseSidOffset)));
}

ara::core::Optional<uint8_t> UdsMessageExt::GetRequestSid() const
{
    const auto& payload = GetPayload();
    ara::core::Optional<uint8_t> sid;
    using size_type = std::decay<decltype(payload)>::type::size_type;

    if (IsNegativeResponseMessage()) {
        auto offset = static_cast<size_type>(NegativeResponsePduData::ServiceRequestSidOffset);
        if (payload.size() > offset)
            sid = payload[offset];
    } else if (IsPositiveResponseMessage()) {
        auto offset = static_cast<size_type>(PositiveResponsePduData::ServiceResponseSidOffset);
        if (payload.size() > offset)
            sid = payload[offset] - 0x40;
    } else {
        auto offset = static_cast<size_type>(RequestPduData::ServiceRequestSidOffset);
        if (payload.size() > offset)
            sid = payload[offset];
    }

    return sid;
}

ara::core::Optional<uint8_t> UdsMessageExt::GetNrc() const
{
    const auto& payload = GetPayload();
    ara::core::Optional<uint8_t> nrc;
    using size_type = std::decay<decltype(payload)>::type::size_type;

    if (IsNegativeResponseMessage()) {
        auto offset = static_cast<size_type>(NegativeResponsePduData::ResponseCodeOffset);
        if (payload.size() > offset)
            nrc = payload[offset];
    }

    return nrc;
}

bool UdsMessageExt::ShouldSuppressPositiveResponse() const
{
    const auto& payload = GetPayload();

    if (!IsNegativeResponseMessage() && !IsPositiveResponseMessage()) {
        auto sid = GetRequestSid();
        if (sid.has_value() && HasSubFunctionField(*sid)) {
            using size_type = std::decay<decltype(payload)>::type::size_type;
            auto offset = static_cast<size_type>(SubFunctionRequestPduData::SubFunctionOffset);
            // Check the bit
            return payload.size() > offset && (payload[offset] & 0x80) == 0x80;
        }
        // Don't suppress, if no sub-function field (e.g. service doesn't have sub-functions)
        return false;
    }

    // Suppress, because it's non-sense to have response for response message
    return true;
}

ara::core::Optional<uint8_t> UdsMessageExt::GetSubFunction() const
{
    const auto& payload = GetPayload();
    ara::core::Optional<uint8_t> subFunction;
    using size_type = std::decay<decltype(payload)>::type::size_type;

    if (!IsNegativeResponseMessage()) {
        auto sid = GetRequestSid();
        if (sid.has_value() && HasSubFunctionField(*sid)) {
            if (IsPositiveResponseMessage()) {
                auto offset = static_cast<size_type>(SubFunctionPositiveResponsePduData::SubFunctionOffset);
                if (payload.size() > offset)
                    subFunction = payload[offset] & 0x7F;
            } else {
                auto offset = static_cast<size_type>(SubFunctionRequestPduData::SubFunctionOffset);
                if (payload.size() > offset)
                    subFunction = payload[offset] & 0x7F;
            }
        }
    }

    return subFunction;
}

UdsMessageExt UdsMessageExt::CreatePositiveResponse(const ByteVector& payload) const
{
    // prepend Positive response code for every message
    // also add subfunction when necessary
    auto subfunction = GetSubFunction();
    ByteVector fullPayload(payload.size() + (subfunction.has_value() ? 2 : 1));
    auto dest = fullPayload.begin();
    *dest++ = s_positiveResponseSidOffset + GetRequestSid().value_or(0);
    if (subfunction.has_value()) {
        *dest++ = *subfunction;
    }
    std::copy(payload.begin(), payload.end(), dest);
    return {GetTa(), GetSa(), fullPayload};
}

UdsMessageExt UdsMessageExt::CreateNack(const std::uint8_t negative_response_code) const
{
    const ByteVector payload{// NACK-SID
        s_negativeResponseSid,
        // Originating SID
        GetRequestSid().value_or(0),
        // NRC
        negative_response_code};
    return {GetTa(), GetSa(), payload};
}

UdsMessageExt UdsMessageExt::CreateResponsePending() const
{
    return CreateNack(UdsNegativeResponseCode::kRequestCorrectlyReceived_responsePending);
}

} /* namespace uds_transport */
} /* namespace diag */
} /* namespace ara */
