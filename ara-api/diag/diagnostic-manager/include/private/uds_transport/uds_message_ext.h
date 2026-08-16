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

/// @file

#ifndef APD_ARA_DIAG_UDS_TRANSPORT_UDS_MESSAGE_EXT_HPP_
#define APD_ARA_DIAG_UDS_TRANSPORT_UDS_MESSAGE_EXT_HPP_

#include <cstdint>  // uint8_t
#include <ostream>  // std::ostream

#include "ara/core/optional.h"
#include "ara/log/logger.h"  // ara::log::LogStream

#include "ara/diag/uds_transport/protocol_types.h"
#include "ara/diag/uds_transport/uds_message.h"

namespace ara
{
namespace diag
{
namespace uds_transport
{

class UdsMessageExt : public UdsMessage
{
public:
    UdsMessageExt(const Address source_address,
        const Address target_address,
        const ara::diag::uds_transport::ByteVector& payload = {});

    /**
     * \brief Check whether the message is a negative response message
     * \return True if the message is a negative response, false otherwise
     */
    bool IsNegativeResponseMessage() const;
    /**
     * \brief Check whether the message is a positive response message
     * \return True if the message is a positive response, false otherwise
     */
    bool IsPositiveResponseMessage() const;
    /**
     * \brief Get the original request service id
     * \return The original request service id of the uds message
     */
    ara::core::Optional<uint8_t> GetRequestSid() const;
    /**
     * \brief Get the NRC of the uds message.
     * \return The negative response code of the uds message.
     */
    ara::core::Optional<uint8_t> GetNrc() const;
    /**
     * \brief Check if the suppress positive response bit is set.
     */
    bool ShouldSuppressPositiveResponse() const;
    /**
     * \brief Get the sub-function of the uds message.
     * \return The sub-function of the uds message.
     */
    ara::core::Optional<uint8_t> GetSubFunction() const;
    /**
     * \brief Create a positive response message with source, target address & payload.
     * \return The uds positive response message.
     */
    UdsMessageExt CreatePositiveResponse(const uds_transport::ByteVector& payload = {}) const;

    /**
     * \brief Create a negative response message with source & target address.
     *
     * \param negative_response_code The nrc the response message shall contain.
     * \return The uds negative response message.
     */
    UdsMessageExt CreateNack(const std::uint8_t negative_response_code) const;

    /**
     * \brief Create a response pending message.
     *
     * \return The uds response message.
     */
    UdsMessageExt CreateResponsePending() const;
};

std::ostream& operator<<(std::ostream& stream, const UdsMessage& message);
ara::log::LogStream& operator<<(ara::log::LogStream& stream, const UdsMessage& message);
bool operator==(const UdsMessage& left, const UdsMessage& right);

}  // namespace uds_transport
}  // namespace diag
}  // namespace ara

#endif  // APD_ARA_DIAG_UDS_TRANSPORT_UDS_MESSAGE_EXT_HPP_
