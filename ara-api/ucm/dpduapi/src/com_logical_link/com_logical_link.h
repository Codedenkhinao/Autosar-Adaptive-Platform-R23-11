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

#ifndef COM_LOGICAL_LINK_COM_LOGICAL_LINK_H_
#define COM_LOGICAL_LINK_COM_LOGICAL_LINK_H_

#include <memory>

#include "dpduapi/interface.h"

#include "cll_processor/com_link_processor.h"
#include "cll_threadsafe_queue.h"
#include "com_logical_link/cll_app_notifier_task.h"
#include "com_params/com_param_buffer.h"
#include "com_params/urid_table.h"

/// @brief ComLogicalLink implementation
class ComLogicalLink final
{
public:
    ComLogicalLink(std::shared_ptr<ComParamBuffer>& initialBuffer,
        std::shared_ptr<URIDTable>& initialTable,
        std::unique_ptr<ComLinkProcessor> linkProcessor,
        void* pCllTag);

    /// @brief Connect ComLogicalLink
    T_PDU_ERROR connect();

    /// @brief Disconnect ComLogicalLink
    T_PDU_ERROR disconnect();

    /// @brief get ComParam
    /// @param uiParamId id of comParam to get
    /// @param param param reference holding param data if id was found
    /// @return PDU_STATUS_NOERROR if id was found
    ///         PDU_ERR_INVALID_PARAMETERS if not
    T_PDU_ERROR getComParam(UNUM32 uiParamId, std::shared_ptr<PDU_PARAM_ITEM>& param) const;

    /// @brief set ComParam
    /// @param param param reference holding param data to set
    /// @return PDU_STATUS_NOERROR if comParam was set successfully
    ///         PDU_ERR_INVALID_PARAMETERS if comParam id was not found
    T_PDU_ERROR setComParam(const PDU_PARAM_ITEM& param);

    /// @brief get URID table
    /// @param table URID table reference holding result if sucessful
    /// @return PDU_STATUS_NOERROR if table was found
    T_PDU_ERROR
    getURIDTable(std::shared_ptr<PDU_UNIQUE_RESP_ID_TABLE_ITEM>& table) const;

    /// @brief set URID table
    /// @param table URID table data to set
    /// @return PDU_STATUS_NOERROR if successful
    T_PDU_ERROR setURIDTable(const PDU_UNIQUE_RESP_ID_TABLE_ITEM& table);

    /// @brief set URID table
    /// @param uiCoPType Type of comPrimitive
    /// @param uiCoPDataSize size of data
    /// @param pCoPData the data as byte array
    /// @param pCopCtrlData control data used
    /// @param pCoPTag comPrimitive tag data
    /// @param phCoP handle of created comPrimitve
    /// @return PDU_STATUS_NOERROR if successful
    T_PDU_ERROR startComPrimitive(T_PDU_COPT uiCoPType,
        UNUM32 uiCoPDataSize,
        UNUM8* pCoPData,
        const PDU_COP_CTRL_DATA* pCopCtrlData,
        void* pCoPTag,
        UNUM32* phCoP);

    /// @brief Get event data from event data queue
    /// @param item object reference event data is being returned
    /// @return PDU_STATUS_NOERROR if successful
    ///         PDU_ERR_EVENT_QUEUE_EMPTY is queue is empty
    T_PDU_ERROR getEventItem(std::shared_ptr<PDU_EVENT_ITEM>& item);

    /// @brief Register callback to be informed that data is available in
    ///        event queue
    /// @param fnCB callback function
    /// @return PDU_STATUS_NOERROR if successful
    T_PDU_ERROR registerEventCallback(CllAppNotifierTask::CllAppHandlerType fnCB);

private:
    /// @brief internal state data type
    enum class CllState
    {
        kOffline,
        kOnline
    };

    /// @brief Method used to write into event queue. Called by cll_processor
    /// @param fnCB callback function
    void eventHandler(std::shared_ptr<PDU_EVENT_ITEM> eventItem);

    /// @brief Internal state of com logical link
    CllState state_{CllState::kOffline};

    /// @brief ComParamBuffer
    std::shared_ptr<ComParamBuffer> workingBuffer_;

    /// @brief URID table containing src/dst IDs
    std::shared_ptr<URIDTable> uridTable_;

    /// @brief COrresponding ComLinkProcessor of ComLogicalLink
    std::unique_ptr<ComLinkProcessor> linkProcessor_;

    /// @brief Application specific custom tag
    void* pCllTag_;

    using CllEventQueue = CllThreadsafeQueue<std::shared_ptr<PDU_EVENT_ITEM>>;

    /// @brief event queue
    CllEventQueue evtQueue_;

    /// @brief Thread for event queue handling
    CllAppNotifierTask cllAppNotifierTask_;
};

#endif  // COM_LOGICAL_LINK_COM_LOGICAL_LINK_H_
