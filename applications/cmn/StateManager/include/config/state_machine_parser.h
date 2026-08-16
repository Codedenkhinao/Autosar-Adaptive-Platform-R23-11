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

#ifndef APD_CONFIG_STATEMANAGER_PARSER_H_
#define APD_CONFIG_STATEMANAGER_PARSER_H_

#include "state_machine.h"
#include "apd/manifestreader/manifest_reader.h"

MR_HEADER(apd::sm::config::StateMachine)
    MR_FIELD("name", name)
    MR_FIELD("states", states)
MR_FOOTER

MR_HEADER(apd::sm::config::State)
    MR_FIELD("name", name)
    MR_FIELD("action_list", actionList)
MR_FOOTER

MR_HEADER(apd::sm::config::ActionList)
    MR_FIELD("name", name)
    MR_FIELD("action_items", actionItems)
MR_FOOTER

MR_HEADER(apd::sm::config::ActionItem)
    MR_FIELD("order", order)
    MR_FIELD("action_item", actionItem)
MR_FOOTER

MR_HEADER(apd::sm::config::StateMachineActionItem)
    MR_FIELD("name", name)
    MR_OPTIONAL_FIELD("start", start)
    MR_OPTIONAL_FIELD("stop", stop)
MR_FOOTER

MR_HEADER(apd::sm::config::FunctionGroupStateActionItem)
    MR_FIELD("name", name)
    MR_FIELD("set_function_group_state", function_group_state)
MR_FOOTER

MR_HEADER(apd::sm::config::SyncActionItem)
    MR_FIELD("name", name)
MR_FOOTER

namespace apd
{
namespace sm
{
namespace config
{

/// @brief StateMachineParser.
class StateMachineParser final
{
public:
    /// @brief Opens the state machine data, reads it and saves the data in this class.
    StateMachineParser(ara::core::StringView manifestPath);

    /// @brief Return the list of all StateMachines.
    /// @returns the vector of StateMachines.
    const ara::core::Vector<StateMachine>& GetStateMachines() const
    {
        return stateMachines_;
    }

    /// @brief Return the list of all ActionLists.
    /// @returns the vector of ActionLists.
    const ara::core::Vector<ActionList>& GetActionLists() const
    {
        return actionLists_;
    }

    /// @brief Return the list of all FunctionGroupStateActionItems.
    /// @returns the vector of FunctionGroupStateActionItems.
    const ara::core::Vector<FunctionGroupStateActionItem>& GetFunctionGroupStateActionItems() const
    {
        return functionGroupStateActionItems_;
    }

    /// @brief Return the list of all StateMachineActionItems.
    /// @returns the vector of StateMachineActionItems.
    const ara::core::Vector<StateMachineActionItem>& GetStateMachineActionItems() const
    {
        return stateMachineActionItems_;
    }

    /// @brief Return the list of all SyncActionItems.
    /// @returns the vector of SyncActionItems.
    const ara::core::Vector<SyncActionItem>& GetSyncActionItems() const
    {
        return syncActionItems_;
    }

private:
    ara::core::Vector<StateMachine> stateMachines_;
    ara::core::Vector<ActionList> actionLists_;
    ara::core::Vector<FunctionGroupStateActionItem> functionGroupStateActionItems_;
    ara::core::Vector<StateMachineActionItem> stateMachineActionItems_;
    ara::core::Vector<SyncActionItem> syncActionItems_;

    void ParseStateMachine(std::unique_ptr<apd::manifestreader::Manifest>&);
    void ParseActionList(std::unique_ptr<apd::manifestreader::Manifest>&);
    void ParseFunctionGroupStateActionItem(std::unique_ptr<apd::manifestreader::Manifest>&);
    void ParseStateMachineActionItem(std::unique_ptr<apd::manifestreader::Manifest>&);
    void ParseSyncActionItem(std::unique_ptr<apd::manifestreader::Manifest>&);
};

}  // namespace config
}  // namespace sm
}  // namespace apd

#endif  // APD_CONFIG_STATEMANAGER_PARSER_H_
