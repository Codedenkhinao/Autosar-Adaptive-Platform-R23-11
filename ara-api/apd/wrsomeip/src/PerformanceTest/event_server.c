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

static BOOL g_subscrReceived = FALSE;

static void onSubscribe(SERVICE_APPLICATION* pSa, SERVICE service, INSTANCE instance, EVGR evgr, SUBS_STATE subscrState)
{
    if (SUBS_STATE_ACK == subscrState) {
        SOMEIP_LOG(SOMEIP_LOG_INFO,
            "TEST| Subscription successful for service %x, instance %x and event group %x",
            service,
            instance,
            evgr);
        g_subscrReceived = TRUE;
    }
}

static void sendEvents(SERVICE_APPLICATION* serverApp)
{
    static const int numberOfEvents = 5;

    for (int i = 0; i < numberOfEvents; ++i) {
        uint8_t data[] = {0x12, 0x34, 0x56, 0x78, 0x90, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, (uint8_t)i};
        SOMEIP_PAYLOAD* payload = someipPayloadNew(data, sizeof(data));
        servAppNotify(serverApp, g_servId, g_instId, g_eventId, payload);

        SOMEIP_LOG(SOMEIP_LOG_INFO, "TEST| event notification #%d sent", i);
        someipPayloadDelete(payload);
        waitMilliSecs(100);
    }
}

void waitForClientSubscription()
{
    while (!g_subscrReceived) {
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
    assert(serverApp);
    servAppCreate(serverApp);
    servAppStart(serverApp);

    servAppRegSubHnd(serverApp, g_servId, g_instId, SOMEIP_ANY_METHOD, &onSubscribe);

    servAppOfferServ(serverApp, g_servId, g_instId, DEMO_VER_MAJOR, DEMO_VER_MINOR);
    servAppOfferEvent(serverApp, g_servId, g_instId, g_eventId, g_eventGroupId, TRUE);

    waitForClientSubscription();

    sendEvents(serverApp);

    servAppStopOfferEvent(serverApp, g_servId, g_instId, g_eventId, g_eventGroupId);
    servAppStopOfferServ(serverApp, g_servId, g_instId, DEMO_VER_MAJOR, DEMO_VER_MINOR);

    SOMEIP_LOG(SOMEIP_LOG_INFO, "TEST| Server application finished with SUCCESS");

    servAppDelete(serverApp);

    return OK;
}
