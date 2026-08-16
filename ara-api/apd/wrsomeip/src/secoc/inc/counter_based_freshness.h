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

#ifndef LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_COUNTER_BASED_FRESHNESS_H_
#define LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_COUNTER_BASED_FRESHNESS_H_

#include <cstdint>

#include "freshness_source.h"

namespace ara
{
namespace com
{
namespace secoc
{

/**
 * \brief Class for counter based freshness
 */
class CounterBasedFreshness : public FreshnessSource
{

public:
    /**
     * \brief Constructor
     *
     * \param[in] freshness_value_length length of the freshness value
     */
    explicit CounterBasedFreshness(std::uint8_t freshness_id);

    /**
     * \brief Destructor
     */
    virtual ~CounterBasedFreshness();

    /**
     * \brief Get the freshness verify value for the given PDU freshness and number of attempts
     * \param[in] parsed_freshness The freshness value parsed from the received PDU
     * \param[in] transmit_length The length in bit of the freshness value actually transmitted
     * \param[in] attempts The number of attempts that have already been made to verify the PDU
     * \param[out] error_code The error_code to be used to indicate errors
     * \return The determined freshness verify value in big endian byte array representation
     */
    std::array<std::uint8_t, FreshnessSource::kMaxNumFreshnessByte>& GetReceiveFreshness(std::uint64_t parsed_freshness,
        std::uint8_t transmit_length,
        std::uint32_t attempts,
        std::error_code& error_code) override;

    /**
     * \brief Get the transmit freshness value
     * \return The next freshness value to be used for authentication in big endian byte array representation
     */
    std::array<std::uint8_t, FreshnessSource::kMaxNumFreshnessByte>& GetTransmitFreshness() override;

    /**
     * \brief Get the actual length of the freshness value
     * \return The actual length in bit of the freshness value
     */
    std::uint8_t GetValueLength() override;

    /**
     * \brief Used by the sink to notify the freshness source about the verification
     * \param success TRUE if the last verification was successful, otherwise FALSE
     */
    void ReportVerificationStatus(bool success) override;

    /**
     * \brief Get the freshness id
     * \return The next freshness id of the source
     */
    uint8_t GetFreshnessId() override;

    /**
     * \brief Increment the underlying freshness value
     */
    void Increment() override;

    /**
     * \brief Convert freshness value to array
     * \param[in] freshness_value freshness value
     * \param[out] freshness_array freshness as array
     */
    static void ConvertFreshnessToArray(const uint64_t freshness_value,
        std::array<std::uint8_t, FreshnessSource::kMaxNumFreshnessByte>& freshness_array);

    /**
     * \brief Convert array to freshness value
     * \param[in] freshness_array freshness as array
     * \return freshness_array freshness as value
     */
    static uint64_t ConvertArrayToFreshness(
        const std::array<std::uint8_t, FreshnessSource::kMaxNumFreshnessByte>& freshness_array);

protected:
    /**
     * \brief Freshness value length
     */
    std::uint8_t freshness_value_length_;

    /**
     * \brief Freshness id
     */
    uint8_t freshness_id_;

    /**
     * \brief Freshness Counter
     */
    std::uint64_t freshness_counter_;

    /**
     * \brief Freshness Counter transformed into array for transmission
     */
    std::array<std::uint8_t, FreshnessSource::kMaxNumFreshnessByte> tx_freshness_;

    /**
     * \brief Freshness Counter transformed into array for reception
     */
    std::array<std::uint8_t, FreshnessSource::kMaxNumFreshnessByte> rx_freshness_;

    /**
     * \brief Updates the freshness arrays
     */
    void UpdateFreshnessArrays();
};

}  // namespace secoc
}  // namespace com
}  // namespace ara

#endif  // LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_COUNTER_BASED_FRESHNESS_H_
