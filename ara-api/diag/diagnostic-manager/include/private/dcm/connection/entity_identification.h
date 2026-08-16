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

#ifndef ARA_DIAG_DCM_CONNECTION_ENTITY_IDENTIFICATION_H_
#define ARA_DIAG_DCM_CONNECTION_ENTITY_IDENTIFICATION_H_

#include "ara/diag/uds_transport/protocol_types.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace connection
{

/// @brief Base class for entity identification.
class EntityIdentification
{
public:
    EntityIdentification() = default;
    virtual ~EntityIdentification() = default;

    /// @brief Gets a MAC (DoIp Entity Identification) for a given IPv4 address
    ///
    /// @param[in] socket A socket to which a specific NIC device must already be bound to
    ///                   in order to get the MAC from it using getsockopt()
    /// @param[in,out] eid entity identification buffer
    /// @return Returns true if output value is valid.
    virtual bool GetEntityIdentification(const int socket, ara::diag::uds_transport::ByteVector& eid);  // NOLINT

protected:
    /// @brief Fills the EID buffer with default values as described in ISO13400-2, Table 40
    ///
    /// @param[in,out] eid The buffer to be filled with default values
    void FillBufferWithInvalidValue(ara::diag::uds_transport::ByteVector& eid);
};

}  // namespace connection
}  // namespace dcm
}  // namespace diag
}  // namespace ara

#endif  // ARA_DIAG_DCM_CONNECTION_ENTITY_IDENTIFICATION_H_
