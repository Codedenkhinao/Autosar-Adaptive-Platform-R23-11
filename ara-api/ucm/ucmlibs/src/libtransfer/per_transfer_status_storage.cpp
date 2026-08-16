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

#include "transfer/per_transfer_status_storage.h"
#include "ara/per/key_value_storage.h"

namespace ara
{
namespace ucm
{
namespace libs
{

TransferStatusKvs::TransferStatusKvs(ara::core::String modelIdentifier)
// : kvs_{ara::per::OpenKeyValueStorage(ara::core::InstanceSpecifier(modelIdentifier)).ValueOrThrow()}
{
    (void)modelIdentifier;
}

TransferStatusKvs::TransferStatusKvs(TransferStatusKvs&& from)
// : kvs_{std::move(from.kvs_)}
{
    (void)from;
}

TransferStatusKvs::TransferStatusKvs()
// : kvs_{nullptr}
{ }

void TransferStatusKvs::StoreStatus(ara::core::StringView key, const ara::core::Array<std::uint64_t, 4> status)
{
    (void)key;
    (void)status;
    // if (kvs_) {
    //     kvs_->SetValue(key, status).ValueOrThrow();
    //     kvs_->SyncToStorage();
    // }
}

ara::core::Optional<TransferStatusKvs::value_type> TransferStatusKvs::GetStatus(ara::core::StringView key) const
{
    (void)key;
    return {};
    // if (kvs_ && (kvs_->KeyExists(key).ValueOrThrow())) {
    //     return kvs_->GetValue<TransferStatusKvs::value_type>(key).ValueOrThrow();
    // }
    // return {};
}

void TransferStatusKvs::RemoveStatus(ara::core::StringView key)
{
    (void)key;
    // if (kvs_) {
    //     kvs_->RemoveKey(key).ValueOrThrow();
    //     kvs_->SyncToStorage();
    // }
}

}  // namespace libs
}  // namespace ucm
}  // namespace ara
