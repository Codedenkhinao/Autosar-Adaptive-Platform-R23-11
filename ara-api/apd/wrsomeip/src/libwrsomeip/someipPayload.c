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

/* includes */

#include <stdlib.h> /* for dynamic memory management */
#include <wrsomeip/someipPayload.h>

/****************************************************************************
 *
 * someipPayloadNew - create new SOME/IP message payload
 *
 * This routine allocates new SOME/IP message payload.
 * In case the data buffer is already provided, that is the case of local
 * endpoints communication, where, for performance improvements, the
 * serialization is not required, thus "local" flag is marked and no
 * serialization handler is created.
 * For network endpoints communication the data buffer is allocated according to
 * the specified size and serialization handler is created.
 *
 * RETURNS:
 * - pointer to the new create message payload
 * - NULL - memory allocation fails
 *
 * SEE ALSO: someipPayloadDelete()
 */

SOMEIP_PAYLOAD* someipPayloadNew(uint8_t* pData, uint32_t size)
{
    SOMEIP_PAYLOAD* pPayload;

    pPayload = (SOMEIP_PAYLOAD*)malloc(sizeof(SOMEIP_PAYLOAD));
    if (pPayload != NULL) {
        pPayload->size = size;

        /*
         * in case of local endpoint serialization is not needed and data
         * structure maybe be used as data payload, otherwise alloc memory for
         * pData.
         */

        if (pData != NULL) {
            pPayload->pData = (uint8_t*)pData;
            pPayload->local = TRUE;
        } else {
            pPayload->local = FALSE;
            pPayload->pData = (uint8_t*)malloc(pPayload->size);
            if (pPayload->pData == NULL) {
                free(pPayload);
                pPayload = NULL;
            }
        }
    }

    return pPayload;
}

/*******************************************************************************
 *
 * someipPayloadDelete - delete SOME/IP message payload
 *
 * This routine frees the existing SOME/IP message payload and data buffer in
 * case of non local.
 *
 * RETURNS: N/A
 *
 * SEE ALSO: someipPayloadNew()
 */

void someipPayloadDelete(SOMEIP_PAYLOAD* pPayload)
{
    if (pPayload != NULL) {
        if ((pPayload->pData != NULL) && !pPayload->local) {
            free(pPayload->pData);
        }
        free(pPayload);
    }
}
