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

#include "uds_message.h"

#include <algorithm>

#include "common_types.h"

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DIAGNOSTICS
{

UdsMessage::UdsMessage(const AddressType source_address, const AddressType target_address, const ByteVector& payload)
    : PayloadOwner<uint16_t>(payload)
    , source_address_(source_address)
    , target_address_(target_address)
{ }

UdsMessage::UdsMessage(const AddressType sourceAddress, const AddressType targetAddress)
    : source_address_(sourceAddress)
    , target_address_(targetAddress)
{ }

UdsMessage::~UdsMessage()
{ }

/**
 * Definition of the stream operator for UdsMessage objects
 */
std::ostream& operator<<(std::ostream& stream, const UdsMessage& message)
{
    std::ios_base::fmtflags old_flags{stream.flags()};
    std::ios_base::fmtflags new_flags{old_flags | std::ios::right | std::ios::hex | std::ios::showbase};
    stream.flags(new_flags);
    std::streamsize old_width{stream.width()};

    stream << std::hex << message.GetSa() << ", " << message.GetTa() << ", ";
    std::ostream_iterator<int> oit(stream, ", ");
    std::copy(message.payload_.begin(), message.payload_.end(), oit);

    stream.flags(old_flags);
    stream.width(old_width);
    return stream;
}

/**
 * Definition of the == operator for UdsMessage objects
 */
bool operator==(const UdsMessage& left, const UdsMessage& right)
{
    if ((left.GetSa() == right.GetSa()) && (left.GetTa() == right.GetTa())
        && (left.payload_.size() == right.payload_.size())) {
        ByteVector::const_iterator leftIt(left.payload_.begin());
        ByteVector::const_iterator rightIt(right.payload_.begin());

        while (leftIt != left.payload_.end() && rightIt != right.payload_.end()) {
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

} /* namespace DIAGNOSTICS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */
