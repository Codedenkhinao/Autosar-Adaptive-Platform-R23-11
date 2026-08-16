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

#ifndef MODULE_MODULE_H_
#define MODULE_MODULE_H_

#include <cstdint>
#include "ara/core/map.h"
#include "ara/core/string.h"
#include "ara/core/vector.h"

#include "com_logical_link/com_logical_link.h"
#include "dpduapi/interface.h"

class Module
{

public:
    Module(std::uint32_t moduleTypeId,
        const ara::core::String& vendorModuleName,
        const ara::core::String& vendorAdditionalInfo)
        : moduleTypeId_{moduleTypeId}
        , vendorModuleName_{vendorModuleName}
        , vendorAdditionalInfo_{vendorAdditionalInfo}
    { }
    ///
    /// @brief Get the Module Type Id
    ///
    /// @return the Module Type Id
    ///
    std::uint32_t getModuleTypeId();

    ///
    /// @brief Get the Vendor Module Name
    ///
    /// @return the Module Vendor Name string
    ///
    ara::core::String getModuleVendorName();

    ///
    /// @brief Get the Vendor Additional Info
    ///
    /// @return the Vendor Additional Info string
    ///
    ara::core::String getModuleAdditionalInfo();

    ///
    /// @brief Get the event item data (PDU_EVENT_ITEM) for the given event
    ///        source.
    ///
    ///        Allocate memory for PDU_EVENT_ITEM and fill out the event item
    ///        information.
    /// @param hCll Hanlde of the ComLogicalLink.
    /// @param item object reference event data being returned
    /// @return PDU_ERR_INVALID_PARAMETERS if pEventItem pointer is NULL.
    ///         PDU_ERR_INVALID_HANDLE if the ComLogicalLink handle is invalid,
    ///         PDU_ERR_EVENT_QUEUE_EMPTY if no more event items are available,
    ///         PDU_STATUS_NOERROR if the event item is successfully retrieved.
    ///
    T_PDU_ERROR getEventItem(UNUM32 hCll, std::shared_ptr<PDU_EVENT_ITEM>& item);

    ///
    /// @brief Establish connection to the module
    ///
    ///        Set the module status to "Ready"
    /// @return PDU_STATUS_NOERROR
    ///
    T_PDU_ERROR connect();

    ///
    /// @brief Disconnect the module.
    ///
    ///        Set the module status to "Available"
    /// @return PDU_STATUS_NOERROR
    ///
    T_PDU_ERROR disconnect();

    ///
    /// @brief Connect the ComLogicalLink to the vehicle bus.
    ///
    /// @param hCll Handle of the ComLogicalLink to be connected.
    /// @return PDU_ERR_MODULE_NOT_CONNECTED if the module is not connected,
    ///         PDU_ERR_INVALID_HANDLE if the ComLogicalLink handle is invalid,
    ///         PDU_ERR_CLL_CONNECTED if the ComLogicalLink is already in the
    ///         "online" state.
    ///         PDU_STATUS_NOERROR if the ComLogicalLink is successfully
    ///         connected.
    ///
    T_PDU_ERROR cllConnect(UNUM32 hCll);

    ///
    /// @brief Disonnect the ComLogicalLink to the vehicle bus.
    ///
    /// @param hCll Hanlde of the ComLogicalLink to be disconnected.
    /// @return PDU_ERR_MODULE_NOT_CONNECTED if the module is not connected,
    ///         PDU_ERR_CLL_NOT_CONNECTED if the ComLogicalLink is not connected,
    ///         PDU_ERR_INVALID_HANDLE if the ComLogicalLink handle is invalid,
    ///         PDU_STATUS_NOERROR if the ComLogicalLink is successfully
    ///         disconnected.
    ///
    T_PDU_ERROR cllDisconnect(UNUM32 hCll);

    ///
    /// @brief Create a ComLogicalLink for the given ressource Id.
    ///
    ///        Stores the ComLogicalLink handle in phCll parameter.
    /// @param pRscData Not used.
    /// @param resourceId Ressource Id
    /// @param pCllTag Not used.
    /// @param phCll Call-by-reference for storage of the ComLogicalLink handle.
    /// @param pCllCreateFlag Not used.
    /// @return PDU_ERR_INVALID_PARAMETERS in case of Invalid NULL pointer for
    ///         @phCLL or invalid ressource id.
    ///         PDU_STATUS_NOERROR if the ComLogicalLink is sucessfully created.
    ///
    T_PDU_ERROR createComLogicalLink(PDU_RSC_DATA* pRscData,
        UNUM32 resourceId,
        void* pCllTag,
        UNUM32* phCll,
        PDU_FLAG_DATA* pCllCreateFlag);

    ///
    /// @brief Destroy the given ComLogicalLink
    ///
    ///         Free memory reserved by the D-PDU API for the given
    ///         ComLogicalLink.
    /// @param hCll Handle of the ComLogicalLink to be destroyed.
    /// @return PDU_ERR_INVALID_HANDLE if the ComLogicalLink handle is invalid,
    ///         PDU_ERR_MODULE_NOT_CONNECTED if the MVCI protocol module has not
    ///         been connected (i.e the module is not in "Ready" state).
    ///         PDU_STATUS_NOERROR if the ComLogicalLink is successfully
    ///         destroyed.
    ///
    T_PDU_ERROR destroyComLogicalLink(UNUM32 hCll);

    ///
    /// @brief Register a callback function for event notification.
    ///
    /// @param hMod Handle of MVCI protocol module.
    /// @param hCll Hanlde of the ComLogicalLink.
    /// @param fnCB Reference of callback function to be used for event
    ///             notification.
    /// @return PDU_ERR_MODULE_NOT_CONNECTED if the module is not connected,
    ///         PDU_ERR_INVALID_HANDLE if the ComLogicalLink handles is invalid,
    ///         PDU_ERR_FCT_FAILED if the fnCB pointer is NULL.
    ///         PDU_STATUS_NOERROR if the callback function is successfully
    ///         registered.
    ///
    T_PDU_ERROR registerEventCallback(UNUM32 hMod, UNUM32 hCll, CALLBACKFNC fnCB);

    ///
    /// @brief Creates a ComPrimitive for sending/receiving data and place it in
    ///        the CoP Queue.
    ///
    /// @param hCll Hanlde of the ComLogicalLink.
    /// @param uiCoPType Type of the ComPrimitive to be started.
    /// @param uiCoPDataSize Size of the ComPrimitive data.
    /// @param pCoPData Reference of the buffer holding the data.
    /// @param pCopCtrlData Pointer to the control data structure for the
    ///        ComPrimitive.
    /// @param pCoPTag Not used.
    /// @param phCoP Call-by-reference place for storage of ComPrimitive handle
    /// @return PDU_ERR_INVALID_PARAMETERS if pCoPData or pCopCtrlData pointers
    ///         are NULL.
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module or
    ///         ComLogicalLink handles are invalid,
    ///         PDU_ERR_FCT_FAILED if uiCoPType is different than
    ///         PDU_COPT_SENDRECV (the current D-PDU API implementation support
    ///         only the Send-Receive type)
    ///         PDU_STATUS_NOERROR if the ComPrimitive is successfully started.
    ///
    T_PDU_ERROR startComPrimitive(UNUM32 hCll,
        T_PDU_COPT uiCoPType,
        UNUM32 uiCoPDataSize,
        UNUM8* pCoPData,
        PDU_COP_CTRL_DATA* pCopCtrlData,
        void* pCoPTag,
        UNUM32* phCoP);

    ///
    /// @brief Get a ComParam from the ComParams buffer for the given
    /// ComLogicalLink handle.
    ///
    /// @param hCll Hanlde of the ComLogicalLink.
    /// @param uiParamId ID value of the ComParam to be requested (see MDF to get
    ///                  the list of ComParam IDs).
    /// @param paramItem Call-by-reference place for storing the ComParam item.
    /// @return PDU_ERR_MODULE_NOT_CONNECTED if the module is not connected,
    ///         PDU_ERR_INVALID_PARAMETERS if uiParamId is invalid or pParamItem
    ///         pointer is NULL,
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module or
    ///         ComLogicalLink handles are invalid,
    ///         PDU_STATUS_NOERROR if the requested ComParam is successfully
    ///         retrieved.
    ///
    T_PDU_ERROR getComParam(UNUM32 hCll, UNUM32 uiParamId, std::shared_ptr<PDU_PARAM_ITEM>& paramItem);

    ///
    /// @brief Set a ComParam from in ComParams buffer for the given
    /// ComLogicalLink handle.
    ///
    /// @param hCll Hanlde of the ComLogicalLink.
    /// @param pParamItem ComParam item structure with the ComParam element to be
    /// set.
    /// @return PDU_ERR_MODULE_NOT_CONNECTED if the module is not connected,
    ///         PDU_ERR_INVALID_PARAMETERS if pParamItem pointer is NULL or the
    ///         ComParam ID is invalid,
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module or
    ///         ComLogicalLink handles are invalid,
    ///         PDU_ERR_FCT_FAILED if the ComLogicalLink is in "online" state,
    ///         PDU_STATUS_NOERROR if the given ComParam is successfully set.
    ///
    T_PDU_ERROR setComParam(UNUM32 hCll, const PDU_PARAM_ITEM& pParamItem);

    ///
    /// @brief Get information of all unique response identifiers configured for
    ///        the ComLogicalLink.
    ///
    /// @param hCll Hanlde of the ComLogicalLink.
    /// @param table URID table reference holding results
    /// @return PDU_ERR_MODULE_NOT_CONNECTED if the module is not connected,
    ///         PDU_ERR_INVALID_PARAMETERS if pUniqueRespIdTable pointer is NULL
    ///         or the ComParam ID is invalid,
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module or
    ///         ComLogicalLink handles are invalid,
    ///         PDU_STATUS_NOERROR if the URID table is successfully retrieved.
    ///
    T_PDU_ERROR
    getURIDTable(UNUM32 hCll, std::shared_ptr<PDU_UNIQUE_RESP_ID_TABLE_ITEM>& table);
    T_PDU_ERROR
    setURIDTable(UNUM32 hCll, const PDU_UNIQUE_RESP_ID_TABLE_ITEM& pUniqueRespIdTable);
    E_PDU_STATUS getPduStatus() const;

private:
    enum class ModuleState
    {
        kAvailable = 0,
        kReady
    };

    /// @brief Modue status
    ModuleState moduleState_{ModuleState::kAvailable};

    /// @brief Module Tzpe Id
    std::uint32_t moduleTypeId_;

    /// @brief Vendor Module Name
    ara::core::String vendorModuleName_;

    /// @brief Vendor Module Additional info
    ara::core::String vendorAdditionalInfo_;

    /// @brief List of the created ComLogicalLinks
    ara::core::Map<UNUM32, std::unique_ptr<ComLogicalLink>> clls_;

    /// @brief ComParam buffer
    std::shared_ptr<ComParamBuffer> workingBuffer_;

    /// @brief Unique Response Id Table
    std::shared_ptr<URIDTable> uridTable_;
};

#endif  // MODULE_MODULE_H_
