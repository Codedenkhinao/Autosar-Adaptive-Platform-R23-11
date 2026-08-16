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

static BOOL isServiceAvailable = FALSE;
static BOOL respReceived = FALSE;

static uint8_t g_payload[] = {0xaa, 0x01, 0xc2, 0x0d, 0x11, 0xfe, 0xdb, 0x25};
static const int SIZE = sizeof g_payload / sizeof *g_payload;

static uint8_t g_expectedResp[] = {0x01, 0x0d, 0x11, 0x25, 0xaa, 0xc2, 0xdb, 0xfe};

static int g_availWaitTimeInMsecs = 0;
static int g_respWaitTimeInMsecs = 0;

static void onAvailability(SERVICE_APPLICATION* app, SERVICE service, INSTANCE instance, BOOL isAvail)
{
    assert(service == g_servId);
    assert(instance == g_instId);

    isServiceAvailable = isAvail;
    SOMEIP_LOG(SOMEIP_LOG_INFO, "TEST| Received service availability status %d", isServiceAvailable);
}

static void onMessage(SERVICE_APPLICATION* app, SOMEIP_MESSAGE* pMsgResp)
{
    assert(pMsgResp);
    assert(pMsgResp->pHdr);
    assert(pMsgResp->pPld);

    SOMEIP_HEADER* pHdr = pMsgResp->pHdr;
    SOMEIP_PAYLOAD* pPld = pMsgResp->pPld;

    assert(pHdr->service == g_servId);
    assert(pHdr->instance == g_instId);

    SOMEIP_LOG(SOMEIP_LOG_INFO,
        "TEST| Received response for service %x, instance %x, method %x",
        pHdr->service,
        pHdr->instance,
        pHdr->method);

    respReceived = TRUE;
    assert(memcmp(pPld->pData, g_expectedResp, SIZE) == 0);
}

static void assertNoAvailTimeout()
{
    static const int availWaitTimeLimitInSecs = 60;
    assert(g_availWaitTimeInMsecs < availWaitTimeLimitInSecs * 1000);
}

static void assertNoRespTimeout()
{
    static const int respWaitTimeLimitInSecs = 5;
    assert(g_respWaitTimeInMsecs < respWaitTimeLimitInSecs * 1000);
}

static void sendRequest(SERVICE_APPLICATION* clientApp, SERVICE serv, INSTANCE inst)
{
    static const BOOL reliable = FALSE;

    SOMEIP_PAYLOAD* pPld = someipPayloadNew(g_payload, SIZE);
    SOMEIP_MESSAGE* pMsgReq = someipCreateRequest(reliable);

    pMsgReq->pPld = pPld;
    pMsgReq->pHdr->service = serv;
    pMsgReq->pHdr->instance = inst;
    pMsgReq->pHdr->method = g_methId;

    servAppSend(clientApp, pMsgReq);

    someipPayloadDelete(pPld);
    someipMessageDelete(pMsgReq, NOT_RCV_MSG);
}

void waitForServiceAvailable()
{
    const int sleepTimeInMsecs = 100;
    while (!isServiceAvailable) {
        waitMilliSecs(sleepTimeInMsecs);
        g_availWaitTimeInMsecs += sleepTimeInMsecs;
        assertNoAvailTimeout();
    }
}

void waitForResponse()
{
    const int sleepTimeInMsecs = 100;
    while (!respReceived) {
        waitMilliSecs(sleepTimeInMsecs);
        g_respWaitTimeInMsecs += sleepTimeInMsecs;
        assertNoRespTimeout();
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

    SERVICE_APPLICATION* clientApp = servAppNew("client");
    servAppCreate(clientApp);

    servAppRegAvailHnd(clientApp, g_servId, g_instId, &onAvailability);
    servAppRegMsgHnd(clientApp, g_servId, g_instId, g_methId, &onMessage);
    servAppRequestServ(clientApp, g_servId, g_instId, DEMO_VER_MAJOR, DEMO_VER_MINOR);

    servAppStart(clientApp);

    waitForServiceAvailable();

    sendRequest(clientApp, g_servId, g_instId);

    waitForResponse();

    SOMEIP_LOG(SOMEIP_LOG_INFO, "TEST| Client application finished with SUCCESS");

    servAppDelete(clientApp);

    return OK;
}
