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
#include <string.h>
#include <netinet/in.h>
#include <wrsomeip/someipSerial.h>

/* forward declarations */

LOCAL void someipSerialReset(SOMEIP_SERIAL* pSer);
LOCAL BOOL someipSerialSBool(SOMEIP_SERIAL* pSer, const BOOL* value, uint32_t length);
LOCAL BOOL someipSerialS8(SOMEIP_SERIAL* pSer, const uint8_t* pValue, uint32_t length);
LOCAL BOOL someipSerialS16(SOMEIP_SERIAL* pSer, const uint16_t* pValue, uint32_t length);
LOCAL BOOL someipSerialS32(SOMEIP_SERIAL* pSer, const uint32_t* pValue, uint32_t length, BOOL v24bits);
LOCAL BOOL someipSerialSStr(SOMEIP_SERIAL* pSer, uint8_t* pStr, uint32_t length);
LOCAL BOOL someipSerialDBool(SOMEIP_SERIAL* pSer, BOOL* pValue, uint32_t length);
LOCAL BOOL someipSerialD8(SOMEIP_SERIAL* pSer, uint8_t* pValue, uint32_t length);
LOCAL BOOL someipSerialD16(SOMEIP_SERIAL* pSer, uint16_t* pValue, uint32_t length);
LOCAL BOOL someipSerialD32(SOMEIP_SERIAL* pSer, uint32_t* pValue, uint32_t length, BOOL v24bits);
LOCAL BOOL someipSerialDStr(SOMEIP_SERIAL* pSer, uint8_t* pStr, uint32_t length);

/*******************************************************************************
 *
 * someipSerialNew - create new SOME/IP message payload serializer
 *
 * This routine allocates new SOME/IP message payload serializer.
 *
 * RETURNS: pointer to the new create message payload serializer.
 *
 * SEE ALSO: someipSerialDelete()
 */

SOMEIP_SERIAL* someipSerialNew(uint8_t* pData, uint32_t size)
{
    SOMEIP_SERIAL* pSer;

    pSer = (SOMEIP_SERIAL*)malloc(sizeof(SOMEIP_SERIAL));

    if (pSer != NULL) {
        pSer->pData = pData;
        pSer->size = size;
        pSer->pos = 0;
        pSer->pReset = someipSerialReset;
        pSer->pSerBool = someipSerialSBool;
        pSer->pSer8 = someipSerialS8;
        pSer->pSer16 = someipSerialS16;
        pSer->pSer32 = someipSerialS32;
        pSer->pSerStr = someipSerialSStr;
        pSer->pDesBool = someipSerialDBool;
        pSer->pDes8 = someipSerialD8;
        pSer->pDes16 = someipSerialD16;
        pSer->pDes32 = someipSerialD32;
        pSer->pDesStr = someipSerialDStr;
    }

    return pSer;
}

/*******************************************************************************
 *
 * someipSerialDelete - delete SOME/IP message payload serializer
 *
 * This routine frees the existing SOME/IP message payload serializer.
 *
 * RETURNS: N/A
 *
 * SEE ALSO: someipSerialNew()
 */

void someipSerialDelete(SOMEIP_SERIAL* pSer)
{
    free(pSer);

    return;
}

/*******************************************************************************
 *
 * someipSerialReset - reset serialization process
 *
 * This routine resets the serialization process by resetting the current
 * position to the begging of the data.
 *
 * RETURNS: pointer to the new create message payload serializer.
 *
 * SEE ALSO: someipSerialS8(), someipSerialS16(), someipSerialS32()
 */

LOCAL void someipSerialReset(SOMEIP_SERIAL* pSer)
{
    pSer->pos = 0;

    return;
}

/*******************************************************************************
 *
 * someipSerialSBool - serialize array of bool value of length into the buffer
 *
 * This routine places the supplied bool array data into the buffer in the proper
 * byte ordering and updates the current position accordingly. For single value
 * use length of 1.
 *
 * RETURNS:
 * - TRUE - serialization successfully done
 * - FALSE - serialization failed due to not enough buffer space
 *
 * SEE ALSO: someipSerialS16(), someipSerialS32()
 */

LOCAL BOOL someipSerialSBool(SOMEIP_SERIAL* pSer, const BOOL* pValue, uint32_t length)
{
    uint32_t i = 0;

    if (((pSer->pos + (length * SOMEIP_DATA_LEN_BOOL)) > pSer->size) || (length == 0)) {
        return FALSE;
    }

    for (i = 0; i < length; i++) {
        pSer->pData[pSer->pos++] = (uint8_t)pValue[i];
    }

    return TRUE;
}

/*******************************************************************************
 *
 * someipSerialS8 - serialize array of 1 byte value of length into the buffer
 *
 * This routine places the supplied 1 byte array into the buffer in the proper
 * byte ordering and updates the current position accordingly. For single value
 * use length of 1.
 *
 * RETURNS:
 * - TRUE - serialization successfully done
 * - FALSE - serialization failed due to not enough buffer space
 *
 * SEE ALSO: someipSerialS16(), someipSerialS32()
 */

LOCAL BOOL someipSerialS8(SOMEIP_SERIAL* pSer, const uint8_t* pValue, uint32_t length)
{
    uint32_t i = 0;

    if (((pSer->pos + (length * SOMEIP_DATA_LEN_UINT8)) > pSer->size) || (length == 0)) {
        return FALSE;
    }

    for (i = 0; i < length; i++) {
        pSer->pData[pSer->pos++] = pValue[i];
    }

    return TRUE;
}

/*******************************************************************************
*
* someipSerialS16 - serialize array of 2 bytes value of length into the buffer
*
* This routine places the supplied 2 bytes array into the buffer in the proper
* byte ordering and updates the current position accordingly. For single value
* use length of 1.
*
* RETURNS:
* - TRUE - serialization successfully done
* - FALSE - serialization failed due to not enough buffer space

* SEE ALSO: someipSerialS8(), someipSerialS32()
*/

LOCAL BOOL someipSerialS16(SOMEIP_SERIAL* pSer, const uint16_t* pValue, uint32_t length)
{
    uint32_t i = 0;

    if (((pSer->pos + (length * SOMEIP_DATA_LEN_UINT16)) > pSer->size) || (length == 0)) {
        return FALSE;
    }

    for (i = 0; i < length; i++) {
        WriteUint16BigEndian(pValue[i], pSer->pData, pSer->pos);
        pSer->pos += SOMEIP_DATA_LEN_UINT16;
    }

    return TRUE;
}

/*******************************************************************************
 *
 * someipSerialS32 - serialize array of 4 bytes value of length into the buffer
 *
 * This routine places the supplied 4 bytes array into the buffer in the proper
 * byte ordering and updates the current position accordingly. For single value
 * use length of 1.
 * If the value has to be considered as a 24 bits value then last param should be
 * TRUE.
 *
 * RETURNS:
 * - TRUE - serialization successfully done
 * - FALSE - serialization failed due to not enough buffer space
 *
 * SEE ALSO: someipSerialS8(), someipSerialS16()
 */

LOCAL BOOL someipSerialS32(SOMEIP_SERIAL* pSer, const uint32_t* pValue, uint32_t length, BOOL v24bits)
{
    uint32_t i = 0;

    uint32_t valueSz;

    if (v24bits) {
        valueSz = SOMEIP_DATA_LEN_UINT24;
    } else {
        valueSz = SOMEIP_DATA_LEN_UINT32;
    }

    if (((pSer->pos + valueSz) > pSer->size) || (length == 0)) {
        return FALSE;
    }

    for (i = 0; i < length; i++) {

        if (v24bits) {

            WriteUint24BigEndian(pValue[i], pSer->pData, pSer->pos);

        } else {

            WriteUint32BigEndian(pValue[i], pSer->pData, pSer->pos);
        }
        pSer->pos += valueSz;
    }

    return TRUE;
}

/*******************************************************************************
 *
 * someipSerialSStr - serialize string into the buffer
 *
 * This routine places the supplied string data into the buffer in the proper
 * byte ordering and updates the current position accordingly.
 *
 * RETURNS:
 * - TRUE - serialization successfully done
 * - FALSE - serialization failed due to not enough buffer space
 *
 * SEE ALSO: someipSerialS8(), someipSerialS16()
 */

LOCAL BOOL someipSerialSStr(SOMEIP_SERIAL* pSer, uint8_t* pStr, uint32_t length)
{
    if ((pSer->pos + length) > pSer->size) {
        return FALSE;
    }

    memcpy(pSer->pData + pSer->pos, pStr, length);
    pSer->pos += length;

    return TRUE;
}

/*******************************************************************************
 *
 * someipSerialDBool - deserialize array of bool value of length from the buffer
 *
 * This routine extracts bool data from the buffer in the proper byte ordering
 * and updates the current position accordingly. For single value use length of
 * 1.
 *
 * RETURNS:
 * - TRUE - deserialization successfully done
 * - FALSE - deserialization failed due to not available data in buffer
 *
 * SEE ALSO: someipSerialD16(), someipSerialD32()
 */

LOCAL BOOL someipSerialDBool(SOMEIP_SERIAL* pSer, BOOL* pValue, uint32_t length)
{
    uint32_t i = 0;

    if (((pSer->pos + (length * SOMEIP_DATA_LEN_BOOL)) > pSer->size) || (length == 0)) {
        return FALSE;
    }

    for (i = 0; i < length; i++) {
        pValue[i] = pSer->pData[pSer->pos++];
    }

    return TRUE;
}

/*******************************************************************************
 *
 * someipSerialD8 - deserialize array of 1 byte value of length from the buffer
 *
 * This routine extracts 1 byte array from the buffer in the proper byte ordering
 * and updates the current position accordingly. For single value use length of
 * 1.
 *
 * RETURNS:
 * - TRUE - deserialization successfully done
 * - FALSE - deserialization failed due to not available data in buffer
 *
 * SEE ALSO: someipSerialD16(), someipSerialD32()
 */

LOCAL BOOL someipSerialD8(SOMEIP_SERIAL* pSer, uint8_t* pValue, uint32_t length)
{
    uint32_t i = 0;

    if (((pSer->pos + (length * SOMEIP_DATA_LEN_UINT8)) > pSer->size) || (length == 0)) {
        return FALSE;
    }

    for (i = 0; i < length; i++) {
        pValue[i] = pSer->pData[pSer->pos++];
    }

    return TRUE;
}

/*******************************************************************************
 *
 * someipSerialD16 - deserialize array of 2 bytes value of length from the buffer
 *
 * This routine extracts 2 bytes data from the buffer in the proper byte ordering
 * and updates the current position accordingly. For single value use length of
 * 1.
 *
 * RETURNS:
 * - TRUE - deserialization successfully done
 * - FALSE - deserialization failed due to not available data in buffer
 *
 * SEE ALSO: someipSerialD8(), someipSerialD32()
 */

LOCAL BOOL someipSerialD16(SOMEIP_SERIAL* pSer, uint16_t* pValue, uint32_t length)
{
    uint32_t i = 0;

    if (((pSer->pos + (length * SOMEIP_DATA_LEN_UINT16)) > pSer->size) || (length == 0)) {
        return FALSE;
    }

    for (i = 0; i < length; i++) {
        pValue[i] = ReadUint16BigEndian(pSer->pData, pSer->pos);
        pSer->pos += SOMEIP_DATA_LEN_UINT16;
    }

    return TRUE;
}

/*******************************************************************************
 *
 * someipSerialD32 - deserialize array of 4 bytes value of length from the buffer
 *
 * This routine extracts 4 bytes data from the buffer in the proper byte ordering
 * and updates the current position accordingly. For single value use length of
 * 1.
 * If the value has to be considered as a 24 bits value then last param should be
 * TRUE.
 *
 * RETURNS:
 * - TRUE - deserialization successfully done
 * - FALSE - deserialization failed due to not available data in buffer
 *
 * SEE ALSO: someipSerialUint8(), someipSerialUint16()
 */

LOCAL BOOL someipSerialD32(SOMEIP_SERIAL* pSer, uint32_t* pValue, uint32_t length, BOOL v24bits)
{
    uint32_t i = 0;

    uint32_t valueSz;

    if (v24bits) {
        valueSz = SOMEIP_DATA_LEN_UINT24;
    } else {
        valueSz = SOMEIP_DATA_LEN_UINT32;
    }

    if (((pSer->pos + (length * valueSz)) > pSer->size) || (length == 0)) {
        return FALSE;
    }

    for (i = 0; i < length; i++) {

        if (v24bits) {
            pValue[i] = ReadUint24BigEndian(pSer->pData, pSer->pos);

        } else {
            pValue[i] = ReadUint32BigEndian(pSer->pData, pSer->pos);
        }

        pSer->pos += valueSz;
    }

    return TRUE;
}

/*******************************************************************************
 *
 * someipSerialDStr - deserialize string from the buffer
 *
 * This routine extracts string data from the buffer in the proper byte ordering
 * and updates the current position accordingly.
 *
 * RETURNS:
 * - TRUE - deserialization successfully done
 * - FALSE - deserialization failed due to not enough buffer space
 *
 * SEE ALSO: someipSerialS8(), someipSerialS16()
 */

LOCAL BOOL someipSerialDStr(SOMEIP_SERIAL* pSer, uint8_t* pStr, uint32_t length)
{
    if ((pSer->pos + length) > pSer->size) {
        return FALSE;
    }

    memcpy(pStr, pSer->pData + pSer->pos, length);
    pSer->pos += length;

    return TRUE;
}
