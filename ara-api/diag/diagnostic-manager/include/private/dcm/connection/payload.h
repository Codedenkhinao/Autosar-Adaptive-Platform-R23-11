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

#ifndef LIB_LIBDMCOMMON_INCLUDE_DCM_CONNECTION_PAYLOAD_H_
#define LIB_LIBDMCOMMON_INCLUDE_DCM_CONNECTION_PAYLOAD_H_

#include <cstddef>
#include <cstdint>

#include "ara/diag/uds_transport/protocol_types.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace connection
{

enum UdsPayloadParamOffsets : uint8_t
{
    kUdsPayloadSidOffset = 0,
    kUdsPayloadSubFuncOffset = 1,
    kUdsPayloadDataOffset = 2
};
enum UdsNegativeResponseOffsets : uint8_t
{
    kUdsNegativeResponseSidOffset = 0,
    kUdsNegativeResponseRequestSidOffset = 1,
    kUdsNegativeResponseCodeOffset = 2
};
/**
 *  /brief This is the base class containing payload related data
 */
template <typename PayloadLengthType>
class PayloadOwner
{
public:
    /**
     * \brief Type of the payloadLength field.
     */
    typedef PayloadLengthType PayloadLength;

    /**
     * \brief Constructor of PayloadOwner.
     *
     * \param begin Begin of the payload.
     * \param end End of the payload.
     */
    template <typename InputIterator>
    PayloadOwner(InputIterator begin, const InputIterator& end)
    {
        payload_.insert(payload_.begin(), begin, end);
    }

    /**
     * \brief Constructor of PayloadOwner.
     *
     * \param payload The payload.
     */
    explicit PayloadOwner(const uds_transport::ByteVector& payload)
    {
        payload_.reserve(payload.size());
        payload_.insert(payload_.begin(), payload.begin(), payload.end());
    }

    PayloadOwner() = default;

    virtual ~PayloadOwner() = default;

    PayloadOwner(const PayloadOwner&) = default;
    PayloadOwner(PayloadOwner&&) noexcept = default;
    PayloadOwner& operator=(const PayloadOwner&) = default;
    PayloadOwner& operator=(PayloadOwner&&) noexcept = default;

    /**
     * payload of DoIp and Uds messages.
     */
    uds_transport::ByteVector payload_;

    /**
     * Returns size in Bytes of rawPayload.
     */
    inline size_t GetSize() const
    {
        return payload_.size();
    }

    /**
     * \brief This resizes the payload field.
     *
     * \param payload_length This is the size to which the payload field is adjusted.
     * \param force Not used in the current implementation.
     */
    inline virtual void SetPayloadLength(PayloadLength payload_length, bool /*force*/ = false)
    {
        payload_.resize(payload_length);
    }
};

} /* namespace connection */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif /* LIB_LIBDMCOMMON_INCLUDE_DCM_CONNECTION_PAYLOAD_H_ */
