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

#ifndef COM_PRIMITVE_COM_PRIMITIVE_H_
#define COM_PRIMITVE_COM_PRIMITIVE_H_

#include <iostream>
#include <iterator>
#include <memory>
#include "ara/core/vector.h"

#include "dpduapi/interface.h"
#include "logging/logging.h"

/// @brief ComPrimitive (CoP) is a basic communication element holding data and
///        controlling the exchange of data between the D‐PDU API implementation
///        and the ECU.
class ComPrimitive
{
public:
    /// @brief Create a ComPrimitive
    /// @param uiCoPType Type of the ComPrimitive
    /// @param uiCoPDataSize Size of data for the ComPrimitive if 0, no data is
    /// supplied
    /// @param pCoPData Reference of the buffer holding the data; NULL if no data
    /// is supplied.
    /// @param pCopCtrlData Pointer to the control data structure for the
    /// ComPrimitive;
    ///        NULL if no control data are supplied.
    /// @param pCoPTag Application‐specific tag value providing additional
    /// information
    ///        concerning the event source (e.g. pointer into application‐specific
    ///        structure for ComLogicalLink)
    /// @return shared_ptr to created ComPrimitive
    static std::shared_ptr<ComPrimitive> create(T_PDU_COPT uiCoPType,
        UNUM32 uiCoPDataSize,
        UNUM8* pCoPData,
        const PDU_COP_CTRL_DATA* pCopCtrlData,
        void* pCoPTag);

    /// @brief Get reference to data the ComPrimitive is holding
    /// @return reference to data the ComPrimitive is holding
    const ara::core::Vector<UNUM8>& data();

    /// @brief Change state of ComPrimitve to executing
    void execute();

    /// @brief Change state of ComPrimitve to finished
    void finish();

    /// @brief Get the control data of the ComPrimitve
    /// @return Reference to control data of the ComPrimitve
    const PDU_COP_CTRL_DATA& getCtrlData() const;

    /// @brief Get the pdu status of the ComPrimitve
    /// @return Status of the the ComPrimitive
    E_PDU_STATUS getPduStatus() const;

    /// @brief Get the type of the ComPrimitve
    /// @return Type of the ComPrimitive
    T_PDU_COPT getType() const;

    /// @brief Get the handle of the ComPrimitve
    /// @return Handle of the ComPrimitve
    UNUM32 getHandle() const;

    /// @brief Get the application‐specific tag of the ComPrimitve
    /// @return Application‐specific tag of the ComPrimitve
    void* getTag() const;

private:
    /// @brief ComPrimitive internal state type
    enum class ComPrimitiveState
    {
        kIdle = 0,
        kExecuting,
        kFinished
    };

    ComPrimitive(T_PDU_COPT uiCoPType,
        UNUM32 uiCoPDataSize,
        UNUM8* pCoPData,
        const PDU_COP_CTRL_DATA* pCopCtrlData,
        void* pCoPTag);

    /// @brief ComPrimitive internal state
    ComPrimitiveState state_{ComPrimitiveState::kIdle};

    /// @brief Type of the ComPrimitive
    T_PDU_COPT type_;

    /// @brief Reference of the buffer holding the data
    ara::core::Vector<UNUM8> data_;

    /// @brief Application‐specific tag value
    void* tag_;

    /// @brief ComPrimitive handle
    UNUM32 hCoP_;

    /// @brief Control data structure
    PDU_COP_CTRL_DATA ctrlData_;

    struct MakeSharedEnabler;
};

/// @brief Helper struct to hide constructor of ComPrimitive, thus only
///        by using the create interface a shared_ptr of the created
///        ComPrimitive is returned
struct ComPrimitive::MakeSharedEnabler : public ComPrimitive
{
    MakeSharedEnabler(T_PDU_COPT uiCoPType,
        UNUM32 uiCoPDataSize,
        UNUM8* pCoPData,
        const PDU_COP_CTRL_DATA* pCopCtrlData,
        void* pCoPTag)
        : ComPrimitive(uiCoPType, uiCoPDataSize, pCoPData, pCopCtrlData, pCoPTag)
    { }
};

#endif  // COM_PRIMITVE_COM_PRIMITIVE_H_
