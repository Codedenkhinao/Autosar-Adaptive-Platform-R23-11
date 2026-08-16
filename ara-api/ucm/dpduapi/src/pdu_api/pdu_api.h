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

#ifndef PDU_API_PDU_API_H_
#define PDU_API_PDU_API_H_

#include <list>
#include "ara/core/map.h"
#include <memory>
#include <variant>

#include "dpduapi/interface.h"
#include "module/module.h"

///
/// @brief Diagnostic protocol data unit (D-PDU API)
///
/// This class implement the main D-PDU API functions.
///
/// Following uptraces are gathered here as they refers to  parts of DPDU
/// API not mandatatory to implement by specification.
///
/// Not required D-PDU API concepts
/// @uptrace{SWS_VUCM_01121, d0a3ad728c5e97e51bef43b04087d1c6c23b4004}
/// @uptrace{SWS_VUCM_01125, 93087c54efc22ae3c428246a4a52f37dde828f6c}
/// @uptrace{SWS_VUCM_01126, 7e89947d6c5cd4a60202791c157f2945d8e86bf2}
/// @uptrace{SWS_VUCM_01127, fff23db60dcbaa1d4ad93ccda42b0d79b06af813}
/// @uptrace{SWS_VUCM_01129, 21560b671f0a9e861f369093332ddbb7dbd95831}
/// @uptrace{SWS_VUCM_01130, 6f79f045f07bf39a255137b12393bfebf94140fe}
///
/// Not required D-PDU API functions
/// @uptrace{SWS_VUCM_01131}
/// @uptrace{SWS_VUCM_01132}
/// @uptrace{SWS_VUCM_01133}
/// @uptrace{SWS_VUCM_01134, 1e986c1287abf5e8e0d9e9bdd85bfcf7ee893d14}
class PduApi
{
public:
    ///
    /// @brief Get the instance of the PduApi Singleton class
    ///
    /// @return instance of the PduApi Singleton class
    ///
    static PduApi* getInstance()
    {
        static PduApi instance;
        return &instance;
    }

    ///
    /// @brief Detecting all the available MVCI protocol modules
    ///
    /// @param OptionStr Not used
    /// @param pAPITag Not used
    /// @return PDU_ERR_SHARING_VIOLATION if the D-PDU API is already constructed,
    ///         PDU_STATUS_NOERROR f the D-PDU API is not constructed and
    ///         available modules are detected.
    ///
    T_PDU_ERROR PDUConstruct(CHAR8* OptionStr, void* pAPITag);

    ///
    /// @brief Destroy/erase the available modules and their data
    ///
    ///        Set the D-PDU API status to "Unconstructed"
    /// @return PDU_STATUS_NOERROR
    ///
    T_PDU_ERROR PDUDestruct();

    ///
    /// @brief Establish connection to the specified MVCI protocol module
    ///
    ///        Set the module status to "Ready"
    /// @param hMod Handle of the MVCI protocl module to be connected.
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the D-PDU API is not
    ///         constructed,
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module Handle is
    ///         invalid. PDU_STATUS_NOERROR if the module is successfully
    ///         connected.
    ///
    T_PDU_ERROR PDUModuleConnect(UNUM32 hMod);

    ///
    /// @brief Disconnect the specified MVCI protocol module
    ///
    ///        Set the module status to "Available"
    /// @param hMod Handle of the MVCI protocl module to be diconnected.
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the D-PDU API is not
    ///         constructed,
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module Handle is
    ///         invalid.
    ///         PDU_STATUS_NOERROR if the module is successfully disconnected.
    ///
    T_PDU_ERROR PDUModuleDisconnect(UNUM32 hMod);

    ///
    /// @brief Get module type Id, module handle information, vendor-specific
    ///        string information and module status. Allocate PDU_MODULE_ITEM
    ///        structure and fill the call-by-reference variable pModuleIdList
    /// @param pModuleIdList Pointer for storing the pointer to Module Type Ids
    ///        and the Module handles for all the modules that are connected.
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the D-PDU API is not
    ///         constructed,
    ///         PDU_ERR_INVALID_PARAMETERS if the pModuleIdList parameter is
    ///         NULL.
    ///         PDU_STATUS_NOERROR if the function is successfully called.
    ///
    T_PDU_ERROR PDUGetModuleIds(PDU_MODULE_ITEM** pModuleIdList);

    ///
    /// @brief Destroy the given item.
    ///
    ///        Free memory reserved by the D-PDU API for the given item.
    /// @param pItem Pointer to the item to be destroyed.
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the D-PDU API is not
    ///         constructed,
    ///         PDU_ERR_INVALID_PARAMETERS if the pItem is invalid or NULL,
    ///         PDU_STATUS_NOERROR if the item type is sucessfully destroyed.
    ///
    T_PDU_ERROR PDUDestroyItem(PDU_ITEM* pItem);

    ///
    /// @brief Create a ComLogicalLink for the given ressource Id.
    ///
    ///        Stores the ComLogicalLink handle in phCll parameter.
    /// @param hMod Hanlde of the MVCI protocl module.
    /// @param pRscData Not used.
    /// @param resourceId Ressource Id
    /// @param pCllTag Not used.
    /// @param phCll Call-by-reference for storage of the ComLogicalLink handle.
    /// @param pCllCreateFlag Not used.
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the D-PDU API is not
    ///         constructed,
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module Handle is
    ///         invalid.
    ///         PDU_ERR_INVALID_PARAMETERS in case of Invalid NULL pointer for
    ///         phCLL or invalid ressource id.
    ///         PDU_STATUS_NOERROR if the ComLogicalLink is sucessfully created.
    ///
    T_PDU_ERROR PDUCreateComLogicalLink(UNUM32 hMod,
        PDU_RSC_DATA* pRscData,
        UNUM32 resourceId,
        void* pCllTag,
        UNUM32* phCll,
        PDU_FLAG_DATA* pCllCreateFlag);

    ///
    /// @brief Destroy the given ComLogicalLink
    ///
    ///         Free memory reserved by the D-PDU API for the given
    ///         ComLogicalLink.
    /// @param hMod Handle of the MVCI protocl module.
    /// @param hCll Handle of the ComLogicalLink to be destroyed.
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the D-PDU API is not
    ///         constructed,
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module or
    ///         ComLogicalLink handles are invalid,
    ///         PDU_ERR_MODULE_NOT_CONNECTED if the MVCI protocol module has not
    ///         been connected (i.e the module is not in "Ready" state).
    ///         PDU_STATUS_NOERROR if the ComLogicalLink is successfully
    ///         destroyed.
    ///
    T_PDU_ERROR PDUDestroyComLogicalLink(UNUM32 hMod, UNUM32 hCll);

    ///
    /// @brief Connect the ComLogicalLink to the vehicle bus.
    ///
    ///        Associate the ComLogicalLink to the corresponding ComParams
    ///        working buffer and the URID table. Set the ComLogicalLink to the
    ///        PDU_CLLST_ONLINE state.
    /// @param hMod Handle of MVCI protocol module.
    /// @param hCll Handle of the ComLogicalLink to be connected.
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the module is not constructed,
    ///         PDU_ERR_MODULE_NOT_CONNECTED if the module is not connected,
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module or
    ///         ComLogicalLink handles are invalid,
    ///         PDU_ERR_CLL_CONNECTED if the ComLogicalLink is already in the
    ///         "online" state.
    ///         PDU_STATUS_NOERROR if the ComLogicalLink is successfully
    ///         connected.
    ///
    T_PDU_ERROR PDUConnect(UNUM32 hMod, UNUM32 hCll);

    ///
    /// @brief Disonnect the ComLogicalLink from the vehicle bus.
    ///
    /// @param hMod Handle of MVCI protocol module.
    /// @param hCll Hanlde of the ComLogicalLink to be disconnected.
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the module is not constructed,
    ///         PDU_ERR_MODULE_NOT_CONNECTED if the module is not connected,
    ///         PDU_ERR_CLL_NOT_CONNECTED if the ComLogicalLink is not connected,
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module or
    ///         ComLogicalLink handles are invalid,
    ///         PDU_STATUS_NOERROR if theComLogicalLink is successfully
    ///         disconnected.
    ///
    T_PDU_ERROR PDUDisconnect(UNUM32 hMod, UNUM32 hCll);

    ///
    /// @brief Register a callback function for event notification.
    ///
    ///        Add the callback function pointer to the propoer ComLogicalLink
    ///        object.
    /// @param hMod Handle of MVCI protocol module.
    /// @param hCll Hanlde of the ComLogicalLink.
    /// @param fnCB Reference of callback function to be used for event
    ///         notification.
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the module is not constructed,
    ///         PDU_ERR_MODULE_NOT_CONNECTED if the module is not connected,
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module or
    ///         ComLogicalLink handles are invalid,
    ///         PDU_ERR_FCT_FAILED if the fnCB pointer is NULL.
    ///         PDU_STATUS_NOERROR if the callback function is successfully
    ///         registered.
    ///
    T_PDU_ERROR PDURegisterEventCallback(UNUM32 hMod, UNUM32 hCll, CALLBACKFNC fnCB);

    ///
    /// @brief Get the event item data (PDU_EVENT_ITEM) for the given event
    ///        source.
    ///
    ///         Allocate memory for PDU_EVENT_ITEM and fill out the event item
    ///         information.
    /// @param hMod Handle of MVCI protocol module.
    /// @param hCll Hanlde of the ComLogicalLink.
    /// @param pEventItem Call-by-reference place for storing the pointer to the
    /// event item corresponding to the given event, hMod and hCLL.
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the module is not constructed,
    ///         PDU_ERR_INVALID_PARAMETERS if pEventItem pointer is NULL.
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module or
    ///         ComLogicalLink handles are invalid,
    ///         PDU_ERR_EVENT_QUEUE_EMPTY ifno more event items are available,
    ///         PDU_STATUS_NOERROR if the event item is successfully retrieved.
    ///
    T_PDU_ERROR PDUGetEventItem(UNUM32 hMod, UNUM32 hCll, PDU_EVENT_ITEM** pEventItem);

    ///
    /// @brief Creates a ComPrimitive for sending/receiving data and place it in
    ///        the CoP Queue.
    ///
    /// @param hMod Handle of MVCI protocol module.
    /// @param hCll Hanlde of the ComLogicalLink.
    /// @param uiCoPType Type of the ComPrimitive to be started.
    /// @param uiCoPDataSize Size of the ComPrimitive data.
    /// @param pCoPData Reference of the buffer holding the data.
    /// @param pCopCtrlData Pointer to the control data structure for the
    ///        ComPrimitive.
    /// @param pCoPTag Not used.
    /// @param phCoP Call-by-reference place for storage of ComPrimitive handle
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the module is not constructed,
    ///         PDU_ERR_INVALID_PARAMETERS if pCoPData or pCopCtrlData pointers
    ///         are NULL.
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module or
    ///         ComLogicalLink handles are invalid,
    ///         PDU_ERR_FCT_FAILED if uiCoPType is different than
    ///         PDU_COPT_SENDRECV (the current D-PDU API implementation support
    ///         only the Send-Receive type)
    ///         PDU_STATUS_NOERROR if the ComPrimitive is successfully started.
    ///
    T_PDU_ERROR PDUStartComPrimitive(UNUM32 hMod,
        UNUM32 hCll,
        T_PDU_COPT uiCoPType,
        UNUM32 uiCoPDataSize,
        UNUM8* pCoPData,
        PDU_COP_CTRL_DATA* pCopCtrlData,
        void* pCoPTag,
        UNUM32* phCoP);

    ///
    /// @brief Get a ComParam from the ComParams buffer for the given module and
    /// ComLogicalLink handles.
    ///
    ///         Allocate memory for the PDU_PARAM_ITEM results and fill out the
    ///         ComParam information in it.
    /// @param hMod Handle of MVCI protocol module.
    /// @param hCll Hanlde of the ComLogicalLink.
    /// @param uiParamId ID value of the ComParam to be requested (see MDF to get
    ///        the list of ComParam IDs).
    /// @param pParamItem Call-by-reference place for storing the ComParam item.
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the module is not constructed,
    ///         PDU_ERR_MODULE_NOT_CONNECTED if the module is not connected,
    ///         PDU_ERR_INVALID_PARAMETERS if uiParamId is invalid or pParamItem
    ///         pointer is NULL,
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module or
    ///         ComLogicalLink handles are invalid,
    ///         PDU_STATUS_NOERROR if the requested ComParam is successfully
    ///         retrieved.
    ///
    T_PDU_ERROR PDUGetComParam(UNUM32 hMod, UNUM32 hCll, UNUM32 uiParamId, PDU_PARAM_ITEM** pParamItem);

    ///
    /// @brief Set a ComParam in the ComParams buffer for the given module and
    ///        ComLogicalLink handles.
    ///
    /// @param hMod Handle of MVCI protocol module.
    /// @param hCll Hanlde of the ComLogicalLink.
    /// @param pParamItem ComParam item structure with the ComParam element to be
    ///        set.
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the module is not constructed,
    ///         PDU_ERR_MODULE_NOT_CONNECTED if the module is not connected,
    ///         PDU_ERR_INVALID_PARAMETERS if pParamItem pointer is NULL or the
    ///         ComParam ID is invalid,
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module or
    ///         ComLogicalLink handles are invalid,
    ///         PDU_ERR_FCT_FAILED if the ComLogicalLink is in "online" state,
    ///         PDU_STATUS_NOERROR if the given ComParam is successfully set.
    ///
    T_PDU_ERROR PDUSetComParam(UNUM32 hMod, UNUM32 hCll, PDU_PARAM_ITEM* pParamItem);

    ///
    /// @brief Get information of all unique response identifiers configured for
    ///        the ComLogicalLink.
    ///
    /// @param hMod Handle of MVCI protocol module.
    /// @param hCll Hanlde of the ComLogicalLink.
    /// @param pUniqueRespIdTable Call-by-reference place for storing the Unique
    ///        Response ID Table for the given CLL.
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the module is not constructed,
    ///         PDU_ERR_MODULE_NOT_CONNECTED if the module is not connected,
    ///         PDU_ERR_INVALID_PARAMETERS if pUniqueRespIdTable pointer is NULL
    ///         or the ComParam ID is invalid,
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module or
    ///         ComLogicalLink handles are invalid,
    ///         PDU_STATUS_NOERROR if the URID table is successfully retrieved.
    ///
    T_PDU_ERROR
    PDUGetUniqueRespIdTable(UNUM32 hMod, UNUM32 hCll, PDU_UNIQUE_RESP_ID_TABLE_ITEM** pUniqueRespIdTable);

    ///
    /// @brief Set Unique Response Id Table for a ComLogicalLink.
    ///
    /// @param hMod Handle of MVCI protocol module.
    /// @param hCll  Hanlde of the ComLogicalLink.
    /// @param pUniqueRespIdTable Call-by-reference witch contains the URID table
    ///        for the given ComLogicalLink.
    /// @return PDU_ERR_PDUAPI_NOT_CONSTRUCTED if the module is not constructed,
    ///         PDU_ERR_MODULE_NOT_CONNECTED if the module is not connected,
    ///         PDU_ERR_INVALID_PARAMETERS if pUniqueRespIdTable pointer is NULL
    ///         or the ComParam ID is invalid,
    ///         PDU_ERR_INVALID_HANDLE if the MVCI protocol module or
    ///         ComLogicalLink handles are invalid,
    ///         PDU_ERR_FCT_FAILED if the ComLogicalLink is in "online" state.
    ///         PDU_STATUS_NOERROR if the URID table is successfully retrieved.
    ///
    T_PDU_ERROR
    PDUSetUniqueRespIdTable(UNUM32 hMod, UNUM32 hCll, PDU_UNIQUE_RESP_ID_TABLE_ITEM* pUniqueRespIdTable);

    ~PduApi() = default;

private:
    enum class PduApiState
    {
        kUnconstructed = 0,
        kConstructed
    };

    using PduDataType = std::variant<std::shared_ptr<PDU_EVENT_ITEM>,
        std::shared_ptr<PDU_PARAM_ITEM>,
        std::shared_ptr<PDU_RSC_DATA>,
        std::shared_ptr<PDU_MODULE_ITEM>,
        std::shared_ptr<PDU_RSC_ID_ITEM>,
        std::shared_ptr<PDU_UNIQUE_RESP_ID_TABLE_ITEM>>;

    PduApi();

    /// @brief Allocate PDU_MODULE_ITEM structure and fill the call-by-reference
    /// variable pModuleIdList
    ///
    /// @return the filled PDU_MODULE_ITEM structure
    std::shared_ptr<PDU_MODULE_ITEM> createModuleItem();

    /// @brief D-PDU API states (constructed, Not constructed)
    PduApiState pduapiStatus_{PduApiState::kUnconstructed};

    /// @brief list of the available MVCI protocol modules.
    ara::core::Map<UNUM32, Module> availableModules_;

    /// @brief D-PDU API data, events and param items
    std::list<PduDataType> pduData_;
};

#endif  // PDU_API_PDU_API_H_
