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

#ifndef SOURCE_DCM_DIAGNOSTIC_COMMUNICATION_MANAGER_INTERFACE_H_
#define SOURCE_DCM_DIAGNOSTIC_COMMUNICATION_MANAGER_INTERFACE_H_

/**********************************************************************************************************************
 *  INCLUDES
 *********************************************************************************************************************/

namespace ara
{
namespace diag
{
namespace dcm
{

namespace service
{
class DidHandler;
}

/**
 * Internal Interface of DCM component to provide access to diagnostic features required by DEM.
 */
class DCMInterface
{
public:
    DCMInterface() = default;
    virtual ~DCMInterface() = default;

    /**
     * \brief Returns the DidHandler configured for given did.
     *
     * \param did The DataIdentifier.
     *
     * Throws exception if either UDS Service 0x22 is not configured for internal procession or
     * no DidHandler is found for given did.
     */
    virtual std::shared_ptr<service::DidHandler> GetReadDidHandler(uint16_t did) = 0;
};

} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_DIAGNOSTIC_COMMUNICATION_MANAGER_INTERFACE_H_
