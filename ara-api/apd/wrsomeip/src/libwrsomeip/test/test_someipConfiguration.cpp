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

#include <algorithm>
#include <wrsomeip/someipConfiguration.h>
#include "gtest/gtest.h"
#include "gmock/gmock.h"

using namespace ::testing;

namespace
{
constexpr uint16_t serviceOne{382U};
constexpr uint16_t serviceTwo{786U};
constexpr uint16_t instanceOne{4531U};
constexpr uint16_t instanceTwo{1825U};
}  // namespace

struct FindServiceInCfgTest : Test
{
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

    const SOMEIP_SERVICE someipServiceOne{buildService(serviceOne, instanceOne)};
    const SOMEIP_SERVICE someipServiceTwo{buildService(serviceTwo, instanceTwo)};
    std::array<SOMEIP_SERVICE, 2> twoServices{someipServiceOne, someipServiceTwo};
    const SOMEIP_CONFIGURATION emptyConfig{};
    const SOMEIP_CONFIGURATION configWithTwoServices{buildConfig(twoServices.data(), twoServices.size())};
};

TEST_F(FindServiceInCfgTest, shouldReturnNullWhenConfigNonExisting)
{
    EXPECT_EQ(nullptr, someipCfgFindServ(nullptr, serviceOne, instanceOne));
}

TEST_F(FindServiceInCfgTest, shouldReturnNullWhenConfigEmpty)
{
    EXPECT_EQ(nullptr, someipCfgFindServ(&emptyConfig, serviceOne, instanceOne));
}

TEST_F(FindServiceInCfgTest, shouldFindExistingServicesInConfig)
{
    EXPECT_EQ(&twoServices[0], someipCfgFindServ(&configWithTwoServices, serviceOne, instanceOne));
    EXPECT_EQ(&twoServices[1], someipCfgFindServ(&configWithTwoServices, serviceTwo, instanceTwo));
}

TEST_F(FindServiceInCfgTest, shouldReturnNullForNonExistingServicesInConfig)
{
    EXPECT_EQ(nullptr, someipCfgFindServ(&configWithTwoServices, serviceOne, instanceTwo));
    EXPECT_EQ(nullptr, someipCfgFindServ(&configWithTwoServices, serviceTwo, instanceOne));
}

struct FindClientInCfgTest : Test
{
    SOMEIP_CONFIGURATION buildConfig(SOMEIP_CLIENT* clients, std::uint32_t numberOfClients) const
    {
        SOMEIP_CONFIGURATION config{};
        config.pClients = clients;
        config.nrClients = numberOfClients;
        return config;
    }

    SOMEIP_CLIENT buildClient(uint32_t service, uint32_t instance) const
    {
        SOMEIP_CLIENT retVal{};
        retVal.service = service;
        retVal.instance = instance;
        return retVal;
    }

    const SOMEIP_CLIENT someipClientOne{buildClient(serviceOne, instanceOne)};
    const SOMEIP_CLIENT someipClientTwo{buildClient(serviceTwo, instanceTwo)};
    std::array<SOMEIP_CLIENT, 2> twoClients{someipClientOne, someipClientTwo};
    const SOMEIP_CONFIGURATION emptyConfig{};
    const SOMEIP_CONFIGURATION configWithTwoClients{buildConfig(twoClients.data(), twoClients.size())};
};

TEST_F(FindClientInCfgTest, shouldReturnNullWhenConfigNonExisting)
{
    EXPECT_EQ(nullptr, someipCfgFindClient(nullptr, serviceOne, instanceOne));
}

TEST_F(FindClientInCfgTest, shouldReturnNullWhenConfigEmpty)
{
    EXPECT_EQ(nullptr, someipCfgFindClient(&emptyConfig, serviceOne, instanceOne));
}

TEST_F(FindClientInCfgTest, shouldFindExistingServicesInConfig)
{
    EXPECT_EQ(&twoClients[0], someipCfgFindClient(&configWithTwoClients, serviceOne, instanceOne));
    EXPECT_EQ(&twoClients[1], someipCfgFindClient(&configWithTwoClients, serviceTwo, instanceTwo));
}

TEST_F(FindClientInCfgTest, shouldReturnNullForNonExistingServicesInConfig)
{
    EXPECT_EQ(nullptr, someipCfgFindClient(&configWithTwoClients, serviceOne, instanceTwo));
    EXPECT_EQ(nullptr, someipCfgFindClient(&configWithTwoClients, serviceTwo, instanceOne));
}

struct DefaultCfgTest : Test
{
    SOMEIP_CONFIGURATION config{};
};

TEST_F(DefaultCfgTest, shouldLoadDefaultConfigWhenFilePathNull)
{
    EXPECT_EQ(ERROR, someipLoadConfiguration(&config, nullptr));

    EXPECT_STREQ(SOMEIP_CFG_DEF_UCAST_ADDR, config.pUnicast);
    EXPECT_EQ(SOMEIP_CFG_DEF_LOG_LEVEL, config.logLevel);
    EXPECT_EQ(SOMEIP_CFG_DEF_LOG_FILE, config.logFileEn);
    EXPECT_STREQ(SOMEIP_CFG_DEF_LOG_PATH, config.pLogFilePath);
    EXPECT_EQ(SOMEIP_CFG_DEF_LOG_DLT, config.logDlt);

    EXPECT_EQ(SOMEIP_SD_DEFAULT_ENABLED, config.sdEn);
    EXPECT_STREQ(SOMEIP_SD_DEFAULT_MULTICAST, config.pSdMcast);
    EXPECT_EQ(SOMEIP_SD_DEFAULT_PORT, config.sdPort);
    EXPECT_EQ(SOMEIP_SD_DEFAULT_PROTOCOL, config.sdProt);
    EXPECT_EQ(SOMEIP_SD_DEFAULT_INITIAL_DELAY_MIN, config.sdInitDelayMin);
    EXPECT_EQ(SOMEIP_SD_DEFAULT_INITIAL_DELAY_MAX, config.sdInitDelayMax);
    EXPECT_EQ(SOMEIP_SD_DEFAULT_REPETITIONS_BASE_DELAY, config.sdRepBaseDelay);
    EXPECT_EQ(SOMEIP_SD_DEFAULT_REPETITIONS_MAX, config.sdRepMax);
    EXPECT_EQ(SOMEIP_SD_DEFAULT_TTL, config.sdTtl);
    EXPECT_EQ(SOMEIP_SD_DEFAULT_CYCLIC_OFFER_DELAY, config.sdCycOffDelay);
    EXPECT_EQ(SOMEIP_SD_DEFAULT_REQUEST_RESPONSE_DELAY, config.sdReqResDelay);
    EXPECT_EQ(SOMEIP_SD_DEFAULT_OFFER_DEBOUNCE_TIME, config.sdOffDebTime);
    EXPECT_EQ(SOMEIP_SD_DEFAULT_FIND_DEBOUNCE_TIME, config.sdFindDebTime);

    EXPECT_EQ(0U, config.nrApps);
    EXPECT_EQ(0U, config.nrClients);
    EXPECT_EQ(0U, config.nrServices);
    EXPECT_EQ(0U, config.nrSecPol);

    EXPECT_EQ(nullptr, config.pApplications);
    EXPECT_EQ(nullptr, config.pClients);
    EXPECT_EQ(nullptr, config.pServices);
    EXPECT_EQ(nullptr, config.pSecPol);
}

struct CfgFromFileTest : Test
{
    SOMEIP_APPLICATION buildSomeipApp(const char* name, uint16_t id) const
    {
        return {name, id};
    }

    SOMEIP_CLIENT buildSomeipClient(size_t numberOfReliablePorts,
        size_t numberOfUnreliablePorts,
        uint32_t service,
        uint32_t instance,
        SOMEIP_PORT* reliablePorts,
        SOMEIP_PORT* unreliablePorts) const
    {
        return {numberOfReliablePorts, numberOfUnreliablePorts, service, instance, reliablePorts, unreliablePorts};
    }

    SOMEIP_EVENT buildSomeipEvent(EVENT event, BOOL isField, BOOL isReliable, uint32_t updateCycle) const
    {
        return {event, isField, isReliable, updateCycle};
    }

    SOMEIP_EVENTGROUP buildSomeipEventGroup(size_t numberOfEvents,
        uint32_t eventGroupId,
        SOMEIP_EVENT* events,
        BOOL isMulticast,
        const char* multicastAddr,
        uint16_t multicastPort) const
    {
        return {numberOfEvents, eventGroupId, events, isMulticast, multicastAddr, multicastPort};
    }

    SOMEIP_SERVICE buildSomeipService(size_t numberOfEvents,
        size_t numberOfEventGroups,
        uint32_t service,
        uint32_t instance,
        const char* pUnicast,
        uint16_t reliablePort,
        BOOL relMagCook,
        uint16_t unreliablePort,
        const char* multicastAddr,
        uint16_t multicastPort,
        SOMEIP_EVENT* events,
        SOMEIP_EVENTGROUP* eventGroups,
        const char* otherService) const
    {
        return {numberOfEvents,
            numberOfEventGroups,
            service,
            instance,
            pUnicast,
            reliablePort,
            relMagCook,
            unreliablePort,
            multicastAddr,
            multicastPort,
            events,
            eventGroups,
            otherService};
    }

    void verifyLogging() const
    {
        EXPECT_EQ(SOMEIP_DEBUG, config.logLevel);
        EXPECT_TRUE(config.logConsole);
        EXPECT_TRUE(config.logFileEn);
        EXPECT_STREQ("/tmp/wrsomeip/var/log/wrsomeip.log", config.pLogFilePath);
        EXPECT_TRUE(config.logDlt);
    }

    void verifyApplications() const
    {
        EXPECT_EQ(4U, config.nrApps);
        EXPECT_EQ(buildSomeipApp("client", 0x1277), config.pApplications[0]);
        EXPECT_EQ(buildSomeipApp("server", 0x1343), config.pApplications[1]);
        EXPECT_EQ(buildSomeipApp("NotifyDemo", 0x5670), config.pApplications[2]);
        EXPECT_EQ(buildSomeipApp("SubscribeDemo", 0x5671), config.pApplications[3]);
    }

    void verifyClients() const
    {
        EXPECT_EQ(2U, config.nrClients);
        SOMEIP_PORT unreliablePorts[]{{40000}, {40002}};
        SOMEIP_PORT reliablePorts[]{{50000}, {50002}};
        EXPECT_EQ(buildSomeipClient(0U, 2U, 0x1234, 0x5678, nullptr, &unreliablePorts[0]), config.pClients[0]);
        EXPECT_EQ(buildSomeipClient(2U, 0U, 0x1234, 0x5679, &reliablePorts[0], nullptr), config.pClients[1]);
    }

    void verifyServices()
    {
        EXPECT_EQ(5U, config.nrServices);
        EXPECT_EQ(
            buildSomeipService(
                0U, 0U, 0xFFFE, 0x0001, nullptr, 0U, FALSE, 31000U, nullptr, 0U, nullptr, nullptr, "internaldiag"),
            config.pServices[0]);

        std::array<SOMEIP_EVENT, 3> events{buildSomeipEvent(0x8777, true, false, 2000U),
            buildSomeipEvent(0x8778, false, true, 0U),
            buildSomeipEvent(0x8779, true, false, 128U)};

        std::array<SOMEIP_EVENT, 2> eventsInGroupOne{
            buildSomeipEvent(0x8777, false, false, 0U), buildSomeipEvent(0x8778, false, false, 0U)};
        std::array<SOMEIP_EVENT, 2> eventsInGroupTwo{
            buildSomeipEvent(0x8778, false, false, 0U), buildSomeipEvent(0x8779, false, false, 0U)};
        std::array<SOMEIP_EVENT, 2> eventsInGroupThree{
            buildSomeipEvent(0x8777, false, false, 0U), buildSomeipEvent(0x8779, false, false, 0U)};
        std::array<SOMEIP_EVENTGROUP, 3> eventGroups{
            buildSomeipEventGroup(2U, 0x4455, eventsInGroupOne.data(), false, nullptr, 0U),
            buildSomeipEventGroup(2U, 0x4465, eventsInGroupTwo.data(), true, "224.225.226.233", 32344U),
            buildSomeipEventGroup(2U, 0x4555, eventsInGroupThree.data(), false, nullptr, 0U)};

        EXPECT_EQ(buildSomeipService(3U,
                      3U,
                      0x1234,
                      0x5678,
                      nullptr,
                      0U,
                      FALSE,
                      30509U,
                      nullptr,
                      0U,
                      events.data(),
                      eventGroups.data(),
                      nullptr),
            config.pServices[1]);

        EXPECT_EQ(buildSomeipService(
                      0U, 0U, 0x1234, 0x5679, nullptr, 30510U, TRUE, 0U, nullptr, 0U, nullptr, nullptr, nullptr),
            config.pServices[2]);
        EXPECT_EQ(buildSomeipService(
                      0U, 0U, 0x1235, 0x5678, nullptr, 30506U, FALSE, 0U, nullptr, 0U, nullptr, nullptr, nullptr),
            config.pServices[3]);
        EXPECT_EQ(buildSomeipService(0U,
                      0U,
                      0x1235,
                      0x5679,
                      nullptr,
                      0U,
                      FALSE,
                      30507U,
                      "223.98.100.101",
                      45190U,
                      nullptr,
                      nullptr,
                      nullptr),
            config.pServices[4]);
    }

    void verifySecurityEmpty() const
    {
        EXPECT_EQ(0U, config.nrSecPol);
        EXPECT_EQ(nullptr, config.pSecPol);
    }

    void verifyServiceDiscovery() const
    {
        EXPECT_TRUE(config.sdEn);
        EXPECT_STREQ("224.244.224.245", config.pSdMcast);
        EXPECT_EQ(30490U, config.sdPort);
        EXPECT_EQ(SOMEIP_UDP, config.sdProt);
        EXPECT_EQ(10U, config.sdInitDelayMin);
        EXPECT_EQ(100U, config.sdInitDelayMax);
        EXPECT_EQ(200U, config.sdRepBaseDelay);
        EXPECT_EQ(3U, config.sdRepMax);
        EXPECT_EQ(3U, config.sdTtl);
        EXPECT_EQ(2000U, config.sdCycOffDelay);
        EXPECT_EQ(1500U, config.sdReqResDelay);
        EXPECT_EQ(SOMEIP_SD_DEFAULT_OFFER_DEBOUNCE_TIME, config.sdOffDebTime);
        EXPECT_EQ(SOMEIP_SD_DEFAULT_FIND_DEBOUNCE_TIME, config.sdFindDebTime);
    }

    SOMEIP_CONFIGURATION config{};
    const std::string path{"/tmp/wrsomeip/bintest/wrsomeip_unittest.json"};
};

template <typename T>
LOCAL bool compareArrays(const T* lhs, const T* rhs, size_t len)
{
    if (!lhs and !rhs) {
        return true;
    }
    if ((!lhs and rhs) or (lhs and !rhs)) {
        return false;
    }
    return std::equal(lhs, lhs + len, rhs);
}

LOCAL bool compareCStrings(const char* lhs, const char* rhs)
{
    if (!lhs and !rhs) {
        return true;
    }
    if ((!lhs and rhs) or (lhs and !rhs)) {
        return false;
    }
    return std::string(lhs) == std::string(rhs);
}

LOCAL bool operator==(const SOMEIP_APPLICATION& lhs, const SOMEIP_APPLICATION& rhs)
{
    return std::string(lhs.pName) == std::string(rhs.pName) and lhs.id == rhs.id;
}

LOCAL bool operator==(const SOMEIP_PORT& lhs, const SOMEIP_PORT& rhs)
{
    return lhs.port == rhs.port;
}

LOCAL bool operator==(const SOMEIP_EVENT& lhs, const SOMEIP_EVENT& rhs)
{
    return lhs.event == rhs.event and lhs.isField == rhs.isField and lhs.isReliable == rhs.isReliable
        and lhs.updateCycle == rhs.updateCycle;
}

LOCAL bool operator==(const SOMEIP_EVENTGROUP& lhs, const SOMEIP_EVENTGROUP& rhs)
{
    return lhs.nrEvents == rhs.nrEvents and lhs.evgr == rhs.evgr
        and compareArrays(lhs.pEvents, rhs.pEvents, lhs.nrEvents) and lhs.isMcast == rhs.isMcast
        and compareCStrings(lhs.pMcastAddr, rhs.pMcastAddr) and lhs.mcastPort == rhs.mcastPort;
}

LOCAL bool operator==(const SOMEIP_CLIENT& lhs, const SOMEIP_CLIENT& rhs)
{
    return lhs.nrReliable == rhs.nrReliable and lhs.nrUnreliable == rhs.nrUnreliable and lhs.service == rhs.service
        and lhs.instance == rhs.instance and compareArrays(lhs.pReliable, rhs.pReliable, lhs.nrReliable)
        and compareArrays(lhs.pUnreliable, rhs.pUnreliable, lhs.nrUnreliable);
}

LOCAL bool operator==(const SOMEIP_SERVICE& lhs, const SOMEIP_SERVICE& rhs)
{
    return lhs.nrEvents == rhs.nrEvents and lhs.nrEvgr == rhs.nrEvgr and lhs.service == rhs.service
        and lhs.instance == rhs.instance and compareCStrings(lhs.pUnicast, rhs.pUnicast) and lhs.relPort == rhs.relPort
        and lhs.relMagCook == rhs.relMagCook and lhs.unrelPort == rhs.unrelPort
        and compareCStrings(lhs.pMcastAddr, rhs.pMcastAddr) and lhs.mcastPort == rhs.mcastPort
        and compareArrays(lhs.pEvents, rhs.pEvents, lhs.nrEvents) and compareArrays(lhs.pEvgr, rhs.pEvgr, lhs.nrEvgr)
        and compareCStrings(lhs.pOtherServ, rhs.pOtherServ);
}

TEST_F(CfgFromFileTest, shouldLoadConfigFromFile)
{
    EXPECT_EQ(OK, someipLoadConfiguration(&config, path.c_str()));

    EXPECT_STREQ("127.0.0.1", config.pUnicast);
    EXPECT_EQ(nullptr, config.pNetmask);
    EXPECT_STREQ("not-used AR-100896", config.pRouting);

    verifyLogging();

    EXPECT_FALSE(config.tracEn);

    verifyApplications();
    verifyClients();
    verifyServices();
    verifySecurityEmpty();
    verifyServiceDiscovery();
}
