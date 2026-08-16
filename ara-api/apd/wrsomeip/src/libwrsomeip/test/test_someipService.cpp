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

#include "wrsomeip/someipService.h"
#include "gtest/gtest.h"

using namespace ::testing;

namespace
{
constexpr EVENT eventId{144};
constexpr EVENT otherEventId{193};
}  // namespace

struct RegisterEventTest : Test
{
    RegisterEventTest()
    {
        SLIST_INIT(&eventGroup.pInfo->evList);
    }

    EV_INFO eventInfo{eventId, nullptr, false, false, nullptr, nullptr};
    EV_INFO otherEventInfo{otherEventId, nullptr, false, false, nullptr, nullptr};
    EV_NODE event{&eventInfo, nullptr};
    EV_NODE otherEvent{&otherEventInfo, nullptr};

    EVGR_INFO eventGroupInfo{};
    EVGR_NODE eventGroup{&eventGroupInfo, nullptr};

    SOMEIP_SVC svc{};
    SRVC_NODE service{};
};

TEST_F(RegisterEventTest, eventShallBeAddedToEventGroup)
{
    EXPECT_EQ(OK, svcRegisterEv(&service, &event, &eventGroup));

    auto head = SLIST_FIRST(&eventGroup.pInfo->evList);
    EXPECT_EQ(&eventInfo, head->pInfo);
    EXPECT_FALSE(eventInfo.isOff);
}

TEST_F(RegisterEventTest, sameEventShallNotBeAddedToEventGroup)
{
    EXPECT_EQ(OK, svcRegisterEv(&service, &event, &eventGroup));
    EXPECT_EQ(OK, svcRegisterEv(&service, &event, &eventGroup));

    auto head = SLIST_FIRST(&eventGroup.pInfo->evList);
    EXPECT_EQ(&eventInfo, head->pInfo);
    EXPECT_FALSE(SLIST_NEXT(head, node));
    EXPECT_FALSE(eventInfo.isOff);
}

TEST_F(RegisterEventTest, otherEventShallBeAddedToEventGroup)
{
    EXPECT_EQ(OK, svcRegisterEv(&service, &event, &eventGroup));
    EXPECT_EQ(OK, svcRegisterEv(&service, &otherEvent, &eventGroup));
    auto head = SLIST_FIRST(&eventGroup.pInfo->evList);
    EXPECT_EQ(&otherEventInfo, head->pInfo);
    EXPECT_FALSE(otherEventInfo.isOff);

    auto next = SLIST_NEXT(head, node);
    EXPECT_EQ(&eventInfo, next->pInfo);
}

TEST_F(RegisterEventTest, eventShallBeAddedToEventGroupAsOfferedWhenTypeIsOffer)
{
    service.srvType = SRV_OFFER;
    service.pSvc = &svc;
    EXPECT_EQ(OK, svcRegisterEv(&service, &event, &eventGroup));

    auto head = SLIST_FIRST(&eventGroup.pInfo->evList);
    EXPECT_EQ(&eventInfo, head->pInfo);
    EXPECT_TRUE(eventInfo.isOff);
}
