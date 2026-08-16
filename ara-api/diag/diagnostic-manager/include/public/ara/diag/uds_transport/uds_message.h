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

/// @file

#ifndef APD_ARA_DIAG_UDS_TRANSPORT_UDS_MESSAGE_H_
#define APD_ARA_DIAG_UDS_TRANSPORT_UDS_MESSAGE_H_

#include <cstdint>  // uint8_t
#include <memory>  // unique_ptr

#include "ara/core/map.h"
#include "ara/core/string.h"

#include "protocol_types.h"  // ByteVector

namespace ara
{
namespace diag
{
namespace uds_transport
{

/// @brief Class which represents a UDS message
///
/// @uptrace{SWS_DM_00291}
class UdsMessage
{
public:
    /// @brief Type for UDS source and target addresses.
    ///
    /// @uptrace{SWS_DM_00293}
    using Address = uint16_t;
    /// @brief Type for the meta information attached to a UdsMessage.
    ///
    /// @uptrace{SWS_DM_00294}
    using MetaInfoMap = ara::core::Map<ara::core::String, ara::core::String>;
    /// @brief Type of target address in UdsMessage.
    ///
    /// @uptrace{SWS_DM_00296}
    enum class TargetAddressType : std::uint8_t
    {
        kPhysical = 0,
        kFunctional = 1
    };

private:
    /// @brief Payload of the uds message.
    ///
    /// @uptrace{SWS_DM_00291}
    /// @uptrace{SWS_DM_09028}
    ara::diag::uds_transport::ByteVector payload_{};

protected:
    /// @brief non public default ctor
    ///
    /// @uptrace{SWS_DM_09012}
    UdsMessage() = default;

    /// @brief Copy constructing the uds message.
    /// @param other  Object to copy-construct from.
    ///
    /// @uptrace{SWS_DM_09011}
    UdsMessage(const UdsMessage& other) = default;

    /// @brief Move constructing the uds message.
    /// @param other  Object to move-construct from.
    ///
    /// @uptrace{SWS_DM_09013}
    UdsMessage(UdsMessage&& other) noexcept = default;

    /// @brief Copy assigning the uds message.
    /// @param other   Object to copy-assign from.
    ///
    /// @uptrace{SWS_DM_09014}
    UdsMessage& operator=(const UdsMessage& other) = default;

    /// @brief Move assigning the uds message.
    /// @param other   Object to move-assign from.
    ///
    /// @uptrace{SWS_DM_09018}
    UdsMessage& operator=(UdsMessage&& other) noexcept = default;

    UdsMessage(const Address source_address,
        const Address target_address,
        const uds_transport::ByteVector& payload = {});

public:
    /// @uptrace{SWS_DM_09010}
    virtual ~UdsMessage() = default;

    /// @uptrace{SWS_DM_00302}
    virtual void AddMetaInfo(std::shared_ptr<const MetaInfoMap> meta_info);

    /// @brief Get the UDS message data starting with the SID (A_Data as per ISO)
    ///
    /// @uptrace{SWS_DM_00300}
    virtual const uds_transport::ByteVector& GetPayload() const;

    /// @brief Return the underlying buffer for write access.
    ///
    /// @uptrace{SWS_DM_00301}
    virtual uds_transport::ByteVector& GetPayload();

    /// @brief Get the source address of the uds message.
    ///
    /// @uptrace{SWS_DM_00297}
    virtual Address GetSa() const noexcept;

    /// @brief Get the target address of the uds message.
    ///
    /// @uptrace{SWS_DM_00298}
    virtual Address GetTa() const noexcept;

    /// @brief Get the target address type of the uds message.
    ///
    /// @uptrace{SWS_DM_00299}
    virtual TargetAddressType GetTaType() const noexcept;

private:
    Address source_address_{0};
    Address target_address_{0};
};

/// @brief unique_ptr for constant UdsMessages as provided by the generic/core DM part towards the
/// UdsTransportLayer-Plugin.
///
/// @uptrace{SWS_DM_00304}
using UdsMessageConstPtr = std::unique_ptr<const UdsMessage>;

/// @brief unique_ptr for UdsMessagesas provided by the generic/core DM part towards the UdsTransportLayer-Plugin.
///
/// @uptrace{SWS_DM_00303}
using UdsMessagePtr = std::unique_ptr<UdsMessage>;

} /* namespace uds_transport */
} /* namespace diag */
} /* namespace ara */

#endif  // APD_ARA_DIAG_UDS_TRANSPORT_UDS_MESSAGE_H_
