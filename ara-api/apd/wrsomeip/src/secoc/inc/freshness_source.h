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

#ifndef LIB_LIBSECOC_COMMON_INCLUDE_ARA_COM_SECOC_FRESHNESS_SOURCE_H_
#define LIB_LIBSECOC_COMMON_INCLUDE_ARA_COM_SECOC_FRESHNESS_SOURCE_H_

#include <array>
#include <cstdint>
#include <system_error>

namespace ara
{
namespace com
{
namespace secoc
{

/**
 * \brief Abstract base class for freshness value implementations
 */
class FreshnessSource
{
public:
    /**
     * \brief The maximum number of bytes that a freshness value take
     */
    static constexpr std::uint8_t kMaxNumFreshnessByte = 8;

    /**
     * \brief Get the freshness verify value for the given PDU freshness and number of attempts
     * \param[in] parsed_freshness The freshness value parsed from the received PDU
     * \param[in] transmit_length The length in bit of the freshness value actually transmitted
     * \param[in] attempts The number of attempts that have already been made to verify the PDU
     * \param[out] error_code The error_code to be used to indicate errors
     * \return The determined freshness verify value in big endian byte array representation
     */
    virtual std::array<std::uint8_t, kMaxNumFreshnessByte>& GetReceiveFreshness(std::uint64_t parsed_freshness,
        std::uint8_t transmit_length,
        std::uint32_t attempts,
        std::error_code& error_code)
        = 0;

    /**
     * \brief Get the transmit freshness value
     * \return The next freshness value to be used for authentication in big endian byte array representation
     */
    virtual std::array<std::uint8_t, kMaxNumFreshnessByte>& GetTransmitFreshness() = 0;

    /**
     * \brief Get the freshness id
     * \return The next freshness id of the source
     */
    virtual uint8_t GetFreshnessId() = 0;

    /**
     * \brief Get the actual length of the freshness value
     * \return The actual length in bit of the freshness value
     */
    virtual std::uint8_t GetValueLength() = 0;

    /**
     * \brief Used by the sink to notify the freshness source about the verification
     * \param success TRUE if the last verification was successful, otherwise FALSE
     */
    virtual void ReportVerificationStatus(bool success) = 0;

    /**
     * \brief Increment the underlying freshness value
     */
    virtual void Increment() = 0;

    virtual ~FreshnessSource() = default;
};

}  // namespace secoc
}  // namespace com
}  // namespace ara

#endif  // LIB_LIBSECOC_COMMON_INCLUDE_ARA_COM_SECOC_FRESHNESS_SOURCE_H_
