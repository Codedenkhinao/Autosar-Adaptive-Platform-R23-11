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

#include <limits>
#include <system_error>

#include <counter_based_freshness.h>
#include <error_code.h>

namespace ara
{
namespace com
{
namespace secoc
{

CounterBasedFreshness::CounterBasedFreshness(std::uint8_t freshness_id)
    : freshness_value_length_(16u)
    , freshness_counter_(0)
    , freshness_id_(freshness_id)
{
    ConvertFreshnessToArray(freshness_counter_, tx_freshness_);
}

CounterBasedFreshness::~CounterBasedFreshness()
{ }

std::array<std::uint8_t, FreshnessSource::kMaxNumFreshnessByte>& CounterBasedFreshness::GetReceiveFreshness(
    std::uint64_t parsed_freshness,
    std::uint8_t transmit_length,
    std::uint32_t attempts,
    std::error_code& error_code)
{
    uint64_t tmp_freshness = freshness_counter_;

    for (uint32_t attempt = 0; attempt < attempts; ++attempt) {
        if (tmp_freshness < std::numeric_limits<uint64_t>::max()) {
            ++tmp_freshness;
        } else {
            tmp_freshness = 0;
        }
    }

    if (error_code.value() != -1) {
        if ((transmit_length > 0) && (transmit_length <= std::numeric_limits<uint8_t>::max())) {
            // Cut temporary freshness
            uint64_t pattern = 0;
            for (uint8_t length = 0; length < transmit_length; length++) {
                pattern = pattern << 1;
                pattern++;
            }

            uint64_t cut_tmp_freshness = tmp_freshness & pattern;
            uint64_t cut_parsed_freshness = parsed_freshness & pattern;

            if (cut_tmp_freshness == cut_parsed_freshness) {
                // freshness valid: transfer tmp_freshness in rx_freshness_
                ConvertFreshnessToArray(tmp_freshness, rx_freshness_);
            } else {
                error_code = make_error_code(ara::com::secoc::SecocErrc::FreshnessError);
            }
        }
    }

    return rx_freshness_;
}

std::array<std::uint8_t, FreshnessSource::kMaxNumFreshnessByte>& CounterBasedFreshness::GetTransmitFreshness()
{
    return tx_freshness_;
}

std::uint8_t CounterBasedFreshness::GetValueLength()
{
    return freshness_value_length_;
}

void CounterBasedFreshness::ReportVerificationStatus(bool success)
{
    if (success) {
        // Update freshness values
        freshness_counter_ = ConvertArrayToFreshness(rx_freshness_);
        Increment();
    }
}

void CounterBasedFreshness::Increment()
{
    if (freshness_counter_ < std::numeric_limits<uint64_t>::max()) {
        ++freshness_counter_;
    } else {
        freshness_counter_ = 0;
    }
    // Update freshness values
    UpdateFreshnessArrays();
}

void CounterBasedFreshness::ConvertFreshnessToArray(const uint64_t freshness_value,
    std::array<std::uint8_t, FreshnessSource::kMaxNumFreshnessByte>& freshness_array)
{
    for (uint8_t index = 0; index < FreshnessSource::kMaxNumFreshnessByte; index++) {
        freshness_array[(FreshnessSource::kMaxNumFreshnessByte - 1) - index]
            = static_cast<uint8_t>(freshness_value >> (index * 8));
    }
}

uint64_t CounterBasedFreshness::ConvertArrayToFreshness(
    const std::array<std::uint8_t, FreshnessSource::kMaxNumFreshnessByte>& freshness_array)
{
    uint64_t freshness = 0;
    for (uint8_t index = 0; index < FreshnessSource::kMaxNumFreshnessByte; index++) {
        freshness = freshness + (freshness_array[index] << (((FreshnessSource::kMaxNumFreshnessByte - 1) - index) * 8));
    }

    return freshness;
}

void CounterBasedFreshness::UpdateFreshnessArrays()
{
    ConvertFreshnessToArray(freshness_counter_, rx_freshness_);
    ConvertFreshnessToArray(freshness_counter_, tx_freshness_);
}

uint8_t CounterBasedFreshness::GetFreshnessId()
{
    return freshness_id_;
}

} /* namespace secoc */
} /* namespace com */
} /* namespace ara */
