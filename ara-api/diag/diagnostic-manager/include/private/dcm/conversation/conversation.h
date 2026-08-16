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

#ifndef SOURCE_DCM_CONVERSATION_CONVERSATION_H_
#define SOURCE_DCM_CONVERSATION_CONVERSATION_H_

#include <memory>
#include <mutex>
#include <ostream>

#include "boost/any.hpp"

#include "ara/core/map.h"

#include "ara/log/logger.h"
#include "uds_transport/uds_message_ext.h"
#include "uds/session_type.h"
#include "dcm/service/registry/session_registry.h"
#include "common/timer.h"

namespace ara
{
namespace diag
{
namespace dcm
{

namespace connection
{
class Connection;
typedef std::shared_ptr<Connection> ConnectionPtr;
} /* namespace connection */

namespace service
{
class ServiceProcessorWithSidTestFixture;
class WorkUnitService;
} /* namespace service */

namespace conversation
{

/**
 * \brief Forward declaration to avoid cyclic includes
 */
class ConversationManager;

/**
 * \brief Class that represents a diagnostic conversation between a tester and the ECU.
 *
 * This class takes a UDS Message, decodes it to determine the current ServiceProcessor and hands the work off to
 * a worker thread.
 *
 * In order to ensure correct access from multiple threads, methods synchronize on connection_mutex_. The desired
 * order of method calls is HandleMessage -> HandleP2Timer* -> Transmit. Without connection_mutex_, two or more of
 * these methods may be called in parallel, leading to race conditions when one method checks a member variable,
 * another method modifies the variable and the first method then attempts to read it.
 *
 * \uptrace{SWS_DM_00046}: Diagnostic Protocol (=Conversation) has its own resource for DiagnosticSession.
 */
class Conversation : public std::enable_shared_from_this<Conversation>
{
public:
    /**
     * \brief A shared pointer type to a Conversation object.
     */
    typedef std::shared_ptr<Conversation> Ptr;

    /**
     * \brief Contains timer for session handling.
     */
    typedef struct
    {
        common::Timer::Clock::duration p2; /**< The p2 timer. */
        common::Timer::Clock::duration p2_star; /**< The p2_star timer. */
    } P2Timings;

    /**
     * \brief a type for a Map of session an p2 timings.
     */
    typedef ara::core::Map<ara::diag::uds::SessionType, P2Timings> SessionP2TimeoutMap;

    /**
     * \brief type of identifier for conversation.
     */
    typedef uint8_t ConversationId;

    /**
     * \brief Constructor of Conversation.
     *
     * @param conversation_manager Weak Pointer to the ConversationManager that created this Conversation object.
     * @param connection The connection of this conversation.
     * @param conversation_id The connection id of this conversation.
     *
     * \uptrace{SWS_DM_00053}: The flag is_canceled_ is used to support some of SWS_DM_00053, but requirements are not
     * fully covered.
     * \uptrace{SWS_DM_00041}: Note that not all paths of J.2 in ISO 14229-1 are implemented.
     * \uptrace{SWS_DM_00043}: Note that currently there is no limit to the number of Conversations.
     * \uptrace{SWS_DM_00048}: Note that currently there is no limit to the number of Conversations.
     * \uptrace{SWS_DM_00044}: Note that no priority check is implemented.
     * \uptrace{SWS_DM_00258}: Note that no priority check is implemented.
     * \uptrace{SWS_DM_00045}
     */
    Conversation(const std::weak_ptr<ConversationManager> conversation_manager,
        connection::ConnectionPtr connection,
        const uint16_t uds_sa,
        const uint16_t uds_ta,
        const ConversationId conversation_id);

    virtual ~Conversation();

    /**
     * \brief Construct a ServiceProcessor for the UdsMessage.
     * \param message The Uds message with the request.
     *
     * \uptrace{SWS_DM_00259}
     */
    virtual void HandleMessage(const ara::diag::uds_transport::UdsMessageExt& message);

    /**
     * \brief Set a new connection for this conversation.
     *
     * Unconditionally overwrites the old connection.
     */
    inline void UpdateConnection(connection::ConnectionPtr connection)
    {
        std::lock_guard<std::recursive_mutex> lock{conversation_mutex_};
        connection_ = connection;
    }

    /**
     * \brief Send a Udsmessage resulting from a service processor called from this conversation via the associated
     * connection_.
     *
     * \param send_message If a return message has to be send true otherwise false.
     * \param message The message to be transmitted.
     * \param request_handle Identifier for the indication confirmation couple.
     */
    virtual void Transmit(const bool send_message,
        const ara::diag::uds_transport::UdsMessageExt& message,
        const uint16_t request_handle);

    /**
     * \brief Processing of Request is done. Stop p2-timer and release work unit.
     */
    virtual void ProcessingDone();

    /**
     * \brief Stops the p2_timer_.
     */
    inline void StopP2Timer()
    {
        p2_timer_.Stop();
    }

    /**
     * \brief Determine whether the Conversation is currently active.
     *
     * \return true if a request is being processed, false otherwise.
     *
     * \uptrace{SWS_DM_00274}: Definition of an active diagnostic protocol(=conversation).
     */
    bool IsActive() const;

    /**
     * \brief Determine whether the Conversation is currently processing a request.
     *
     * \return true if a request is being processed, false otherwise.
     */
    bool IsBusy() const;

    /**
     * \brief Getter for current_session_.
     */
    inline ara::diag::uds::SessionType GetCurrentSession() const
    {
        std::lock_guard<std::recursive_mutex> lock(session_mutex_);
        return current_session_;
    }

    /**
     * \brief This is the Method used to change the diagnostic session of a conversation.
     *
     * \param new_session this is the new session state the conversation should hold.
     *
     * \uptrace{SWS_DM_00248}
     */
    bool ChangeSession(const ara::diag::uds::SessionType new_session);

    /**
     * @brief Used to test if another conversation has an elevated session
     * @return true if another conversation has an elevated session, false otherwise
     */
    bool OtherElevatedSessionPresent() const;

    /**
     * \brief Check whether this session is supported.
     */
    static bool IsSessionSupported(const ara::diag::uds::SessionType session);

    /**
     * \brief Reset S3 Timer.
     *
     * Resets the timeout of the s3_timer_.
     *
     * \uptrace{SWS_DM_00126}
     */
    void ResetS3Timer();

    /**
     * \brief Get a shared pointer to the current work unit.
     *
     * \return A shared pointer to the current work unit if one exists. An empty shared pointer otherwise.
     */
    std::shared_ptr<service::WorkUnitService> GetCurrentWorkUnit() const;

    /**
     * \brief Determine the P2 Timeout interval for the current session.
     */
    const P2Timings& GetP2TimingForSession() const;

    /**
     * @brief Get a shared_ptr to the conversation_manager_ (const version)
     * @return A shared_ptr to the conversation_manager_
     */
    std::shared_ptr<conversation::ConversationManager> GetConversationManager() const
    {
        return std::shared_ptr<conversation::ConversationManager>(conversation_manager_);
    }

    /**
     * \brief Get a shared pointer to the connection.
     *
     * \return A shared pointer to the connection.
     */
    std::shared_ptr<connection::Connection> GetConnection() const
    {
        return connection_;
    }

    /**
     * \brief Get the source address of this conversation.
     * @return The source address of this conversation.
     */
    uint16_t GetSa() const
    {
        return uds_sa_;
    }

    /**
     * \brief Get the target address of this conversation.
     * @return The target address of this conversation.
     */
    uint16_t GetTa() const
    {
        return uds_ta_;
    }

    /**
     * \brief Get the identifier of this conversation.
     * @return The identifier of this conversation.
     */
    ConversationId GetId() const
    {
        return conversation_id_;
    }

    /**
     * \brief Cancel conversation.
     */
    virtual void Cancel();

protected:
    /**
     * \brief Handler method for p2_timer_.
     */
    void HandleP2Timer(const boost::any&);

    /**
     * \brief Mutex for access to any Conversation function.
     */
    std::recursive_mutex conversation_mutex_;

    /**
     * \brief The ConversationManager that created this session object
     */
    std::weak_ptr<conversation::ConversationManager> conversation_manager_;

    /**
     * \brief Pointer to the connection over which this conversation communicated.
     */
    connection::ConnectionPtr connection_;

    /**
     * \brief A WorkUnitService representing the Request currently being processed.
     */
    std::weak_ptr<service::WorkUnitService> current_work_unit_;

    /**
     * \brief The P2 timer.
     */
    common::Timer p2_timer_;

    /**
     * \brief Counter. Increases with each processed/aborted message.
     */
    std::atomic_uint fence_id_ = {0};

    /**
     * State of cancellation (if other elevated session exists
     */
    bool is_canceled_ = false;

    /**
     * Source address of uds conversation.
     */
    uint16_t uds_sa_;

    /**
     * Target address of uds conversation.
     */
    uint16_t uds_ta_;

    /**
     * Identifier of this conversation
     */
    ConversationId conversation_id_;

    /**
     * logging context instance
     */
    ara::log::Logger& log_;

    /**
     * \brief holds the current session of the conversation.
     */
    ara::diag::uds::SessionType current_session_{ara::diag::uds::SessionType::kDefault};

    /**
     * \brief Mutex to protect concurrent access to the session state.
     */
    mutable std::recursive_mutex session_mutex_;

    /**
     * \brief The s3_{Server} timeout value.
     */
    static const common::Timer::Clock::duration kS3_server_;  // TODO: This should become a configuration value.

    /**
     * \brief The S3 timer.
     */
    common::Timer s3_timer_;

    /**
     * Subscriber id for session change notifications
     */
    ara::core::Optional<service::SessionRegistry::SubscriberId> m_subscriberId;
};

std::ostream& operator<<(std::ostream& stream, const Conversation& conversation);
ara::log::LogStream& operator<<(ara::log::LogStream& stream, const Conversation& conversation);

} /* namespace conversation */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_CONVERSATION_CONVERSATION_H_
