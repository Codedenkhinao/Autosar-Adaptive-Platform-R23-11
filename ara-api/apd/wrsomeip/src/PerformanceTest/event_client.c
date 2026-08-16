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
static const EVENT g_eventId = DEMO_EV;
static const EVGR g_eventGroupId = DEMO_EVGR;

static BOOL g_isServiceAvailable = FALSE;
static int g_receivedNumberOfEvents = 0;

static int g_availWaitTimeInMsecs = 0;
static int g_eventWaitTimeInMsecs = 0;

static void onMessage(SERVICE_APPLICATION* app, SOMEIP_MESSAGE* msg)
{
    assert(msg);
    assert(msg->pHdr);
    assert(msg->pPld);

    SOMEIP_HEADER* pHdr = msg->pHdr;
    SOMEIP_PAYLOAD* pPld = msg->pPld;

    assert(pHdr->msgType == E_NOTIFICATION);

    SOMEIP_LOG(SOMEIP_LOG_INFO,
        "TEST| Received event notification for service %x, instance %x, method %x, msg type %d",
        pHdr->service,
        pHdr->instance,
        pHdr->method,
        pHdr->msgType);

    if (pHdr->msgType == E_NOTIFICATION) {
        const uint8_t expectedPayload[]
            = {0x12, 0x34, 0x56, 0x78, 0x90, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, (uint8_t)g_receivedNumberOfEvents};
        assert(memcmp(pPld->pData, expectedPayload, sizeof(expectedPayload)) == 0);
        g_receivedNumberOfEvents++;
    }
}

static void subscribe(SERVICE_APPLICATION* app)
{
    servAppRequestEvent(app, g_servId, g_instId, g_eventId, g_eventGroupId, TRUE);
    servAppSubscribe(app, g_servId, g_instId, g_eventGroupId, DEMO_VER_MAJOR, g_eventId);
}

static void unsubscribe(SERVICE_APPLICATION* app)
{
    servAppUnsubscribe(app, g_servId, g_instId, g_eventGroupId);
}

static void onAvailability(SERVICE_APPLICATION* app, SERVICE service, INSTANCE instance, BOOL isAvail)
{
    assert(service == g_servId);
    assert(instance == g_instId);

    SOMEIP_LOG(SOMEIP_LOG_INFO, "TEST| Received service availability status %d", isAvail);

    g_isServiceAvailable = isAvail;

    if (g_isServiceAvailable) {
        subscribe(app);
    }
}

static bool allEventsReceived()
{
    static const int expectedNumberOfEvents = 5;
    return g_receivedNumberOfEvents == expectedNumberOfEvents;
}

static void assertNoAvailTimeout()
{
    static const int availWaitTimeLimitInSecs = 60;
    assert(g_availWaitTimeInMsecs < availWaitTimeLimitInSecs * 1000);
}

static void assertNoEventNotificationTimeout()
{
    static const int eventWaitTimeLimitInSecs = 5;
    assert(g_eventWaitTimeInMsecs < eventWaitTimeLimitInSecs * 1000);
}

void waitForServiceAvailable()
{
    const int sleepTimeInMsecs = 100;
    while (!g_isServiceAvailable) {
        waitMilliSecs(sleepTimeInMsecs);
        g_availWaitTimeInMsecs += sleepTimeInMsecs;
        assertNoAvailTimeout();
    }
}

void waitForEvents()
{
    const int sleepTimeInMsecs = 100;
    while (!allEventsReceived()) {
        waitMilliSecs(sleepTimeInMsecs);
        g_eventWaitTimeInMsecs += sleepTimeInMsecs;
        assertNoEventNotificationTimeout();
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

    servAppStart(clientApp);

    servAppRegAvailHnd(clientApp, g_servId, g_instId, &onAvailability);
    servAppRegMsgHnd(clientApp, g_servId, g_instId, SOMEIP_ANY_METHOD, &onMessage);
    servAppRequestServ(clientApp, g_servId, g_instId, DEMO_VER_MAJOR, DEMO_VER_MINOR);

    waitForServiceAvailable();

    waitForEvents();

    SOMEIP_LOG(SOMEIP_LOG_INFO, "TEST| Client application finished with SUCCESS");

    if (g_isServiceAvailable) {
        unsubscribe(clientApp);
    }

    servAppDelete(clientApp);

    return OK;
}
