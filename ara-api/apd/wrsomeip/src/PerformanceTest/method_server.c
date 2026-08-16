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

#include "utils.h"
#include "const.h"
#include <wrsomeip/someipLogger.h>
#include <wrsomeip/wrsomeip.h>
#include <dlt/dlt.h>
#include <assert.h>

static const SD_SERVICE g_servId = DEMO_SERV_ID;
static const SD_INSTANCE g_instId = DEMO_INST_ID;
static const METHOD g_methId = DEMO_METH_ID;

static BOOL g_reqReceived = FALSE;

static int cmpFunc(const void* lhs, const void* rhs)
{
    return *(const uint8_t*)lhs - *(const uint8_t*)rhs;
}

static void onMessage(SERVICE_APPLICATION* pSa, SOMEIP_MESSAGE* pMsgReq)
{
    assert(pMsgReq);
    assert(pMsgReq->pHdr);
    assert(pMsgReq->pPld);

    SOMEIP_HEADER* pHdr = pMsgReq->pHdr;
    SOMEIP_PAYLOAD* pPld = pMsgReq->pPld;

    SOMEIP_LOG(SOMEIP_LOG_INFO,
        "TEST| Received request for service %x, method %x, instance %x from client %x, session %x, msg size [%d]",
        pHdr->service,
        pHdr->method,
        pHdr->instance,
        pHdr->client,
        pHdr->session,
        pPld->size);

    uint8_t* payload = malloc(pPld->size);
    memcpy(payload, pPld->pData, pPld->size);
    qsort(payload, pPld->size, sizeof(uint8_t), cmpFunc);

    SOMEIP_PAYLOAD* pPldResp = someipPayloadNew(payload, pPld->size);
    SOMEIP_MESSAGE* pMsgResp = someipCreateResponse(pMsgReq);
    pMsgResp->pPld = pPldResp;

    servAppSend(pSa, pMsgResp);

    g_reqReceived = TRUE;

    someipPayloadDelete(pPldResp);
    someipMessageDelete(pMsgResp, NOT_RCV_MSG);
    free(payload);
}

void waitForClientRequest()
{
    while (!g_reqReceived) {
        waitMilliSecs(100);
    }
}

int main(int argc, char* argv[])
{
    struct Params params = getParamsFromArgs(argc, argv);

    if (params.delay > 0) {
        waitMilliSecs(params.delay);
    }

    if (params.logMode == Enabled) {
        dlt_init();
        dlt_enable_local_print();
    }

    dlt_set_resend_timeout_atexit(100);

    SERVICE_APPLICATION* serverApp = servAppNew("server");
    servAppCreate(serverApp);

    servAppRegMsgHnd(serverApp, g_servId, g_instId, g_methId, &onMessage);
    servAppOfferServ(serverApp, g_servId, g_instId, DEMO_VER_MAJOR, DEMO_VER_MINOR);

    servAppStart(serverApp);

    waitForClientRequest();

    servAppStopOfferServ(serverApp, g_servId, g_instId, DEMO_VER_MAJOR, DEMO_VER_MINOR);

    SOMEIP_LOG(SOMEIP_LOG_INFO, "TEST| Server application finished with SUCCESS");

    servAppDelete(serverApp);

    return OK;
}
