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

#include "ara/per/kvstype/internal_access.h"
#include "ara/per/kvstype/kvs_type_impl_internal_type.h"

#include "kvs_type_impl.h"

using ara::core::String;
using ara::per::kvsparser::checksum_type_t;

namespace ara
{
namespace per
{
namespace kvstype
{

const checksum_type_t& InternalAccess::GetChecksum(const KvsType& kvstype) noexcept
{
    return kvstype.implPtr_->checksum_;
}

void InternalAccess::SetChecksum(const KvsType& kvstype, checksum_type_t checksum) noexcept
{
    kvstype.implPtr_->checksum_ = checksum;
}

const String& InternalAccess::GetDocumentation(const KvsType& kvstype) noexcept
{
    return kvstype.implPtr_->documentation_;
}

void InternalAccess::SetDocumentation(const KvsType& kvstype, String const& documentation) noexcept
{
    kvstype.implPtr_->documentation_ = documentation;
}

const KvsType::Type& InternalAccess::GetInternalType(const KvsType& kvstype) noexcept
{
    return kvstype.implPtr_->internalType_;
}

void InternalAccess::SetInternalType(const KvsType& kvstype, KvsType::Type internalType) noexcept
{
    kvstype.implPtr_->internalType_ = internalType;
}

KvsTypeInternalType& InternalAccess::GetInternalValue(const KvsType& kvstype) noexcept
{
    return kvstype.implPtr_->internalValue_;
}

void InternalAccess::SetInternalValue(const KvsType& kvstype, const KvsTypeInternalType& internalValue) noexcept
{
    kvstype.implPtr_->internalValue_ = internalValue;
}

const String& InternalAccess::GetKey(const KvsType& kvstype) noexcept
{
    return kvstype.implPtr_->key_;
}

void InternalAccess::SetKey(const KvsType& kvstype, String const& key) noexcept
{
    kvstype.implPtr_->key_ = key;
}

const KvsType::Status& InternalAccess::GetStatus(const KvsType& kvstype) noexcept
{
    return kvstype.implPtr_->status_;
}

void InternalAccess::SetStatus(const KvsType& kvstype, KvsType::Status status) noexcept
{
    kvstype.implPtr_->status_ = status;
}

// ##########################################
// # Delegating method calls to the pointer #
// ##########################################

KvsType::Type InternalAccess::GetType(const KvsType& kvstype) noexcept
{
    return kvstype.implPtr_->GetType();
}

String InternalAccess::getKvsTypeAsString(const KvsType& kvstype, const KvsType::Type& arg) noexcept
{
    return kvstype.implPtr_->getKvsTypeAsString(arg);
}

KvsType::Type InternalAccess::getKvsTypeFromString(const KvsType& kvstype, const String& arg) noexcept
{
    return kvstype.implPtr_->getKvsTypeFromString(arg);
}

}  // namespace kvstype
}  // namespace per
}  // namespace ara
