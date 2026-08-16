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

/// @file Function Group State class models state of prescribed Function Groups.
#ifndef ARA_EXEC_FUNCTION_GROUP_STATE_H_
#define ARA_EXEC_FUNCTION_GROUP_STATE_H_

#include "ara/core/result.h"
#include "ara/core/future.h"
#include "ara/core/string.h"

namespace ara
{
namespace exec
{
namespace
{
const char kDelimiter = 3;
}

class StateClient;

///
/// @brief Class representing Function Group State defined in the meta-model (ARXML).
///
/// @note Once created based on ARXML path, it's internal value stay bounded to it
///       for entire lifetime of an object.
///
/// @uptrace{SWS_EM_02269, 990f7390eefd59798a2ca56ff11ba01418c23349}
///
class FunctionGroupState final
{
public:
    ///
    /// @brief Default constructor.
    /// @param functionGroup stringified meta model identifier (short name path) where path separator is '/'
    /// @param functionGroupState stringified meta model identifier (short name path) where path separator is '/'.
    /// @uptrace{SWS_EM_02324, 7170a6b3b93bebe7618986d4dc298075bbae1792}
    FunctionGroupState(ara::core::StringView functionGroup, ara::core::StringView functionGroupState) noexcept;

    ///
    /// @brief Destructor of the FunctionGroupState instance.
    ///
    /// @uptrace{SWS_EM_02272, a0f4a2db256080a866eaf65b1670bc5a6aaaf3fc}
    ///
    ~FunctionGroupState() noexcept;

    ///
    /// @brief Copy constructor.
    /// @param other FunctionGroupState instance to be copied.
    /// @uptrace{SWS_EM_02325, be740abc490f3f10d1d02858aa2fb624a3a2dcf1}
    FunctionGroupState(const FunctionGroupState& other) noexcept;

    ///
    /// @brief Copy assignment operator.
    /// @param other FunctionGroupState instance to be copied.
    /// @uptrace{SWS_EM_02330, f0236f2aae220ff4f0bd33ba3d8b0ead742bf921}
    FunctionGroupState& operator=(const FunctionGroupState& other) noexcept;

    ///
    /// @brief Move constructor.
    /// @param[in] other FunctionGroupState instance to be moved to a newly constructed object.
    /// @uptrace{SWS_EM_02331, 144d080b8305ca8a0839bbf0448d5649366d486e}
    FunctionGroupState(FunctionGroupState&& other) noexcept;

    ///
    /// @brief Move assignment operator.
    /// @param[in] other FunctionGroupState instance to move to this object.
    /// @uptrace{SWS_EM_02332, 2e15baa8471da09031d70316690d043a60d467c7}
    FunctionGroupState& operator=(FunctionGroupState&& other) noexcept;

    ///
    /// @brief EQ operator to compare with other FunctionGroupState instance.
    ///
    /// @param other - FunctionGroupState instance to compare this one with.
    /// @returns true in case both FunctionGroupStates are representing exactly the same meta-model element,
    ///          false otherwise.
    ///
    /// @uptrace{SWS_EM_02273, 825e461d178e159c30d9eaeaa94fdd482b048e0a}
    ///
    bool operator==(const FunctionGroupState& other) const noexcept;

    ///
    /// @brief UNEQ operator to compare with other FunctionGroupState instance.
    ///
    /// @param other - FunctionGroupState instance to compare this one with.
    /// @returns false in case both FunctionGroupStates are representing
    ///          exactly the same meta-model element, true otherwise.
    ///
    /// @uptrace{SWS_EM_02274, 5534955a658070accfbe96aa595e70be03c8012a}
    ///
    bool operator!=(const FunctionGroupState& other) const noexcept;

private:
    ara::core::String functionGroup_;
    ara::core::String functionGroupState_;

    /// @brief Allow stringification of the FunctionGroupState by printing the group and the state's
    /// metaModelIdentifier.
    friend std::ostream& operator<<(std::ostream& os, const FunctionGroupState& state)
    {
        os << state.functionGroup_ << kDelimiter << state.functionGroupState_;
        return os;
    }

    friend class StateClient;

    /// @brief Getter for FunctionGroup
    /// @return StringView of FunctionGroup
    const ara::core::StringView GetFunctionGroup() const;

    /// @brief Getter for FunctionGroupState
    /// @return StringView of FunctionGroupState
    const ara::core::StringView GetFunctionGroupState() const;
};

}  // namespace exec

}  // namespace ara

#endif  // ARA_EXEC_FUNCTION_GROUP_STATE_H
