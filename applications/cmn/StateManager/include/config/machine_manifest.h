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

#ifndef APD_SM_MACHINE_MANIFEST_H
#define APD_SM_MACHINE_MANIFEST_H

#include "groups_and_states.h"
#include "ara/core/string.h"
#include "apd/manifestreader/manifest.h"

#include <memory>

namespace apd
{
namespace sm
{
namespace config
{

struct State final
{
    State() = default;

    explicit State(const ara::core::String& name)
        : name_(name)
    { }

    const ara::core::String& GetName() const noexcept
    {
        return name_;
    }

    ara::core::String name_;
};

struct FunctionGroup final
{
    const ara::core::String& GetName() const noexcept
    {
        return name_;
    }
    const ara::core::Vector<apd::sm::config::State>& GetStates() const noexcept
    {
        return states_;
    }

    ara::core::String name_;
    ara::core::Vector<apd::sm::config::State> states_;
};

class MachineManifest final
{
public:
    explicit MachineManifest(const ara::core::StringView machineManifestPath);

    /// @brief Return the list of all FunctionGroups with their states.
    /// @returns the vector of FunctionGroups together with their FunctionGroupStates.
    /// @uptrace{SWS_SM_00001, 17e7ed350e1ab72ece8f837452d7e6be7d67a693}
    ara::core::Vector<apd::sm::internal::GroupsAndStates>& GetAllGroupsAndStates() noexcept
    {
        return allGroupsAndStates_;
    }

private:
    /// @brief Create a FunctionGroup together with its states.
    /// @param[in] functionGroup the FunctionGroup name.
    /// @param[in] stateList the list of states for this FunctionGroup.
    void CreateFunctionGroup(ara::core::StringView functionGroup,
        const ara::core::Vector<apd::sm::config::State>& stateList);

    /// @brief Create the FunctionGroupStates from the entries read from the Machine Manifest.
    /// @param[in, out] functionGroup the FunctionGroup needed for the FunctionGroupState construction.
    /// @param[in, out] states the list of states read from the Machine Manifest.
    /// @param[in, out] stateVec the list of FunctionGroupStates to be filled.
    void CreateFunctionGroupStates(ara::core::StringView functionGroup,
        const ara::core::Vector<apd::sm::config::State>& states,
        ara::core::Vector<ara::exec::FunctionGroupState>& stateVec);

    /// @brief Extract the states of non-MachineFG Function Groups from the Machine Manifest.
    void ExtractFunctionGroupStates();

    /// @brief Extract the states of MachineFG from the Machine Manifest.
    void ExtractMachineStates();

    ara::core::Vector<apd::sm::internal::GroupsAndStates> allGroupsAndStates_;
    std::unique_ptr<apd::manifestreader::Manifest> machineManifestFile_;
};

}  // namespace config
}  // namespace sm
}  // namespace apd

#endif  // APD_SM_MACHINE_MANIFEST_H
