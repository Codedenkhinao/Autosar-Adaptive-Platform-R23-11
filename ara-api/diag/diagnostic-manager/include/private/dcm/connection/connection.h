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

#ifndef SOURCE_DCM_CONNECTION_CONNECTION_H_
#define SOURCE_DCM_CONNECTION_CONNECTION_H_

#include <memory>
#include "ara/core/string.h"
#include <tuple>

#include "ara/core/map.h"

#include "ara/diag/uds_transport/protocol_types.h"
#include "uds_transport/uds_message_ext.h"

namespace ara
{
namespace diag
{
namespace dcm
{

namespace conversation
{
class ConversationManager;
}

namespace connection
{

/*
 * \brief Defines enumerator index of the IdentifyingTuple of a connection
 */
enum ConnectionTupleIndex : uint8_t
{
    kConnectionProtocolIdIdx,
    kConnectionConnectionIdIdx
};

/**
 * \brief Base class for all Uds Transport Protocol connections.
 */
class Connection : public std::enable_shared_from_this<Connection>
{
public:
    /**
     * \brief Type for Connection IDs
     */
    typedef int ID;

    /**
     * \brief Type for the meta information of a connection.
     */
    typedef ara::core::Map<ara::core::String, ara::core::String> MetaInfoMap;

    /**
     * \brief Smart Pointer Type for the Connection class.
     */
    typedef std::shared_ptr<Connection> Ptr;

    /**
     * \brief Type of tuple to pack protocollID and connectionID together.
     */
    typedef std::tuple<uds_transport::UdsTransportProtocolHandlerID, ID> IdentifyingTuple;

protected:
    /**
     * \brief Reference to the ConversationManager that this connection shall interact with.
     */
    conversation::ConversationManager& conversation_manager_;

    /**
     * \brief A process-wide unique ID for this Connection.
     */
    ID connection_id_;

    /**
     * The Meta-Information of this Connection.
     */
    MetaInfoMap meta_info_map_;

    /**
     * \brief The ID of the Uds Transport Protocol implemented by this Connection class.
     */
    uds_transport::UdsTransportProtocolHandlerID protocol_id_;

public:
    /**
     * \brief Constructor for a new Connection.
     *
     * \param connection_id The ID of the connection.
     * \param protocol_id The ID of the Uds Transport Protocol implemented by this Connection class.
     * \param connection_manager The connection manager.
     */
    Connection(ID connection_id,
        uds_transport::UdsTransportProtocolHandlerID protocol_id,
        ara::diag::dcm::conversation::ConversationManager& conversation_manager);
    virtual ~Connection() = default;

    /**
     * \brief Transmit a Uds message via the underlying Uds Transport Protocol connection.
     *
     * \param message The message to be transmitted.
     * \return Returns true if a message was successfully send otherwise false.
     */
    virtual bool Transmit(const ara::diag::uds_transport::UdsMessageExt& message) = 0;

    /**
     * \brief Get a DCM-wide unique identifier for the connection
     */
    IdentifyingTuple GetIdentifyingTuple() const
    {
        return std::make_tuple(protocol_id_, connection_id_);
    }
};

} /* namespace connection */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_CONNECTION_CONNECTION_H_
