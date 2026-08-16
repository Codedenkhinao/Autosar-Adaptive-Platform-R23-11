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

#include "ara/com/internal/wrsomeip/wrapper/wrsomeip_payload_wrapper.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace wrsomeip
{
namespace wrapper
{

WrsomeipPayload::WrsomeipPayload()
    : data_()
{ }

WrsomeipPayload::WrsomeipPayload(const byte_t* _data, length_t i_size)
{
    data_.assign(_data, _data + i_size);
}

WrsomeipPayload::WrsomeipPayload(const std::vector<byte_t>& _data)
    : data_(_data)
{ }

bool WrsomeipPayload::operator==(const WrsomeipPayload& _other)
{
    bool is_equal(true);
    try {
        const WrsomeipPayload& other = dynamic_cast<const WrsomeipPayload&>(_other);
        is_equal = (data_ == other.data_);
    } catch (...) {
        is_equal = false;
    }
    return is_equal;
}

SomeIpPayload WrsomeipPayload::cast_to_wrsomeip_payload(WrsomeipPayload& wrapped_payload)
{
    SOMEIP_PAYLOAD* ret = someipPayloadNew(wrapped_payload.get_data(), wrapped_payload.get_length());
    return ret;
}

byte_t* WrsomeipPayload::get_data()
{
    return data_.data();
}

void WrsomeipPayload::set_data(const byte_t* _data, size_t _length)
{
    data_.assign(_data, _data + _length);
    _size = _length;
}

void WrsomeipPayload::set_data(const std::vector<byte_t>& _data)
{
    data_ = _data;
}

void WrsomeipPayload::set_data(std::vector<byte_t>&& _data)
{
    data_ = std::move(_data);
}

length_t WrsomeipPayload::get_length() const
{
    return length_t(data_.size());
}

}  // namespace wrapper
}  // namespace wrsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara
