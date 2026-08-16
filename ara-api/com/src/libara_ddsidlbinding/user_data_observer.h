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

#ifndef ARA_COM_SRC_LIBARA_DDSIDLBINDING_USER_DATA_OBSERVER_H_
#define ARA_COM_SRC_LIBARA_DDSIDLBINDING_USER_DATA_OBSERVER_H_

#include <functional>
#include <memory>

#include <dds/DdsDcpsSubscriptionC.h>

#include "ara/core/map.h"
#include "ara/core/string_view.h"
#include "ara/com/internal/dds_idl/types.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace dds
{

/// @brief The UserDataObserver class
///
/// @uptrace{SWS_CM_11011, 9c45e6d6b7c2eb7268cca5b5fdc0c08e2a549c56}
class UserDataObserver : public virtual OpenDDS::DCPS::LocalObject<DDS::DataReaderListener>
{
public:
    using callback_t = std::function<void(const ara::core::Vector<ara::core::StringView>&)>;

    explicit UserDataObserver(callback_t callback)
        : callback_(callback)
    { }

    void ReadAvailableData(::DDS::DataReader_ptr reader) noexcept;

protected:
    void on_requested_deadline_missed(::DDS::DataReader_ptr reader,
        const ::DDS::RequestedDeadlineMissedStatus& status) override;

    void on_requested_incompatible_qos(::DDS::DataReader_ptr reader,
        const ::DDS::RequestedIncompatibleQosStatus& status) override;

    void on_sample_rejected(::DDS::DataReader_ptr reader, const ::DDS::SampleRejectedStatus& status) override;

    void on_liveliness_changed(::DDS::DataReader_ptr reader, const ::DDS::LivelinessChangedStatus& status) override;

    void on_subscription_matched(::DDS::DataReader_ptr reader, const ::DDS::SubscriptionMatchedStatus& status) override;

    void on_sample_lost(::DDS::DataReader_ptr reader, const ::DDS::SampleLostStatus& status) override;

    void on_data_available(::DDS::DataReader_ptr reader) override;

private:
    callback_t callback_;
    ara::core::Map<::DDS::InstanceHandle_t, ara::core::String> availableUserDataQos_;
};

}  // namespace dds
}  // namespace internal
}  // namespace com
}  // namespace ara

#endif  // ARA_COM_SRC_LIBARA_DDSIDLBINDING_USER_DATA_OBSERVER_H_
