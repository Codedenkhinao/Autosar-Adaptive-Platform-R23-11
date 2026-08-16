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

#ifndef ARA_EXEC_INTERNAL_EXECUTION_ORDERING_H_
#define ARA_EXEC_INTERNAL_EXECUTION_ORDERING_H_

#include "ara/exec/internal/process.h"

#include "ara/core/string.h"
#include "ara/core/map.h"

#include <functional>

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief This class defines a strict weak ordering on applications based on their dependency graph.
///
/// The ordering is defines as follows:
///   - a < b if b has a (transitive) dependency upon a
///   - a == b otherwise
///
/// @uptrace{SWS_EM_01050, fe701f135a3053cf98df51c79922032388a617cc}
/// @uptrace{SWS_EM_01051, 1530d12f2413a082e942bb0dca3e86f5a8b32538}
class ExecutionOrdering final
{
private:
    typedef ara::core::Map<ara::core::String, Process::DependencyCollectionType> DependencyMap;
    DependencyMap dependencies_;

public:
    ExecutionOrdering(ara::core::Vector<std::shared_ptr<Process>>& applications);

    /// @brief Determines whether right depends on left.
    ///
    /// @param left Process to be compared
    /// @param right Process to be compared
    ///
    /// @returns true if right has a dependency on left, false otherwise.
    bool operator()(const Process& left, const Process& right) const;

    /// @brief Determines whether this oderding is valid.
    ///
    /// An ExecutionOrdering is valid when there are no cycles in the dependency graph of the applications.
    bool IsValid() const;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_EXECUTION_ORDERING_H_
