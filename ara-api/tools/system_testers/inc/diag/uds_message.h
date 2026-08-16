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
 * @brief   Class which represents a UDS message
 * @note    Project: Adaptive Platform Test Applications
 * @ingroup DiagnosticTester
 */

#ifndef LIB_LIBDMCOMMON_INCLUDE_DCM_CONNECTION_UDS_MESSAGE_H_
#define LIB_LIBDMCOMMON_INCLUDE_DCM_CONNECTION_UDS_MESSAGE_H_

#include <gtest/gtest_prod.h>

#include <cstdint>
#include <stdexcept>
#include <vector>
#include <iterator>
#include <ostream>
#include <tuple>

#include "multi_byte_type.h"
#include "payload.h"
#include "uds_error_code.h"
#include "uds_services.h"

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DIAGNOSTICS
{

/** First byte of negative response */
static const uint8_t kUdsNackSid{0x7f};
/** Offset on SID in positive response */
static const uint8_t kUdsResponseSidOffset{0x40};
/** Bitmask to suppress negative response */
static const uint8_t kSuppressPositiveResponseBitMask = 0x80;

/**
 * @brief class which represents a UDS message
 */
class UdsMessage : public PayloadOwner<uint16_t>
{
    friend class DoIpConnection;

public:
    /**
     * @brief type for Uds source&target addresses
     */
    typedef uint16_t AddressType;

private:
    /** UDS source address */
    AddressType source_address_;
    /** UDS target address */
    AddressType target_address_;

public:
    /**
     * @brief Constructor for UdsMessage
     *
     * @param source_address The source address of the uds message.
     * @param target_address The target address of the uds message.
     * @param payload The payload of the uds message.
     */
    UdsMessage(const AddressType source_address, const AddressType target_address, const ByteVector& payload);

    /**
     * @brief Constructor of UdsMessage.
     *
     * @param source_address The source address of the uds message.
     * @param target_address The target address of the uds message.
     */
    UdsMessage(const AddressType source_address, const AddressType target_address);

    /**
     * @brief Constructor of UdsMessage.
     *
     * @param source_address The source address of the uds message.
     * @param target_address The target address of the uds message.
     * @param begin Begin of the payload.
     * @param end End of the payload.
     */
    template <typename InputIterator>
    UdsMessage(const AddressType source_address,
        const AddressType target_address,
        InputIterator begin,
        const InputIterator& end)
        : PayloadOwner<uint16_t>(begin, end)
        , source_address_(source_address)
        , target_address_(target_address)
    { }
    virtual ~UdsMessage();

    /**
     * @brief Get the source address of the uds message.
     * @return The source address of the uds message.
     */
    inline AddressType GetSa() const
    {
        return source_address_;
    }

    /**
     * @brief Get the target address of the uds message.
     * @return The target address of the uds message.
     */
    inline AddressType GetTa() const
    {
        return target_address_;
    }

    /**
     * @brief Get a bool flag whether message is negative response or not
     * @return A bool flag wich returns true if message is negative response or not
     */
    inline bool IsNegativeResponseMessage() const
    {
        return GetSid() == kUdsNackSid;
    }
    /**
     * @brief Get the service id of the uds message.
     * @return The service id of the uds message.
     */
    inline uint8_t GetSid() const
    {
        if (payload_.size() > 0) {
            return payload_.at(kUdsPayloadSidOffset);
        } else {
            throw std::out_of_range("UdsMessage payload has insufficient size.");
        }
    }

    /**
     * @brief Get the total length of the uds message in bytes.
     * @return total length in bytes.
     */
    inline uint16_t GetTotalLength()
    {
        return (sizeof(source_address_) + sizeof(target_address_) + GetSize());
    }
};

std::ostream& operator<<(std::ostream& stream, const UdsMessage& message);
bool operator==(const UdsMessage& left, const UdsMessage& right);

} /* namespace DIAGNOSTICS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */

#endif  // LIB_LIBDMCOMMON_INCLUDE_DCM_CONNECTION_UDS_MESSAGE_H_
