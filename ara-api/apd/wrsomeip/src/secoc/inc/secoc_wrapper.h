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

#ifndef LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_WRAPPER_H_
#define LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_WRAPPER_H_

#include <wrsomeip/wrsomeip.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \brief Initiallizes secoc library, load configurations and register for
 * \status reporting services
 * \param[in] App - host application for the library
 * \param[in] EventHandler - host application for the library
 * \return  An indication if authentication was successful
 * operation.
 */
bool secoc_wrapper_init(SERVICE_APPLICATION* App);

/**
 * \brief clears secoc library configurations.
 * \param[in] App - host application for the library
 * \return  An indication if authentication was successful
 * operation.
 */
bool secoc_wrapper_deinit();

/**
 * \brief checks if secoc is configured for specifed service and event.
 * \param[in] serviceId - id of service for which secoc config check required
 * \param[in] eventId - id of event /  method / field for secoc config check
 * \return  An indication if authentication was successful
 * operation.
 */
bool secoc_is_msg_secured(uint16_t serviceId, uint16_t eventId, uint32_t commPort);

/**
 * \brief Performs SecOC authentication on the given authentic PDU.
 * \param[in] pAuthPdu The authentic PDU to perform authentication on.
 * \param[in] authpduLength Length of Authentic pdu in bytes.
 * \param[out] pSecPdu The secured PDU buffer to be filled with the result. Required
 *             sufficiently size will be allocated by library to fit the secured PDU.
 * \param[out] secpduLength Length of secured pdu in bytes.
 * \return  An indication if authentication was successful
 * operation.
 */
bool secoc_wrapper_authenticate(uint16_t serviceId,
    uint16_t eventId,
    uint8_t* pAuthPdu, /* input parameter - pdu to be secured*/
    uint32_t authpduLength, /* input - length of authentic pdu */
    uint8_t* pSecPdu, /* output parameter - secured pdu. */
    uint32_t* secpduLength); /* in/out - Input - Size of buffer provided, output - size of secured pdu */

/**
 * \brief Performs SecOC verification on the given secured PDU.
 * \param[in] pSecPdu The authentic PDU to perform authentication on.
 * \param[in] secpduLength Length of Authentic pdu in bytes.
 * \param[out] pAuthPdu The authentic PDU buffer to be filled with the result. Required
 *             sufficient size will be allocated by library to fit the authentic PDU.
 * \param[out] authpduLength Length of authentic pdu in bytes.
 * \return  An indication if verification was successful
 * operation.
 */
bool secoc_wrapper_verify(uint16_t serviceId,
    uint16_t eventId,
    uint8_t* pSecPdu, /* input - secured pdu to be verified*/
    uint32_t secpduLength, /* input - total length of secured pdu buffer*/
    uint8_t* pAuthPdu, /* output - authentic message will be copied in this buffer.*/
    uint32_t* authpduLength); /* in/out - Input - Size of buffer provided, output - size of authentic pdu */

uint32_t secoc_wrapper_getHeaderSize(const uint16_t serviceId, const uint16_t eventId);

#ifdef _cplusplus
}
#endif

#endif  // LIB_LIBSECOC_INCLUDE_ARA_COM_SECOC_WRAPPER_H_
