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

#include "ara/exec/function_group_state.h"
#include "ara/exec/exec_error_domain.h"
#include "ara/exec/internal/meta_model_identifier_check.h"

namespace ara
{
namespace exec
{

FunctionGroupState::FunctionGroupState(ara::core::StringView functionGroup,
    ara::core::StringView metaModelIdentifier) noexcept
    : functionGroup_(functionGroup)
    , functionGroupState_(metaModelIdentifier)
{
    // in the current specification no check for the validity of the identifiers is defined at this point

    // alternative to current specification is using a named constructor like before
    // or to define invalid indentifiers as a Violation
}

FunctionGroupState::~FunctionGroupState() noexcept
{ }

FunctionGroupState::FunctionGroupState(const FunctionGroupState& other) noexcept
    : functionGroup_(other.functionGroup_)
    , functionGroupState_(other.functionGroupState_)
{ }

FunctionGroupState::FunctionGroupState(FunctionGroupState&& other) noexcept
    : functionGroup_(std::move(other.functionGroup_))
    , functionGroupState_(std::move(other.functionGroupState_))
{ }

FunctionGroupState& FunctionGroupState::operator=(FunctionGroupState&& other) noexcept
{
    functionGroup_ = std::move(other.functionGroup_);
    functionGroupState_ = std::move(other.functionGroupState_);

    return *this;
}

bool FunctionGroupState::operator==(const FunctionGroupState& other) const noexcept
{
    return functionGroup_ == other.functionGroup_ && functionGroupState_ == other.functionGroupState_;
}

bool FunctionGroupState::operator!=(const FunctionGroupState& other) const noexcept
{
    return !(*this == other);
}

const ara::core::StringView FunctionGroupState::GetFunctionGroup() const
{
    return functionGroup_;
}

const ara::core::StringView FunctionGroupState::GetFunctionGroupState() const
{
    return functionGroupState_;
}

}  // namespace exec
}  // namespace ara
