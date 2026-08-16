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

#include "dcm/conversation/conversation_manager.h"

#include <iostream>
#include <memory>
#include <mutex>
#include <utility>

#include "boost/property_tree/ptree.hpp"

#include "ara/log/logger.h"
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "dcm/conversation/conversation.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace conversation
{

using namespace ara::log;

ConversationManager::ConversationManager(const boost::property_tree::ptree& config)
    : thread_pool_(config.get<int>("WorkerThreads"))
    , current_request_handle_(0)
    , last_conversation_id_(kConversationIdMax)
    , diagnostic_status_(ara::com::InstanceIdentifier(
                             ("SOME/IP:" + std::to_string(config.get<int>("cmwDiagStatusSvcInstId"))).c_str()),
          this)
    , log_(CreateLogger("CNVM", "ConversationManager context"))
{
    for (auto it : config.get_child("p2Timings")) {
        SessionType session_type = SessionType(it.second.get<uint8_t>("Session"));
        const boost::property_tree::ptree& timing = it.second.get_child("timing");
        Conversation::P2Timings timings = {std::chrono::milliseconds(timing.get<std::chrono::milliseconds::rep>("p2")),
            std::chrono::milliseconds(timing.get<std::chrono::milliseconds::rep>("p2_star"))};

        session_p2_timeout_map_.emplace(session_type, timings);
    }
    diagnostic_status_.CurrentActiveProtocols.Update(ara::diag::ProtocolStatusTypeArray{});
}

ConversationManager::~ConversationManager()
{
    // Break the cycle between connection and conversation
    for (auto it : conversations_) {
        it.second->UpdateConnection(nullptr);
    }
    thread_pool_.Stop();
}

Conversation::Ptr ConversationManager::FindOrCreateConversation(const UdsMessageExt& message,
    connection::Connection::Ptr connection)
{
    std::lock_guard<std::recursive_mutex> lock(*this);
    ConversationKey key{connection->GetIdentifyingTuple(), message.GetSa(), message.GetTa()};
    ConversationCollection::iterator it(conversations_.find(key));
    if (it == conversations_.end()) {
        // Create a new conversation
        std::pair<ConversationCollection::iterator, bool> result{conversations_.insert({key,
            std::make_shared<Conversation>(
                shared_from_this(), connection, message.GetSa(), message.GetTa(), GetNextConversationId())})};
        it = result.first;
        log_.LogInfo() << "Newly created Conversation: [" << *(it->second) << "]";

    } else {
        it->second->UpdateConnection(connection);
    }
    return it->second;
}

uint16_t ConversationManager::GetNextRequestHandle()
{
    std::lock_guard<std::mutex> guard(get_next_request_handle_mutex_);
    return ++current_request_handle_;
}

Conversation::ConversationId ConversationManager::GetNextConversationId()
{
    std::lock_guard<std::mutex> guard(handle_conversation_ids_);
    uint8_t new_id{last_conversation_id_};
    do {
        if (new_id == kConversationIdMax) {
            new_id = 0;
        } else {
            new_id++;
        }
        if (!conversation_ids_[new_id]) {
            conversation_ids_.set(new_id);
            last_conversation_id_ = new_id;
            return last_conversation_id_;
        }
    } while (new_id != last_conversation_id_);
    throw std::runtime_error("No conversation id available.");
}

void ConversationManager::ReleaseConversationId(Conversation::ConversationId conversation_id)
{
    std::lock_guard<std::mutex> guard(handle_conversation_ids_);
    conversation_ids_.reset(conversation_id);
}

Conversation::Ptr ConversationManager::GetConversation(Conversation::ConversationId conversation_id)
{
    for (auto& it : conversations_) {
        if (it.second->GetId() == conversation_id) {
            return it.second;
        }
    }
    return Conversation::Ptr();
}

} /* namespace conversation */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
