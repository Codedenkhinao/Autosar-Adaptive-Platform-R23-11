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

#include "wrsomeip/serviceApplication.h"
#include "gtest/gtest.h"

using namespace ::testing;

namespace
{
constexpr SERVICE service{125};
constexpr SERVICE otherService{852};
constexpr INSTANCE instance{2401};
constexpr INSTANCE otherInstance{6449};
constexpr METHOD method{63};
constexpr METHOD otherMethod{92};
constexpr EVGR eventGroup{14};
constexpr EVGR otherEventGroup{27};
constexpr MAJOR_VERSION majorVersion{4};
constexpr MINOR_VERSION minorVersion{2};
}  // namespace

struct AvailabilityHandlerTest : Test
{
    AvailabilityHandlerTest()
    {
        SLIST_INIT(&application.cbkListAvail);
    }

    SERVICE_APPLICATION application;
};

LOCAL void availabilityFuncOne(SERVICE_APPLICATION*, SERVICE, INSTANCE, BOOL)
{ }
LOCAL void availabilityFuncTwo(SERVICE_APPLICATION*, SERVICE, INSTANCE, BOOL)
{ }

TEST_F(AvailabilityHandlerTest, shouldRegisterHandler)
{
    servAppRegAvailHnd(&application, service, instance, availabilityFuncOne);

    auto head = SLIST_FIRST(&application.cbkListAvail);
    EXPECT_EQ(service, head->info.serv);
    EXPECT_EQ(instance, head->info.inst);
    EXPECT_EQ(availabilityFuncOne, head->info.pCbk);
}

TEST_F(AvailabilityHandlerTest, shouldOverrideAlreadyRegisteredHandlerWithSameIds)
{
    servAppRegAvailHnd(&application, service, instance, availabilityFuncOne);
    servAppRegAvailHnd(&application, service, instance, availabilityFuncTwo);

    auto head = SLIST_FIRST(&application.cbkListAvail);
    EXPECT_EQ(service, head->info.serv);
    EXPECT_EQ(instance, head->info.inst);
    EXPECT_EQ(availabilityFuncTwo, head->info.pCbk);
}

TEST_F(AvailabilityHandlerTest, shouldRegisterAnotherHandlerAtFront)
{
    servAppRegAvailHnd(&application, service, instance, availabilityFuncOne);
    servAppRegAvailHnd(&application, otherService, otherInstance, availabilityFuncTwo);

    auto head = SLIST_FIRST(&application.cbkListAvail);
    EXPECT_EQ(otherService, head->info.serv);
    EXPECT_EQ(otherInstance, head->info.inst);
    EXPECT_EQ(availabilityFuncTwo, head->info.pCbk);

    auto next = SLIST_NEXT(head, node);
    EXPECT_EQ(service, next->info.serv);
    EXPECT_EQ(instance, next->info.inst);
    EXPECT_EQ(availabilityFuncOne, next->info.pCbk);
}

TEST_F(AvailabilityHandlerTest, shouldUnregisterHandler)
{
    servAppRegAvailHnd(&application, service, instance, availabilityFuncOne);
    servAppUnregAvailHnd(&application, service, instance);

    EXPECT_TRUE(SLIST_EMPTY(&application.cbkListAvail));
}

struct MessageHandlerTest : Test
{
    MessageHandlerTest()
    {
        SLIST_INIT(&application.cbkListMsg);
    }

    SERVICE_APPLICATION application;
};

LOCAL void messageFuncOne(SERVICE_APPLICATION*, SOMEIP_MESSAGE*)
{ }
LOCAL void messageFuncTwo(SERVICE_APPLICATION*, SOMEIP_MESSAGE*)
{ }

TEST_F(MessageHandlerTest, shouldRegisterHandler)
{
    servAppRegMsgHnd(&application, service, instance, method, messageFuncOne);

    auto head = SLIST_FIRST(&application.cbkListMsg);
    EXPECT_EQ(service, head->info.serv);
    EXPECT_EQ(instance, head->info.inst);
    EXPECT_EQ(method, head->info.meth);
    EXPECT_EQ(messageFuncOne, head->info.pCbk);
}

TEST_F(MessageHandlerTest, shouldOverrideAlreadyRegisteredHandlerWithSameIds)
{
    servAppRegMsgHnd(&application, service, instance, method, messageFuncOne);
    servAppRegMsgHnd(&application, service, instance, method, messageFuncTwo);

    auto head = SLIST_FIRST(&application.cbkListMsg);
    EXPECT_EQ(service, head->info.serv);
    EXPECT_EQ(instance, head->info.inst);
    EXPECT_EQ(method, head->info.meth);
    EXPECT_EQ(messageFuncTwo, head->info.pCbk);
}

TEST_F(MessageHandlerTest, shouldRegisterAnotherHandlerAtFront)
{
    servAppRegMsgHnd(&application, service, instance, method, messageFuncOne);
    servAppRegMsgHnd(&application, otherService, otherInstance, otherMethod, messageFuncTwo);

    auto head = SLIST_FIRST(&application.cbkListMsg);
    EXPECT_EQ(otherService, head->info.serv);
    EXPECT_EQ(otherInstance, head->info.inst);
    EXPECT_EQ(otherMethod, head->info.meth);
    EXPECT_EQ(messageFuncTwo, head->info.pCbk);

    auto next = SLIST_NEXT(head, node);
    EXPECT_EQ(service, next->info.serv);
    EXPECT_EQ(instance, next->info.inst);
    EXPECT_EQ(method, next->info.meth);
    EXPECT_EQ(messageFuncOne, next->info.pCbk);
}

TEST_F(MessageHandlerTest, shouldUnregisterHandler)
{
    servAppRegMsgHnd(&application, service, instance, method, messageFuncOne);
    servAppUnregMsgHnd(&application, service, instance, method);

    EXPECT_TRUE(SLIST_EMPTY(&application.cbkListMsg));
}

struct SubscriptionHandlerTest : Test
{
    SubscriptionHandlerTest()
    {
        SLIST_INIT(&application.cbkListSub);
    }

    SERVICE_APPLICATION application;
};

LOCAL void subscriptionFuncOne(SERVICE_APPLICATION*, SERVICE, INSTANCE, EVGR, SUBS_STATE)
{ }
LOCAL void subscriptionFuncTwo(SERVICE_APPLICATION*, SERVICE, INSTANCE, EVGR, SUBS_STATE)
{ }

TEST_F(SubscriptionHandlerTest, shouldRegisterHandler)
{
    servAppRegSubHnd(&application, service, instance, eventGroup, subscriptionFuncOne);

    auto head = SLIST_FIRST(&application.cbkListSub);
    EXPECT_EQ(service, head->info.serv);
    EXPECT_EQ(instance, head->info.inst);
    EXPECT_EQ(eventGroup, head->info.evgr);
    EXPECT_EQ(subscriptionFuncOne, head->info.pCbk);
}

TEST_F(SubscriptionHandlerTest, shouldOverrideAlreadyRegisteredHandlerWithSameIds)
{
    servAppRegSubHnd(&application, service, instance, eventGroup, subscriptionFuncOne);
    servAppRegSubHnd(&application, service, instance, eventGroup, subscriptionFuncTwo);

    auto head = SLIST_FIRST(&application.cbkListSub);
    EXPECT_EQ(service, head->info.serv);
    EXPECT_EQ(instance, head->info.inst);
    EXPECT_EQ(eventGroup, head->info.evgr);
    EXPECT_EQ(subscriptionFuncTwo, head->info.pCbk);
}

TEST_F(SubscriptionHandlerTest, shouldRegisterAnotherHandlerAtFront)
{
    servAppRegSubHnd(&application, service, instance, eventGroup, subscriptionFuncOne);
    servAppRegSubHnd(&application, otherService, otherInstance, otherEventGroup, subscriptionFuncTwo);

    auto head = SLIST_FIRST(&application.cbkListSub);
    EXPECT_EQ(otherService, head->info.serv);
    EXPECT_EQ(otherInstance, head->info.inst);
    EXPECT_EQ(otherEventGroup, head->info.evgr);
    EXPECT_EQ(subscriptionFuncTwo, head->info.pCbk);

    auto next = SLIST_NEXT(head, node);
    EXPECT_EQ(service, next->info.serv);
    EXPECT_EQ(instance, next->info.inst);
    EXPECT_EQ(eventGroup, next->info.evgr);
    EXPECT_EQ(subscriptionFuncOne, next->info.pCbk);
}

TEST_F(SubscriptionHandlerTest, shouldUnregisterHandler)
{
    servAppRegSubHnd(&application, service, instance, eventGroup, subscriptionFuncOne);
    servAppUnregSubHnd(&application, service, instance, eventGroup);

    EXPECT_TRUE(SLIST_EMPTY(&application.cbkListSub));
}

struct OfferServiceTest : Test
{
    OfferServiceTest()
    {
        SLIST_INIT(&svc.srvLst);
        application.pSvc = &svc;
    }

    SRVC_NODE buildSrvcNode(SERVICE serv, INSTANCE inst, SERVICE_TYPE type) const
    {
        SRVC_NODE serviceNode{};
        serviceNode.serv = serv;
        serviceNode.inst = inst;
        serviceNode.srvType = type;
        return serviceNode;
    }

    SOMEIP_CONFIGURATION buildConfig(SOMEIP_SERVICE* services, std::uint32_t numberOfServices) const
    {
        SOMEIP_CONFIGURATION config{};
        config.pServices = services;
        config.nrServices = numberOfServices;
        return config;
    }

    SOMEIP_SERVICE buildService(uint32_t service, uint32_t instance) const
    {
        SOMEIP_SERVICE retVal{};
        retVal.service = service;
        retVal.instance = instance;
        return retVal;
    }

    SOMEIP_SERVICE someipService{buildService(service, instance)};
    const SOMEIP_CONFIGURATION cfg{buildConfig(&someipService, 1)};
    const std::uint16_t port{8172};
    SOMEIP_SVC svc{};
    SERVICE_APPLICATION application;
};

TEST_F(OfferServiceTest, shouldFailWhenConfigEmpty)
{
    EXPECT_EQ(ERROR, servAppOfferServ(&application, service, instance, majorVersion, minorVersion));
}

TEST_F(OfferServiceTest, shouldFailWhenServiceOfferedWithUnknownType)
{
    auto serviceNode = buildSrvcNode(service, instance, SRV_UNKNOWN);
    SLIST_INSERT_HEAD(&svc.srvLst, &serviceNode, node);
    EXPECT_EQ(ERROR, servAppOfferServ(&application, service, instance, majorVersion, minorVersion));
}

TEST_F(OfferServiceTest, shouldSucceedWhenServiceAlreadyOffered)
{
    auto serviceNode = buildSrvcNode(service, instance, SRV_OFFER);
    SLIST_INSERT_HEAD(&svc.srvLst, &serviceNode, node);
    EXPECT_EQ(OK, servAppOfferServ(&application, service, instance, majorVersion, minorVersion));
}

TEST_F(OfferServiceTest, shouldSucceedWhenServiceExistsWithFindType)
{
    auto serviceNode = buildSrvcNode(service, instance, SRV_FIND);
    SLIST_INSERT_HEAD(&svc.srvLst, &serviceNode, node);
    EXPECT_EQ(OK, servAppOfferServ(&application, service, instance, majorVersion, minorVersion));
}

TEST_F(OfferServiceTest, shouldFailWhenEpCreationFailedDueToIncompleteTcpConfig)
{
    svc.cfg = cfg;
    someipService.relPort = port;
    EXPECT_EQ(ERROR, servAppOfferServ(&application, service, instance, majorVersion, minorVersion));
}

TEST_F(OfferServiceTest, shouldFailWhenEpCreationFailedDueToIncompleteUdpConfigWithoutUnicast)
{
    svc.cfg = cfg;
    someipService.unrelPort = port;
    EXPECT_EQ(ERROR, servAppOfferServ(&application, service, instance, majorVersion, minorVersion));
}
