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

#ifndef SOURCE_DCM_CONVERSATION_CONVERSATION_MANAGER_H_
#define SOURCE_DCM_CONVERSATION_CONVERSATION_MANAGER_H_

#include <bitset>
#include <memory>
#include <mutex>
#include <tuple>

#include "boost/property_tree/ptree_fwd.hpp"

#include "ara/core/map.h"
#include "ara/core/vector.h"
#include "ara/log/logger.h"

#include "common/thread_pool.h"
#include "dcm/connection/connection.h"
#include "uds_transport/uds_message_ext.h"
#include "dcm/conversation/conversation.h"
#include "dcm/service/i_service_validation.h"
#include "dcm/service/service_dispatch_table.h"
#include "dcm/service_skeleton/diagnostic_status_impl.h"

namespace ara
{
namespace diag
{
namespace dcm
{

namespace connection
{
// Forward declaration for test class in different namespace.
class DoIpConnectionFixture_WithSocket_TcpResponse_Diagnostics_Test;
}  // namespace connection

namespace conversation
{

/*
 * \brief Defines enumerator index of the ConversationKey tuple related to the connection
 */
enum ConversationKeyTupleIndex : uint8_t
{
    kConversationKeyIdIdx,
    kConversationKeySAIdx,
    kConversationKeyTAIdx
};

/*
 * \brief Definition of maximum or invalid conversation Id
 */
static const Conversation::ConversationId kConversationIdMax{0xFFU};

/**
 * \brief Class which manages all conversations. Contains the service::ServiceDispatchTable and the common::ThreadPool
 * for the common::WorkUnit s.
 *
 * \uptrace{SWS_DM_00016}: Number of threads in ThreadPool is set to value of configuration parameter 'WorkerThreads'.
 * Note however that WorkerThreads do not correspond to conversations (=DiagnosticProtocols), and hence WorkerThreads do
 * not correspond to Diagnostic Clients.
 */
class ConversationManager
    : public std::enable_shared_from_this<ConversationManager>
    , public std::recursive_mutex
{
public:
    /**
     * Typedefinition ManufacturerIndicationDispatchVector
     */
    using ServiceValidationVector = ara::core::Vector<service::ServiceValidation::Ptr>;

    /**
     * \brief Type for a pointer to the ConversationManager.
     */
    typedef std::shared_ptr<ConversationManager> Ptr;

    /**
     * \brief Type for a non-owning pointer to the ConversationManager.
     */
    typedef std::weak_ptr<ConversationManager> WeakPtr;

    /**
     * \brief ConversationKey.
     */
    typedef std::tuple<connection::Connection::IdentifyingTuple, uint16_t, uint16_t> ConversationKey;

    /**
     * \brief A collection of conversations.
     */
    typedef ara::core::Map<ConversationKey, Conversation::Ptr> ConversationCollection;

    /**
     * @brief Get the thread_pool_
     * @return A reference to the thread_pool_
     */
    virtual common::ThreadPool& GetThreadPool()
    {
        return thread_pool_;
    }

    /**
     * @brief Get the session_p2_timeout_map_
     * @return A reference to the session_p2_timeout_map_
     */
    virtual const Conversation::SessionP2TimeoutMap& GetSessionP2TimeoutMap() const
    {
        return session_p2_timeout_map_;
    }

    /**
     * @brief Get the conversations_
     * @return A reference to the conversations_
     */
    virtual const ConversationCollection& GetConversations() const
    {
        return conversations_;
    }

    /**
     * \brief Mutex to block sessions that simultaneously change to elevated status
     */
    std::recursive_mutex session_change_mutex_;

protected:
    /**
     * \brief All conversations of the ConversationManager.
     */
    ConversationCollection conversations_;

    /**
     * \brief The ServiceDispatchTable used by the DCM.
     */
    service::ServiceDispatchTable service_dispatch_table_;

    /// @brief The ManufacturerIndicationDispatchTable used by the DCM.
    ServiceValidationVector service_validation_vector_;

    /**
     * \brief The Threadpool used to execute service processors
     */
    common::ThreadPool thread_pool_;

    /**
     * \brief Mapping for configured P2 timeouts per session.
     */
    Conversation::SessionP2TimeoutMap session_p2_timeout_map_;

public:
    /**
     * \brief Constructor of ConversationManager.
     * \param config The config object.
     */
    explicit ConversationManager(const boost::property_tree::ptree& config);
    virtual ~ConversationManager();

    /**
     * \brief Return a conversation for the given connection and message.
     *
     * \param message The UdsMessage containing Source Address and Target Address.
     * \param connection The Uds Transport Protocol Connection for which to find a conversation.
     */
    virtual Conversation::Ptr FindOrCreateConversation(const ara::diag::uds_transport::UdsMessageExt& message,
        connection::Connection::Ptr connection);

    /**
     * \brief Getter for the service_dispatch_table_
     */
    virtual service::ServiceDispatchTable& GetServiceDispatchTable()
    {
        return service_dispatch_table_;
    }

    /// @brief Getter for the service_validation_vector_
    virtual ServiceValidationVector& GetServiceValidationVector()
    {
        return service_validation_vector_;
    }

    /**
     * \brief Get the next request handle id
     */
    uint16_t GetNextRequestHandle();

    /**
     * \brief Get the diagnostic status interface.
     */
    service::DiagnosticStatusImpl& GetDiagnosticStatusInterface()
    {
        return diagnostic_status_;
    }

    /**
     * \brief Get a new conversation id.
     */
    Conversation::ConversationId GetNextConversationId();

    /**
     * \brief Releases the given conversation_id form list of used conversation ids.
     * @param conversation_id
     */
    void ReleaseConversationId(Conversation::ConversationId conversation_id);

    /**
     * \brief Returns Conversation with given Id.
     * @param conversation_id
     */
    Conversation::Ptr GetConversation(Conversation::ConversationId conversation_id);

private:
    /**
     * Number of the current assigned request handle
     */
    uint16_t current_request_handle_;

    /**
     * Mutex to block concurrent adaptation to current_request_handle
     */
    std::mutex get_next_request_handle_mutex_;

    /**
     * \brief The bitset storing used conversation ids.
     * Implementation is optimized for ConversationId of type uint8_t.
     */
    std::bitset<256> conversation_ids_;

    /**
     * \brief The last used conversation id.
     */
    Conversation::ConversationId last_conversation_id_;

    /**
     * Mutex to block concurrent adaptation to conversation_ids;
     */
    std::mutex handle_conversation_ids_;

    /**
     * \brief The implementation of the IO services for diagnostic status.
     */
    service::DiagnosticStatusImpl diagnostic_status_;

    /*
     * \brief logging context instance
     */
    ara::log::Logger& log_;
};

} /* namespace conversation */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_CONVERSATION_CONVERSATION_MANAGER_H_
