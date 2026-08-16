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

#include "jansson.h"
#include <arpa/inet.h>
#include <wrsomeip/someipTypes.h>
#include <wrsomeip/someipConfiguration.h>
#include <wrsomeip/someipLogger.h>
#include <wrsomeip/someipUtil.h>
#include <string.h>
#include <netdb.h>
#include "ara/com/e2e/profile_wrap.h"

/* forward declarations */

LOCAL BOOL someipGetBooleanValue(const struct json_t* pJsonObj);
LOCAL SOMEIP_LOGGING_LEVEL someipGetLoggingLevel(const struct json_t* pJsonObj);
LOCAL SOMEIP_PROTOCOL someipGetSDProtocol(const struct json_t* pJsonObj);
LOCAL uint32_t someipGetValue(const struct json_t* pJsonObj);

LOCAL void someipDefaultConfig(SOMEIP_CONFIGURATION* pSomeipCfg);
LOCAL void someipDefaultConfigSd(SOMEIP_CONFIGURATION* pSomeipCfg);
LOCAL STATUS someipLoadUnicastAddress(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot);
LOCAL STATUS someipLoadNetmask(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot);
LOCAL STATUS someipLoadLogging(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot);
LOCAL STATUS someipLoadTracing(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot);
LOCAL STATUS someipLoadApplications(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot);
LOCAL STATUS someipLoadClients(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot);
LOCAL STATUS someipLoadServices(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot);
LOCAL STATUS someipLoadSecurity(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot);
LOCAL STATUS someipLoadRouting(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot);
LOCAL STATUS someipLoadServiceDiscovery(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot);
LOCAL STATUS someipLoadE2E(SOMEIP_CONFIGURATION* pSomeipCfg, const json_t* pJsonRoot);

/*******************************************************************************
 *
 * someipDefaultConfig - loads a default configuration
 *
 * This routine loads a default configuration.
 *
 * RETURNS: N/A
 */

LOCAL void someipDefaultConfig(SOMEIP_CONFIGURATION* pSomeipCfg)
{
    SOMEIP_LOG(SOMEIP_LOG_WARN, "Load default SOME/IP configuration");

    pSomeipCfg->pUnicast = SOMEIP_CFG_DEF_UCAST_ADDR;
    SOMEIP_LOG(SOMEIP_LOG_WARN, "- unicast [%s]", SOMEIP_CFG_DEF_UCAST_ADDR);

    pSomeipCfg->logLevel = SOMEIP_CFG_DEF_LOG_LEVEL;
    pSomeipCfg->logFileEn = SOMEIP_CFG_DEF_LOG_FILE;
    pSomeipCfg->pLogFilePath = SOMEIP_CFG_DEF_LOG_PATH;
    pSomeipCfg->logDlt = SOMEIP_CFG_DEF_LOG_DLT;

    someipDefaultConfigSd(pSomeipCfg);

    return;
}

/*******************************************************************************
 *
 * someipDefaultConfigSd - loads a default service discovery configuration
 *
 * This routine loads a default configuration for service discovery.
 *
 * RETURNS: N/A
 */

LOCAL void someipDefaultConfigSd(SOMEIP_CONFIGURATION* pSomeipCfg)
{
    SOMEIP_LOG(SOMEIP_LOG_WARN, "SOME/IP Service Discovery default configuration");
    SOMEIP_LOG(SOMEIP_LOG_WARN, "- enable [%d]", SOMEIP_SD_DEFAULT_ENABLED);
    pSomeipCfg->sdEn = SOMEIP_SD_DEFAULT_ENABLED;

    SOMEIP_LOG(SOMEIP_LOG_WARN, "- multicast [%s]", SOMEIP_SD_DEFAULT_MULTICAST);
    pSomeipCfg->pSdMcast = SOMEIP_SD_DEFAULT_MULTICAST;

    SOMEIP_LOG(SOMEIP_LOG_WARN, "- port [%d]", SOMEIP_SD_DEFAULT_PORT);
    pSomeipCfg->sdPort = SOMEIP_SD_DEFAULT_PORT;

    SOMEIP_LOG(SOMEIP_LOG_WARN, "- protocol [%s]", SOMEIP_SD_DEFAULT_PROTOCOL == SOMEIP_UDP ? "UDP" : "TCP");
    pSomeipCfg->sdProt = SOMEIP_SD_DEFAULT_PROTOCOL;

    SOMEIP_LOG(SOMEIP_LOG_WARN, "- initial_delay_min [%d]", SOMEIP_SD_DEFAULT_INITIAL_DELAY_MIN);
    pSomeipCfg->sdInitDelayMin = SOMEIP_SD_DEFAULT_INITIAL_DELAY_MIN;

    SOMEIP_LOG(SOMEIP_LOG_WARN, "- initial_delay_max [%d]", SOMEIP_SD_DEFAULT_INITIAL_DELAY_MAX);
    pSomeipCfg->sdInitDelayMax = SOMEIP_SD_DEFAULT_INITIAL_DELAY_MAX;

    SOMEIP_LOG(SOMEIP_LOG_WARN, "- repetitions_base_delay [%d]", SOMEIP_SD_DEFAULT_REPETITIONS_BASE_DELAY);
    pSomeipCfg->sdRepBaseDelay = SOMEIP_SD_DEFAULT_REPETITIONS_BASE_DELAY;

    SOMEIP_LOG(SOMEIP_LOG_WARN, "- repetitions_max [%d]", SOMEIP_SD_DEFAULT_REPETITIONS_MAX);
    pSomeipCfg->sdRepMax = SOMEIP_SD_DEFAULT_REPETITIONS_MAX;

    SOMEIP_LOG(SOMEIP_LOG_WARN, "- ttl [%d]", SOMEIP_SD_DEFAULT_TTL);
    pSomeipCfg->sdTtl = SOMEIP_SD_DEFAULT_TTL;

    SOMEIP_LOG(SOMEIP_LOG_WARN, "- cyclic_offer_delay [%d]", SOMEIP_SD_DEFAULT_CYCLIC_OFFER_DELAY);
    pSomeipCfg->sdCycOffDelay = SOMEIP_SD_DEFAULT_CYCLIC_OFFER_DELAY;

    SOMEIP_LOG(SOMEIP_LOG_WARN, "- request_response_delay [%d]", SOMEIP_SD_DEFAULT_REQUEST_RESPONSE_DELAY);
    pSomeipCfg->sdReqResDelay = SOMEIP_SD_DEFAULT_REQUEST_RESPONSE_DELAY;

    SOMEIP_LOG(SOMEIP_LOG_WARN, "- offer debounce time [%d]", SOMEIP_SD_DEFAULT_OFFER_DEBOUNCE_TIME);
    pSomeipCfg->sdOffDebTime = SOMEIP_SD_DEFAULT_OFFER_DEBOUNCE_TIME;

    SOMEIP_LOG(SOMEIP_LOG_WARN, "- find debounce time [%d]", SOMEIP_SD_DEFAULT_FIND_DEBOUNCE_TIME);
    pSomeipCfg->sdFindDebTime = SOMEIP_SD_DEFAULT_FIND_DEBOUNCE_TIME;

    return;
}

/*******************************************************************************
 *
 * someipGetBooleanValue - returns boolean value from json configuration
 *
 * This routine returns a boolean value based on the json configuration string.
 *
 * RETURNS: BOOL
 *  - (TRUE) - if the string value is "true"
 *  - (FALSE) - if the string value is anything but "true"
 */

LOCAL BOOL someipGetBooleanValue(const struct json_t* pJsonObj)
{
    const char* pBoolVal = json_string_value(pJsonObj);
    if (0 == strncmp(pBoolVal, "true", strlen(pBoolVal) > 4 ? 4 : strlen(pBoolVal))) {
        return TRUE;
    } else {
        return FALSE;
    }
}

/*******************************************************************************
 *
 * someipGetLoggingLevel - returns the logging level
 *
 * This routine returns the logging level based on the json parameter.
 *
 * RETURNS: SOMEIP_LOGGING_LEVEL
 *  - (SOMEIP_TRACE)   - if the string is "trace" or by default
 *  - (SOMEIP_TRACE)   - if the string is "trace"
 *  - (SOMEIP_DEBUG)   - if the string is "debug"
 *  - (SOMEIP_INFO)    - if the string is "info"
 *  - (SOMEIP_WARNING) - if the string is "warning"
 *  - (SOMEIP_ERROR)   - if the string is "error"
 *  - (SOMEIP_FATAL)   - if the string is "fatal"
 */

LOCAL SOMEIP_LOGGING_LEVEL someipGetLoggingLevel(const struct json_t* pJsonObj)
{
    const char* pLogLevel = json_string_value(pJsonObj);

    if (0 == strncmp(pLogLevel, "trace", strlen(pLogLevel) > 5 ? 5 : strlen(pLogLevel))) {
        return SOMEIP_TRACE;
    } else if (0 == strncmp(pLogLevel, "debug", strlen(pLogLevel) > 5 ? 5 : strlen(pLogLevel))) {
        return SOMEIP_DEBUG;
    } else if (0 == strncmp(pLogLevel, "info", strlen(pLogLevel) > 4 ? 4 : strlen(pLogLevel))) {
        return SOMEIP_INFO;
    } else if (0 == strncmp(pLogLevel, "warning", strlen(pLogLevel) > 7 ? 7 : strlen(pLogLevel))) {
        return SOMEIP_WARNING;
    } else if (0 == strncmp(pLogLevel, "error", strlen(pLogLevel) > 5 ? 5 : strlen(pLogLevel))) {
        return SOMEIP_ERROR;
    } else if (0 == strncmp(pLogLevel, "fatal", strlen(pLogLevel) > 5 ? 5 : strlen(pLogLevel))) {
        return SOMEIP_FATAL;
    } else {
        return SOMEIP_TRACE;
    }
}

/*******************************************************************************
 *
 * someipGetSDProtocol - returns the service discovery protocol
 *
 * This routine returns the service discovery protocol based on the json
 * parameter.
 *
 * RETURNS: SOMEIP_PROTOCOL
 *  - (SOMEIP_UDP) - if string is "udp" or by default
 *  - (SOMEIP_TCP) - if string is "tcp"
 */

LOCAL SOMEIP_PROTOCOL someipGetSDProtocol(const struct json_t* pJsonObj)
{
    const char* pSDProtocol = json_string_value(pJsonObj);

    if (0 == strncmp(pSDProtocol, "udp", strlen(pSDProtocol) > 3 ? 3 : strlen(pSDProtocol))) {
        return SOMEIP_UDP;
    } else if (0 == strncmp(pSDProtocol, "tcp", strlen(pSDProtocol) > 3 ? 3 : strlen(pSDProtocol))) {
        return SOMEIP_TCP;
    } else {
        return SOMEIP_UDP;
    }
}

/*******************************************************************************
 *
 * someipGetValue - returns the value
 *
 * This routine converts the string parameter from the json into a value.
 *
 * RETURNS: coverted uint32_t value
 */

LOCAL uint32_t someipGetValue(const struct json_t* pJsonObj)
{
    return (uint32_t)strtol(json_string_value(pJsonObj), NULL, 0);
}

/*******************************************************************************
 *
 * someipLoadUnicastAddress - loads the unicast address
 *
 * This routine loads the unicast address from the json parameter into the
 * configuration.
 *
 * RETURNS: STATUS
 *  - (ERROR) - can not parse the unicast address
 *  - (OK) - operation succeeded
 */

LOCAL STATUS someipLoadUnicastAddress(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot)
{
    json_t* pUnicast;

    pUnicast = json_object_get(pJsonRoot, "unicast");
    if (json_is_string(pUnicast)) {

        pSomeipCfg->pUnicast = strdup(json_string_value(pUnicast));
        if (pSomeipCfg->pUnicast == NULL) {
            return ERROR;
        }

        if (OK != someipGetAddrInfo(pSomeipCfg->pUnicast, 0, 0, &pSomeipCfg->uniAddr)) {
            return ERROR;
        }
    } else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse unicast address !");
        return ERROR;
    }

    return OK;
}

/*******************************************************************************
 *
 * someipLoadNetmask - loads the netmask
 *
 * This routine loads the netmask from the json parameter into the configuration.
 * This parameter is optional.
 * RETURNS: STATUS
 *  - (OK) - operation succeeded
 */

LOCAL STATUS someipLoadNetmask(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot)
{
    json_t* pNetmask;

    pNetmask = json_object_get(pJsonRoot, "netmask");
    if (json_is_string(pNetmask)) {
        pSomeipCfg->pNetmask = strdup(json_string_value(pNetmask));
        if (pSomeipCfg->pNetmask == NULL) {
            return ERROR;
        }
    } else {
        pSomeipCfg->pNetmask = NULL;
    }

    return OK;
}

/*******************************************************************************
 *
 * someipLoadLogging - loads the logging structure
 *
 * This routine loads the logging structure from the json parameter into the
 * configuration.
 *
 * RETURNS: STATUS
 *  - (ERROR) - can not parse one of the following:
 *            - level
 *            - console
 *            - file_enable
 *            - file_path
 *            - dlt
 *  - (OK) - operation succeeded
 */

LOCAL STATUS someipLoadLogging(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot)
{
    json_t* pLogging;
    json_t* pLevel;
    json_t* pConsole;
    json_t* pFile;
    json_t* pEnable;
    json_t* pPath;
    json_t* pDlt;

    pLogging = json_object_get(pJsonRoot, "logging");
    if (json_is_object(pLogging)) {
        pLevel = json_object_get(pLogging, "level");
        if (json_is_string(pLevel)) {
            pSomeipCfg->logLevel = someipGetLoggingLevel(pLevel);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log level !");
            return ERROR;
        }

        pConsole = json_object_get(pLogging, "console");
        if (json_is_string(pConsole)) {
            pSomeipCfg->logConsole = someipGetBooleanValue(pConsole);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log console !");
            return ERROR;
        }

        pFile = json_object_get(pLogging, "file");
        if (json_is_object(pFile)) {
            pEnable = json_object_get(pFile, "enable");
            if (json_is_string(pEnable)) {
                pSomeipCfg->logFileEn = someipGetBooleanValue(pEnable);
            } else {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log file enable !");
                return ERROR;
            }

            pPath = json_object_get(pFile, "path");
            if (json_is_string(pPath)) {
                pSomeipCfg->pLogFilePath = strdup(json_string_value(pPath));
                if (pSomeipCfg->pLogFilePath == NULL) {
                    return ERROR;
                }
            } else {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log file path !");
                return ERROR;
            }
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log file structure !");
            return ERROR;
        }

        pDlt = json_object_get(pLogging, "dlt");
        if (json_is_string(pDlt)) {
            pSomeipCfg->logDlt = someipGetBooleanValue(pDlt);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log dlt !");
            return ERROR;
        }
    } else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log structure !");
        return ERROR;
    }

    return OK;
}

/*******************************************************************************
 *
 * someipLoadTracing - loads the tracing option
 *
 * This routine loads the tracing option from the json parameter into the
 * configuration.
 * This parameter is optional.
 * RETURNS: STATUS
 *  - (OK) - operation succeeded
 */

LOCAL STATUS someipLoadTracing(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot)
{
    json_t* pTracing;

    pTracing = json_object_get(pJsonRoot, "tracing");
    if (json_is_string(pTracing)) {
        pSomeipCfg->tracEn = someipGetBooleanValue(pTracing);
    } else {
        pSomeipCfg->tracEn = FALSE;
    }

    return OK;
}

/*******************************************************************************
 *
 * someipLoadApplications - loads the applications structure
 *
 * This routine loads the applications structure from the json parameter into the
 * configuration.
 *
 * RETURNS: STATUS
 *  - (ERROR) - can not parse one of the following:
 *            - name
 *            - id
 *  - (OK) - operation succeeded
 */

LOCAL STATUS someipLoadApplications(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot)
{
    json_t* pApplications;
    json_t* pName;
    json_t* id;

    pSomeipCfg->nrApps = 0;

    pApplications = json_object_get(pJsonRoot, "applications");
    if (json_is_array(pApplications)) {
        size_t i;

        pSomeipCfg->nrApps = json_array_size(pApplications);
        pSomeipCfg->pApplications = calloc(pSomeipCfg->nrApps, sizeof(SOMEIP_APPLICATION));

        if (pSomeipCfg->pApplications == NULL) {
            return ERROR;
        }

        for (i = 0; i < pSomeipCfg->nrApps; i++) {
            pName = json_object_get(json_array_get(pApplications, i), "name");
            if (json_is_string(pName)) {
                pSomeipCfg->pApplications[i].pName = strdup(json_string_value(pName));
                if (pSomeipCfg->pApplications[i].pName == NULL) {
                    return ERROR;
                }
            } else {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse applications name !");
                return ERROR;
            }

            id = json_object_get(json_array_get(pApplications, i), "id");
            if (json_is_string(id)) {
                pSomeipCfg->pApplications[i].id = (uint16_t)someipGetValue(id);
            } else {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse applications id !");
                return ERROR;
            }
        }
    } else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse applications structure !");
        return ERROR;
    }

    return OK;
}

/*******************************************************************************
 *
 * someipLoadClients - loads the clients structure
 *
 * This routine loads the clients structure from the json parameter into the
 * configuration.
 * This parameter is optional
 *
 * RETURNS: STATUS
 *  - (ERROR) - can not parse one of the following:
 *            - service
 *            - instance
 *            - reliable port
 *            - unreliable port
 *  - (OK) - operation succeeded
 */

LOCAL STATUS someipLoadClients(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot)
{
    json_t* pClients;
    json_t* pService;
    json_t* pInstance;
    json_t* pReliable;
    json_t* pUnreliable;
    json_t* pPort;
    size_t i;
    size_t j;

    pSomeipCfg->nrClients = 0;

    pClients = json_object_get(pJsonRoot, "clients");
    if (json_is_array(pClients)) {
        pSomeipCfg->nrClients = json_array_size(pClients);
        pSomeipCfg->pClients = calloc(pSomeipCfg->nrClients, sizeof(SOMEIP_CLIENT));

        if (pSomeipCfg->pClients == NULL) {
            return ERROR;
        }

        for (i = 0; i < pSomeipCfg->nrClients; i++) {
            pService = json_object_get(json_array_get(pClients, i), "service");
            if (json_is_string(pService)) {
                pSomeipCfg->pClients[i].service = someipGetValue(pService);
            } else {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse client service !");
                return ERROR;
            }

            pInstance = json_object_get(json_array_get(pClients, i), "instance");
            if (json_is_string(pInstance)) {
                pSomeipCfg->pClients[i].instance = someipGetValue(pInstance);
            } else {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse client instance !");
                return ERROR;
            }

            pSomeipCfg->pClients[i].nrReliable = 0;
            pSomeipCfg->pClients[i].nrUnreliable = 0;

            pReliable = json_object_get(json_array_get(pClients, i), "reliable");
            pUnreliable = json_object_get(json_array_get(pClients, i), "unreliable");
            if (json_is_array(pReliable)) {
                pSomeipCfg->pClients[i].nrReliable = json_array_size(pReliable);
                pSomeipCfg->pClients[i].pReliable = calloc(pSomeipCfg->pClients[i].nrReliable, sizeof(SOMEIP_PORT));

                if (pSomeipCfg->pClients[i].pReliable == NULL) {
                    return ERROR;
                }

                for (j = 0; j < pSomeipCfg->pClients[i].nrReliable; j++) {
                    pPort = json_array_get(pReliable, j);
                    if (json_is_string(pPort)) {
                        pSomeipCfg->pClients[i].pReliable[j].port = (uint16_t)someipGetValue(pPort);
                    } else {
                        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse client reliable port !");
                        return ERROR;
                    }
                }
            } else if (json_is_array(pUnreliable)) {
                pSomeipCfg->pClients[i].nrUnreliable = json_array_size(pUnreliable);
                pSomeipCfg->pClients[i].pUnreliable = calloc(pSomeipCfg->pClients[i].nrUnreliable, sizeof(SOMEIP_PORT));
                if (pSomeipCfg->pClients[i].pUnreliable == NULL) {
                    return ERROR;
                }

                for (j = 0; j < pSomeipCfg->pClients[i].nrUnreliable; j++) {
                    pPort = json_array_get(pUnreliable, j);
                    if (json_is_string(pPort)) {
                        pSomeipCfg->pClients[i].pUnreliable[j].port = (uint16_t)someipGetValue(pPort);
                    } else {
                        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse client unreliable port !");
                        return ERROR;
                    }
                }
            } else {
                SOMEIP_LOG(SOMEIP_LOG_ERROR,
                    "Failed to parse client reliable/unreliable "
                    "structure !");
                return ERROR;
            }
        }
    } else {
        pSomeipCfg->pClients = NULL;
    }

    return OK;
}

/*******************************************************************************
 *
 * someipLoadServices - loads the services structure
 *
 * This routine loads the services structure from the json parameter into the
 * configuration.
 * This parameter is optional
 *
 * RETURNS: STATUS
 *  - (ERROR) - can not parse one of the following:
 *            - service
 *            - instance
 *            - reliable port
 *            - reliable magic-cookies
 *            - multicast address
 *            - multicast port
 *            - events event
 *            - events is_field
 *            - eventgroups eventgroup
 *            - eventgroups events event
 *            - eventgroups multicast address
 *            - eventgroups multicast port
 *            - configuration option otherserv
 *  - (OK) - operation succeeded
 */

LOCAL STATUS someipLoadServices(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot)
{
    json_t* pServices;
    json_t* pService;
    json_t* pInstance;
    json_t* pUnicast;
    json_t* pUnreliable;
    json_t* pMulticast;
    json_t* pAddress;
    json_t* pPort;
    json_t* pReliable;
    json_t* pMagic_cookie;
    json_t* pEvents;
    json_t* pEvent;
    json_t* pIs_field;
    json_t* pIs_reliable;
    json_t* pUpdate_cycle;
    json_t* pEventGroups;
    json_t* pEventGroup;
    json_t* pIs_multicast;
    json_t* pOtherserv;
    size_t i;
    size_t j;
    size_t k;

    pSomeipCfg->nrServices = 0;

    pServices = json_object_get(pJsonRoot, "services");
    if (json_is_array(pServices)) {
        pSomeipCfg->nrServices = json_array_size(pServices);
        pSomeipCfg->pServices = calloc(pSomeipCfg->nrServices, sizeof(SOMEIP_SERVICE));

        if (pSomeipCfg->pServices == NULL) {
            return ERROR;
        }

        for (i = 0; i < pSomeipCfg->nrServices; i++) {
            pService = json_object_get(json_array_get(pServices, i), "service");
            if (json_is_string(pService)) {
                pSomeipCfg->pServices[i].service = someipGetValue(pService);
            } else {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse services service !");
                return ERROR;
            }

            pInstance = json_object_get(json_array_get(pServices, i), "instance");
            if (json_is_string(pInstance)) {
                pSomeipCfg->pServices[i].instance = someipGetValue(pInstance);
            } else {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse services instance !");
                return ERROR;
            }

            pUnicast = json_object_get(json_array_get(pServices, i), "unicast");
            if (json_is_string(pUnicast)) {
                pSomeipCfg->pServices[i].pUnicast = strdup(json_string_value(pUnicast));
                if (pSomeipCfg->pServices[i].pUnicast == NULL) {
                    return ERROR;
                }
            } else {
                pSomeipCfg->pServices[i].pUnicast = NULL;
            }

            pReliable = json_object_get(json_array_get(pServices, i), "reliable");
            pUnreliable = json_object_get(json_array_get(pServices, i), "unreliable");

            if (json_is_object(pReliable)) {
                pSomeipCfg->pServices[i].unrelPort = 0;

                pPort = json_object_get(pReliable, "port");
                if (json_is_string(pPort)) {
                    pSomeipCfg->pServices[i].relPort = (uint16_t)someipGetValue(pPort);
                } else {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse services reliable port !");
                    return ERROR;
                }

                pMagic_cookie = json_object_get(pReliable, "enable-magic-cookies");
                if (NULL != pMagic_cookie) {
                    if (json_is_string(pMagic_cookie)) {
                        pSomeipCfg->pServices[i].relMagCook = someipGetBooleanValue(pMagic_cookie);
                    } else {
                        SOMEIP_LOG(SOMEIP_LOG_ERROR,
                            "Failed to parse services reliable magic "
                            "cookies !");
                        return ERROR;
                    }
                }
            } else if (json_is_string(pUnreliable)) {
                pSomeipCfg->pServices[i].relPort = 0;
                pSomeipCfg->pServices[i].relMagCook = FALSE;
                pSomeipCfg->pServices[i].unrelPort = (uint16_t)someipGetValue(pUnreliable);
            } else {
                SOMEIP_LOG(SOMEIP_LOG_ERROR,
                    "Failed to parse services reliable/unreliable "
                    "structure !");
                return ERROR;
            }

            pOtherserv = json_object_get(json_array_get(pServices, i), "otherserv");
            if (json_is_string(pOtherserv)) {
                pSomeipCfg->pServices[i].pOtherServ = strdup(json_string_value(pOtherserv));
                if (pSomeipCfg->pServices[i].pOtherServ == NULL) {
                    return ERROR;
                }
            } else {
                pSomeipCfg->pServices[i].pOtherServ = NULL;
            }

            pMulticast = json_object_get(json_array_get(pServices, i), "multicast");
            if (json_is_object(pMulticast)) {
                pAddress = json_object_get(pMulticast, "address");
                if (json_is_string(pAddress)) {
                    pSomeipCfg->pServices[i].pMcastAddr = strdup(json_string_value(pAddress));
                    if (pSomeipCfg->pServices[i].pMcastAddr == NULL) {
                        return ERROR;
                    }
                } else {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse services multicast address !");
                    return ERROR;
                }

                pPort = json_object_get(pMulticast, "port");
                if (json_is_string(pPort)) {
                    pSomeipCfg->pServices[i].mcastPort = (uint16_t)someipGetValue(pPort);
                } else {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse services multicast port !");
                    return ERROR;
                }
            } else {
                pSomeipCfg->pServices[i].pMcastAddr = NULL;
                pSomeipCfg->pServices[i].mcastPort = 0;
            }

            pSomeipCfg->pServices[i].nrEvents = 0;

            pEvents = json_object_get(json_array_get(pServices, i), "events");
            pEventGroups = json_object_get(json_array_get(pServices, i), "eventgroups");

            pSomeipCfg->pServices[i].nrEvgr = 0;
            if (json_is_array(pEvents) && json_is_array(pEventGroups)) {

                /* events */

                pSomeipCfg->pServices[i].nrEvents = json_array_size(pEvents);
                pSomeipCfg->pServices[i].pEvents = calloc(pSomeipCfg->pServices[i].nrEvents, sizeof(SOMEIP_EVENT));
                if (pSomeipCfg->pServices[i].pEvents == NULL) {
                    return ERROR;
                }

                for (j = 0; j < pSomeipCfg->pServices[i].nrEvents; j++) {
                    pEvent = json_object_get(json_array_get(pEvents, j), "event");
                    if (json_is_string(pEvent)) {
                        pSomeipCfg->pServices[i].pEvents[j].event = (EVENT)someipGetValue(pEvent);
                    } else {
                        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse services events event !");
                        return ERROR;
                    }

                    pIs_field = json_object_get(json_array_get(pEvents, j), "is_field");
                    if (json_is_string(pIs_field)) {
                        pSomeipCfg->pServices[i].pEvents[j].isField = someipGetBooleanValue(pIs_field);
                    } else {
                        SOMEIP_LOG(SOMEIP_LOG_ERROR,
                            "Failed to parse services events is_field "
                            "!");
                        return ERROR;
                    }

                    pIs_reliable = json_object_get(json_array_get(pEvents, j), "is_reliable");
                    if (json_is_string(pIs_reliable)) {
                        pSomeipCfg->pServices[i].pEvents[j].isReliable = someipGetBooleanValue(pIs_reliable);
                    } else {
                        pSomeipCfg->pServices[i].pEvents[j].isReliable = FALSE;
                    }

                    pUpdate_cycle = json_object_get(json_array_get(pEvents, j), "update-cycle");
                    if (json_is_string(pUpdate_cycle)) {
                        pSomeipCfg->pServices[i].pEvents[j].updateCycle = someipGetValue(pUpdate_cycle);
                    } else {
                        pSomeipCfg->pServices[i].pEvents[j].updateCycle = (uint32_t)json_integer_value(pUpdate_cycle);
                    }
                }

                /* eventgroups */

                pSomeipCfg->pServices[i].nrEvgr = json_array_size(pEventGroups);
                pSomeipCfg->pServices[i].pEvgr = calloc(pSomeipCfg->pServices[i].nrEvgr, sizeof(SOMEIP_EVENTGROUP));
                if (pSomeipCfg->pServices[i].pEvgr == NULL) {
                    return ERROR;
                }

                for (j = 0; j < pSomeipCfg->pServices[i].nrEvgr; j++) {
                    pEventGroup = json_object_get(json_array_get(pEventGroups, j), "eventgroup");
                    if (json_is_string(pEventGroup)) {
                        pSomeipCfg->pServices[i].pEvgr[j].evgr = someipGetValue(pEventGroup);
                    } else {
                        SOMEIP_LOG(SOMEIP_LOG_ERROR,
                            "Failed to parse services eventgroups "
                            "eventgroup !");
                        return ERROR;
                    }

                    pSomeipCfg->pServices[i].pEvgr[j].nrEvents = 0;

                    pEvents = json_object_get(json_array_get(pEventGroups, j), "events");
                    if (json_is_array(pEvents)) {
                        pSomeipCfg->pServices[i].pEvgr[j].nrEvents = json_array_size(pEvents);
                        pSomeipCfg->pServices[i].pEvgr[j].pEvents
                            = calloc(pSomeipCfg->pServices[i].pEvgr[j].nrEvents, sizeof(SOMEIP_EVENT));

                        if (pSomeipCfg->pServices[i].pEvgr[j].pEvents == NULL) {
                            return ERROR;
                        }

                        for (k = 0; k < pSomeipCfg->pServices[i].pEvgr[j].nrEvents; k++) {
                            pEvent = json_array_get(pEvents, k);
                            if (json_is_string(pEvent)) {
                                pSomeipCfg->pServices[i].pEvgr[j].pEvents[k].event = (EVENT)someipGetValue(pEvent);
                            } else {
                                SOMEIP_LOG(SOMEIP_LOG_ERROR,
                                    "Failed to parse services "
                                    "eventgroups events event !");
                                return ERROR;
                            }
                        }
                    } else {
                        SOMEIP_LOG(SOMEIP_LOG_ERROR,
                            "Failed to parse services eventgroups "
                            "events structure !");
                        return ERROR;
                    }

                    pIs_multicast = json_object_get(json_array_get(pEventGroups, j), "is_multicast");
                    if (json_is_string(pIs_multicast)) {
                        pSomeipCfg->pServices[i].pEvgr[j].isMcast = someipGetBooleanValue(pIs_multicast);
                    } else {
                        pSomeipCfg->pServices[i].pEvgr[j].isMcast = FALSE;
                    }

                    pMulticast = json_object_get(json_array_get(pEventGroups, j), "multicast");
                    if (json_is_object(pMulticast)) {
                        pAddress = json_object_get(pMulticast, "address");
                        if (json_is_string(pAddress)) {
                            pSomeipCfg->pServices[i].pEvgr[j].pMcastAddr = strdup(json_string_value(pAddress));
                            if (pSomeipCfg->pServices[i].pEvgr[j].pMcastAddr == NULL) {
                                return ERROR;
                            }
                        } else {
                            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                                "Failed to parse services eventgroups "
                                "multicast address !");
                            return ERROR;
                        }

                        pPort = json_object_get(pMulticast, "port");
                        if (json_is_string(pPort)) {
                            pSomeipCfg->pServices[i].pEvgr[j].mcastPort = (uint16_t)someipGetValue(pPort);
                        } else {
                            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                                "Failed to parse services eventgroups "
                                "multicast port !");
                            return ERROR;
                        }
                    } else {
                        pSomeipCfg->pServices[i].pEvgr[j].pMcastAddr = NULL;
                    }
                }
            } else {
                if (json_is_array(pEvents)) {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR,
                        "Failed to parse services eventgroups "
                        "multicast port !");
                    return ERROR;
                } else if (json_is_array(pEventGroups)) {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR,
                        "Failed to parse services eventgroups "
                        "multicast port !");
                    return ERROR;
                } else {
                    /* Everything is ok */
                }
            }
        }
    }

    return OK;
}

/*******************************************************************************
 *
 * someipLoadSecurity - loads the security structure
 *
 * This routine loads the security structure from the json parameter into the
 * configuration.
 * This parameter is optional
 *
 * RETURNS: STATUS
 *  - (ERROR) - can not parse one of the following:
 *            - check_credentials
 *            - client first
 *            - client last
 *            - client id
 *            - credentials uid
 *            - credentials gid
 *            - allow offers service
 *            - allow offers instance
 *            - allow requests service
 *            - allow requests instance
 *  - (OK) - operation succeeded
 */

LOCAL STATUS someipLoadSecurity(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot)
{
    json_t* pSecurity;
    json_t* pCheck_cred;
    json_t* pPolicies;
    json_t* pClient;
    json_t* pFirst;
    json_t* pLast;
    json_t* pCredentials;
    json_t* pUid;
    json_t* pGid;
    json_t* pAllow;
    json_t* pOffers;
    json_t* pRequests;
    json_t* pService;
    json_t* pInstance;
    size_t i;
    size_t j;

    pSecurity = json_object_get(pJsonRoot, "security");
    if (json_is_object(pSecurity)) {
        pCheck_cred = json_object_get(pSecurity, "check_credentials");
        if (json_is_string(pCheck_cred)) {
            pSomeipCfg->secCheckCred = someipGetBooleanValue(pCheck_cred);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse security check_cred !");
            return ERROR;
        }

        pSomeipCfg->nrSecPol = 0;

        pPolicies = json_object_get(pSecurity, "policies");
        if (json_is_array(pPolicies)) {
            pSomeipCfg->nrSecPol = json_array_size(pPolicies);
            pSomeipCfg->pSecPol = calloc(pSomeipCfg->nrSecPol, sizeof(SOMEIP_POLICIES));

            if (pSomeipCfg->pSecPol == NULL) {
                return ERROR;
            }

            for (i = 0; i < pSomeipCfg->nrSecPol; i++) {
                pClient = json_object_get(json_array_get(pPolicies, i), "client");
                if (json_is_string(pClient)) {
                    pSomeipCfg->pSecPol[i].clntId = someipGetValue(pClient);
                    pSomeipCfg->pSecPol[i].clntFirst = 0;
                    pSomeipCfg->pSecPol[i].clntLast = 0;
                } else if (json_is_object(pClient)) {
                    pSomeipCfg->pSecPol[i].clntId = 0;

                    pFirst = json_object_get(pClient, "first");
                    if (json_is_string(pFirst)) {
                        pSomeipCfg->pSecPol[i].clntFirst = someipGetValue(pFirst);
                    } else {
                        SOMEIP_LOG(SOMEIP_LOG_ERROR,
                            "Failed to parse security policies client "
                            "first !");
                        return ERROR;
                    }

                    pLast = json_object_get(pClient, "last");
                    if (json_is_string(pLast)) {
                        pSomeipCfg->pSecPol[i].clntLast = someipGetValue(pLast);
                    } else {
                        SOMEIP_LOG(SOMEIP_LOG_ERROR,
                            "Failed to parse security policies client "
                            "last !");
                        return ERROR;
                    }
                } else {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR,
                        "Failed to parse security policies client "
                        "structure !");
                    return ERROR;
                }

                pCredentials = json_object_get(json_array_get(pPolicies, i), "credentials");
                if (json_is_object(pCredentials)) {
                    pUid = json_object_get(pCredentials, "uid");
                    if (json_is_string(pUid)) {
                        pSomeipCfg->pSecPol[i].credUid = someipGetValue(pUid);
                    } else {
                        SOMEIP_LOG(SOMEIP_LOG_ERROR,
                            "Failed to parse security policies "
                            "credentials uid !");
                        return ERROR;
                    }

                    pGid = json_object_get(pCredentials, "gid");
                    if (json_is_string(pGid)) {
                        pSomeipCfg->pSecPol[i].credGid = someipGetValue(pGid);
                    } else {
                        SOMEIP_LOG(SOMEIP_LOG_ERROR,
                            "Failed to parse security policies "
                            "credentials gid !");
                        return ERROR;
                    }
                } else {
                    pSomeipCfg->pSecPol[i].credUid = 0;
                    pSomeipCfg->pSecPol[i].credGid = 0;
                }

                pAllow = json_object_get(json_array_get(pPolicies, i), "allow");
                if (json_is_object(pAllow)) {
                    pSomeipCfg->pSecPol[i].nrOffers = 0;
                    pOffers = json_object_get(pAllow, "offers");

                    pSomeipCfg->pSecPol[i].nrRequests = 0;
                    pRequests = json_object_get(pAllow, "requests");

                    if (json_is_array(pOffers)) {
                        pSomeipCfg->pSecPol[i].nrOffers = json_array_size(pOffers);
                        pSomeipCfg->pSecPol[i].pAllowOff
                            = calloc(pSomeipCfg->pSecPol[i].nrOffers, sizeof(SOMEIP_ACTION));

                        if (pSomeipCfg->pSecPol[i].pAllowOff == NULL) {
                            return ERROR;
                        }

                        for (j = 0; j < pSomeipCfg->pSecPol[i].nrOffers; j++) {
                            pService = json_object_get(json_array_get(pOffers, j), "service");
                            if (json_is_string(pService)) {
                                pSomeipCfg->pSecPol[i].pAllowOff[j].service = someipGetValue(pService);
                            } else {
                                SOMEIP_LOG(SOMEIP_LOG_ERROR,
                                    "Failed to parse security policies "
                                    "allow offers service !");
                                return ERROR;
                            }

                            pInstance = json_object_get(json_array_get(pOffers, j), "instance");
                            if (json_is_string(pInstance)) {
                                pSomeipCfg->pSecPol[i].pAllowOff[j].instance = someipGetValue(pInstance);
                            } else {
                                SOMEIP_LOG(SOMEIP_LOG_ERROR,
                                    "Failed to parse security policies "
                                    "allow offers instance !");
                                return ERROR;
                            }
                        }
                    } else if (json_is_array(pRequests)) {
                        pSomeipCfg->pSecPol[i].nrRequests = json_array_size(pRequests);
                        pSomeipCfg->pSecPol[i].pAllowReq
                            = calloc(pSomeipCfg->pSecPol[i].nrRequests, sizeof(SOMEIP_ACTION));

                        if (pSomeipCfg->pSecPol[i].pAllowReq == NULL) {
                            return ERROR;
                        }

                        for (j = 0; j < pSomeipCfg->pSecPol[i].nrRequests; j++) {
                            pService = json_object_get(json_array_get(pRequests, j), "service");
                            if (json_is_string(pService)) {
                                pSomeipCfg->pSecPol[i].pAllowReq[j].service = someipGetValue(pService);
                            } else {
                                SOMEIP_LOG(SOMEIP_LOG_ERROR,
                                    "Failed to parse security policies "
                                    "allow requests service !");
                                return ERROR;
                            }

                            pInstance = json_object_get(json_array_get(pRequests, j), "instance");
                            if (json_is_string(pInstance)) {
                                pSomeipCfg->pSecPol[i].pAllowReq[j].instance = someipGetValue(pInstance);
                            } else {
                                SOMEIP_LOG(SOMEIP_LOG_ERROR,
                                    "Failed to parse security policies "
                                    "allow requests instance !");
                                return ERROR;
                            }
                        }
                    } else {
                        SOMEIP_LOG(SOMEIP_LOG_ERROR,
                            "Failed to parse security policies allow "
                            "structure !");
                        return ERROR;
                    }
                }
            }
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse security policies structure !");
            return ERROR;
        }
    }

    return OK;
}

/*******************************************************************************
 *
 * someipLoadRouting - loads the routing
 *
 * This routine loads the routing from the json parameter into the configuration.
 *
 * RETURNS: STATUS
 *  - (ERROR) - can not parse the routing parameter
 *  - (OK) - operation succeeded
 */

LOCAL STATUS someipLoadRouting(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot)
{
    json_t* pRouting;

    pRouting = json_object_get(pJsonRoot, "routing");
    if (json_is_string(pRouting)) {
        pSomeipCfg->pRouting = strdup(json_string_value(pRouting));
        if (pSomeipCfg->pRouting == NULL) {
            return ERROR;
        }
    } else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse routing !");
        return ERROR;
    }

    return OK;
}

/*******************************************************************************
 *
 * someipLoadServiceDiscovery - loads the service discovery
 *
 * This routine loads the service discovery from the json parameter into the
 * configuration.
 *
 * RETURNS: STATUS
 *  - (ERROR) - can not parse one of the following:
 *            - enable
 *            - multicast
 *            - port
 *            - protocol
 *            - initial_delay_min
 *            - initial_delay_max
 *            - repetitions_base_delay
 *            - repetitions_max
 *            - ttl
 *            - cyclic_offer_delay
 *            - request_response_delay
 *  - (OK) - operation succeeded
 */

LOCAL STATUS someipLoadServiceDiscovery(SOMEIP_CONFIGURATION* pSomeipCfg, json_t* pJsonRoot)
{
    json_t* pSd;
    json_t* pEnable;
    json_t* pMulticast;
    json_t* pPort;
    json_t* pProtocol;
    json_t* pInit_delay_min;
    json_t* pInit_delay_max;
    json_t* pRep_base_delay;
    json_t* pRep_max;
    json_t* pTtl;
    json_t* pCycl_offer_del;
    json_t* pReq_res_delay;

    pSd = json_object_get(pJsonRoot, "service-discovery");
    if (json_is_object(pSd)) {
        pEnable = json_object_get(pSd, "enable");
        if (json_is_string(pEnable)) {
            pSomeipCfg->sdEn = someipGetBooleanValue(pEnable);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Failed to parse service discovery enable, load "
                "default [%d]",
                SOMEIP_SD_DEFAULT_ENABLED);
            pSomeipCfg->sdEn = SOMEIP_SD_DEFAULT_ENABLED;
        }

        pMulticast = json_object_get(pSd, "multicast");
        if (json_is_string(pMulticast)) {
            pSomeipCfg->pSdMcast = strdup(json_string_value(pMulticast));
            if (pSomeipCfg->pSdMcast == NULL) {
                SOMEIP_LOG(SOMEIP_LOG_WARN,
                    "Failed to parse service discovery multicast, load "
                    "default [%s]",
                    SOMEIP_SD_DEFAULT_MULTICAST);
                pSomeipCfg->pSdMcast = SOMEIP_SD_DEFAULT_MULTICAST;
            }

            if (OK != someipGetAddrInfo(pSomeipCfg->pSdMcast, 0, 0, &pSomeipCfg->mAddr)) {
                return ERROR;
            }
        } else {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Failed to parse service discovery multicast, load "
                "default [%s]",
                SOMEIP_SD_DEFAULT_MULTICAST);
            pSomeipCfg->pSdMcast = SOMEIP_SD_DEFAULT_MULTICAST;
        }

        pPort = json_object_get(pSd, "port");
        if (json_is_string(pPort)) {
            pSomeipCfg->sdPort = (uint16_t)someipGetValue(pPort);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Failed to parse service discovery port, load default "
                "[%d]",
                SOMEIP_SD_DEFAULT_PORT);
            pSomeipCfg->sdPort = SOMEIP_SD_DEFAULT_PORT;
        }
        if (0 == pSomeipCfg->sdPort) {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Service discovery port could not be 0, load default "
                "[%d]",
                SOMEIP_SD_DEFAULT_PORT);
            pSomeipCfg->sdPort = SOMEIP_SD_DEFAULT_PORT;
        }

        pProtocol = json_object_get(pSd, "protocol");
        if (json_is_string(pProtocol)) {
            pSomeipCfg->sdProt = someipGetSDProtocol(pProtocol);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Failed to parse service discovery protocol, load "
                "default [%s]",
                SOMEIP_SD_DEFAULT_PROTOCOL == SOMEIP_UDP ? "UDP" : "TCP");
            pSomeipCfg->sdProt = SOMEIP_SD_DEFAULT_PROTOCOL;
        }

        pInit_delay_min = json_object_get(pSd, "initial_delay_min");
        if (json_is_string(pInit_delay_min)) {
            pSomeipCfg->sdInitDelayMin = someipGetValue(pInit_delay_min);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Failed to parse service discovery initial_delay_min,"
                "load default [%d]",
                SOMEIP_SD_DEFAULT_INITIAL_DELAY_MIN);
            pSomeipCfg->sdInitDelayMin = SOMEIP_SD_DEFAULT_INITIAL_DELAY_MIN;
        }

        pInit_delay_max = json_object_get(pSd, "initial_delay_max");
        if (json_is_string(pInit_delay_max)) {
            pSomeipCfg->sdInitDelayMax = someipGetValue(pInit_delay_max);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Failed to parse service discovery initial_delay_max,"
                "load default [%d]",
                SOMEIP_SD_DEFAULT_INITIAL_DELAY_MAX);
            pSomeipCfg->sdInitDelayMax = SOMEIP_SD_DEFAULT_INITIAL_DELAY_MAX;
        }
        if (0 == pSomeipCfg->sdInitDelayMax) {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Service discovery initial_delay_max could not be 0,"
                "load default [%d]",
                SOMEIP_SD_DEFAULT_INITIAL_DELAY_MAX);
            pSomeipCfg->sdInitDelayMax = SOMEIP_SD_DEFAULT_INITIAL_DELAY_MAX;
        }

        pRep_base_delay = json_object_get(pSd, "repetitions_base_delay");
        if (json_is_string(pRep_base_delay)) {
            pSomeipCfg->sdRepBaseDelay = someipGetValue(pRep_base_delay);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Failed to parse service discovery "
                "repetitions_base_delay, load default [%d]",
                SOMEIP_SD_DEFAULT_REPETITIONS_BASE_DELAY);
            pSomeipCfg->sdRepBaseDelay = SOMEIP_SD_DEFAULT_REPETITIONS_BASE_DELAY;
        }
        if (0 == pSomeipCfg->sdRepBaseDelay) {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Service discovery repetitions_base_delay could not be "
                "0, load default [%d]",
                SOMEIP_SD_DEFAULT_REPETITIONS_BASE_DELAY);
            pSomeipCfg->sdRepBaseDelay = SOMEIP_SD_DEFAULT_REPETITIONS_BASE_DELAY;
        }

        pRep_max = json_object_get(pSd, "repetitions_max");
        if (json_is_string(pRep_max)) {
            pSomeipCfg->sdRepMax = someipGetValue(pRep_max);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Failed to parse service discovery repetitions_max, "
                "load default [%d]",
                SOMEIP_SD_DEFAULT_REPETITIONS_MAX);
            pSomeipCfg->sdRepMax = SOMEIP_SD_DEFAULT_REPETITIONS_MAX;
        }
        if (0 == pSomeipCfg->sdRepMax) {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Service discovery repetitions_max could not be 0, load"
                " default [%d]",
                SOMEIP_SD_DEFAULT_REPETITIONS_MAX);
            pSomeipCfg->sdRepMax = SOMEIP_SD_DEFAULT_REPETITIONS_MAX;
        }

        pTtl = json_object_get(pSd, "ttl");
        if (json_is_string(pTtl)) {
            pSomeipCfg->sdTtl = someipGetValue(pTtl);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Failed to parse service discovery ttl, load default "
                "[%d]",
                SOMEIP_SD_DEFAULT_TTL);
            pSomeipCfg->sdTtl = SOMEIP_SD_DEFAULT_TTL;
        }
        if (0 == pSomeipCfg->sdTtl) {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Service discovery ttl could not be 0, load default "
                "[%d]",
                SOMEIP_SD_DEFAULT_TTL);
            pSomeipCfg->sdTtl = SOMEIP_SD_DEFAULT_TTL;
        }

        pCycl_offer_del = json_object_get(pSd, "cyclic_offer_delay");
        if (json_is_string(pCycl_offer_del)) {
            pSomeipCfg->sdCycOffDelay = someipGetValue(pCycl_offer_del);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Failed to parse service discovery cyclic_offer_delay,"
                "load default [%d]",
                SOMEIP_SD_DEFAULT_CYCLIC_OFFER_DELAY);
            pSomeipCfg->sdCycOffDelay = SOMEIP_SD_DEFAULT_CYCLIC_OFFER_DELAY;
        }
        if (0 == pSomeipCfg->sdCycOffDelay) {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Service discovery cyclic_offer_delay could not be 0,"
                "load default [%d]",
                SOMEIP_SD_DEFAULT_CYCLIC_OFFER_DELAY);
            pSomeipCfg->sdCycOffDelay = SOMEIP_SD_DEFAULT_CYCLIC_OFFER_DELAY;
        }

        pReq_res_delay = json_object_get(pSd, "request_response_delay");
        if (json_is_string(pReq_res_delay)) {
            pSomeipCfg->sdReqResDelay = someipGetValue(pReq_res_delay);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Failed to parse service discovery "
                "request_response_delay, load default [%d]",
                SOMEIP_SD_DEFAULT_REQUEST_RESPONSE_DELAY);
            pSomeipCfg->sdReqResDelay = SOMEIP_SD_DEFAULT_REQUEST_RESPONSE_DELAY;
        }
        if (0 == pSomeipCfg->sdReqResDelay) {
            SOMEIP_LOG(SOMEIP_LOG_WARN,
                "Service discovery request_response_delay could not be "
                "0, load default [%d]",
                SOMEIP_SD_DEFAULT_REQUEST_RESPONSE_DELAY);
            pSomeipCfg->sdReqResDelay = SOMEIP_SD_DEFAULT_REQUEST_RESPONSE_DELAY;
        }

        pSomeipCfg->sdOffDebTime = SOMEIP_SD_DEFAULT_OFFER_DEBOUNCE_TIME;
        pSomeipCfg->sdFindDebTime = SOMEIP_SD_DEFAULT_FIND_DEBOUNCE_TIME;
    } else {
        SOMEIP_LOG(SOMEIP_LOG_WARN, "Failed to parse service discovery structure, load default");

        someipDefaultConfig(pSomeipCfg);
    }

    return OK;
}

/*******************************************************************************
 *
 * someipLoadE2E - loads the e2e structure
 *
 * This routine loads the e2e structure from the json parameter into the
 * configuration.
 *
 * RETURNS: STATUS
 *  - (ERROR) - can not parse one of the following:
 *            - e2e_enabled
 *  - (OK) - operation succeeded
 */
LOCAL STATUS someipLoadE2E(SOMEIP_CONFIGURATION* pSomeipCfg, const json_t* pJsonRoot)
{
    json_t* pE2E_present = json_object_get(pJsonRoot, "e2e-service");
    if (json_is_object(pE2E_present)) {
        json_t* pE2E_enabled = json_object_get(pE2E_present, "e2e_enabled");
        if (json_is_string(pE2E_enabled)) {
            pSomeipCfg->_config.e2eEnabled = someipGetBooleanValue(pE2E_enabled);
            SOMEIP_LOG(SOMEIP_LOG_INFO, "Value of e2e_enabled [%d]", pSomeipCfg->_config.e2eEnabled);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log e2e_enabled!");
        }
        json_t* pE2E_header = json_object_get(pE2E_present, "e2e_header");
        if (json_is_string(pE2E_header)) {
            pSomeipCfg->_config.e2eHeader = someipGetValue(pE2E_header);
            SOMEIP_LOG(SOMEIP_LOG_INFO, "Value of e2e_header [%d]", pSomeipCfg->_config.e2eHeader);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log e2e_header!");
        }
        json_t* pE2E_profile = json_object_get(pE2E_present, "profiles");
        if (json_is_string(pE2E_profile)) {
            pSomeipCfg->_config.profile = (char*)malloc(16);
            strcpy(pSomeipCfg->_config.profile, json_string_value(pE2E_profile));
            SOMEIP_LOG(SOMEIP_LOG_INFO, "Value of e2e_profile [%s]", pSomeipCfg->_config.profile);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log e2e_profile!");
        }
        json_t* pE2E_dataid = json_object_get(pE2E_present, "dataId");
        if (json_is_string(pE2E_dataid)) {
            pSomeipCfg->_config.dataId = someipGetValue(pE2E_dataid);
            SOMEIP_LOG(SOMEIP_LOG_INFO, "Value of e2e_dataId [%d]", pSomeipCfg->_config.dataId);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log e2e_dataId!");
        }
        json_t* pE2E_offset = json_object_get(pE2E_present, "headerOffset");
        if (json_is_string(pE2E_offset)) {
            pSomeipCfg->_config.headerOffset = someipGetValue(pE2E_offset);
            SOMEIP_LOG(SOMEIP_LOG_INFO, "Value of e2e_offset [%d]", pSomeipCfg->_config.headerOffset);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log e2e_offset!");
        }
        json_t* pE2E_mindatalen = json_object_get(pE2E_present, "minDataLength");
        if (json_is_string(pE2E_mindatalen)) {
            pSomeipCfg->_config.minDataLength = someipGetValue(pE2E_mindatalen);
            SOMEIP_LOG(SOMEIP_LOG_INFO, "Value of e2e_minDataLength [%d]", pSomeipCfg->_config.minDataLength);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log e2e_minDataLength!");
        }
        json_t* pE2E_maxdatalen = json_object_get(pE2E_present, "maxDataLength");
        if (json_is_string(pE2E_maxdatalen)) {
            pSomeipCfg->_config.maxDetaLength = someipGetValue(pE2E_maxdatalen);
            SOMEIP_LOG(SOMEIP_LOG_INFO, "Value of e2e_maxDataLength [%d]", pSomeipCfg->_config.maxDetaLength);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log e2e_maxDataLength!");
        }
        json_t* pE2E_maxdeltacounter = json_object_get(pE2E_present, "maxDeltaCounter");
        if (json_is_string(pE2E_maxdeltacounter)) {
            pSomeipCfg->_config.maxDeltaCounter = someipGetValue(pE2E_maxdeltacounter);
            SOMEIP_LOG(SOMEIP_LOG_INFO, "Value of e2e_maxDeltaCounter [%d]", pSomeipCfg->_config.maxDeltaCounter);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log e2e_maxDeltaCounter!");
        }
    } else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to parse log e2e, Load Default configuration !");
        someipDefaultConfig(pSomeipCfg);
    }
    return OK;
}

/*******************************************************************************
 *
 * someipLoadConfiguration - loads the configuration based on the json file
 *
 * This routine loads the configuration based on the json file. If no config file
 * path is supplied or json file parse error is encountered then default values
 * are loaded in the config.
 *
 * RETURNS: STATUS
 *  - (ERROR) - failed to open the file
 *            - failed to seek the current position of the file
 *            - failed to acquire the size of the file
 *            - failed to seek to beginning of file
 *            - failed to read the conents of the file
 *            - JSON content error: on specific line
 *            - JSON content error: pJsonRoot is not an object
 *  - (OK) - operation succeeded
 */

STATUS someipLoadConfiguration(SOMEIP_CONFIGURATION* pSomeipCfg, const char* pConfigPath)
{
    int fd; /* file descriptor */
    off_t fileSize = 0; /* file size in bytes */
    off_t initialPosition = 0; /* file initial position */
    json_t* pJsonRoot; /* json root object - the whole
                        * configuration */
    json_error_t error; /* json error */
    char* pJsonContent; /* json content as string */
    ssize_t readStatus = OK; /* file read return status */
    STATUS retStatus = OK; /* function call return status */

    if (pConfigPath == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_INFO, "Loading someip default configuration");
        someipDefaultConfig(pSomeipCfg);
        return ERROR;
    }

    SOMEIP_LOG(SOMEIP_LOG_INFO, "Loading someip configuration from %s", pConfigPath);

    fd = open(pConfigPath, O_RDONLY);

    if (fd < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to open file %s !", pConfigPath);
        return ERROR;
    }

    initialPosition = lseek(fd, (size_t)0, SEEK_CUR);

    if (initialPosition < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to seek current position of file %s, errno %d !", pConfigPath, errnoGet());
        (void)close(fd);
        return ERROR;
    }

    fileSize = lseek(fd, (size_t)0, SEEK_END);

    if (fileSize < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to acquire size of file %s, errno %d !", pConfigPath, errnoGet());
        (void)close(fd);
        someipDefaultConfig(pSomeipCfg);
        return ERROR;
    }

    initialPosition = lseek(fd, initialPosition, SEEK_SET);

    if (initialPosition < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to seek to beginning of file %s, errno %d !", pConfigPath, errnoGet());
        (void)close(fd);
        return ERROR;
    }

    pJsonContent = malloc((size_t)fileSize);

    if (pJsonContent == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not alloc memory for json content buffer!");
        (void)close(fd);
        return ERROR;
    }

    readStatus = read(fd, pJsonContent, (size_t)fileSize);

    (void)close(fd);

    if (readStatus < fileSize) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "Failed to read the file %s with status %lu, errno %d !",
            pConfigPath,
            readStatus,
            errnoGet());
        free(pJsonContent);
        return ERROR;
    }

    pJsonRoot = json_loads(pJsonContent, JSON_DISABLE_EOF_CHECK, &error);
    free(pJsonContent);

    if (pJsonRoot == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "JSON content error: on line %d: %s\n", error.line, error.text);
        return ERROR;
    }

    SOMEIP_LOG(SOMEIP_LOG_INFO, "Successfuly loaded someip configuration from %s", pConfigPath);

    if (!json_is_object(pJsonRoot)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "JSON content error: root is not an object\n");
        json_decref(pJsonRoot);
        return ERROR;
    }

    retStatus |= someipLoadUnicastAddress(pSomeipCfg, pJsonRoot);
    retStatus |= someipLoadNetmask(pSomeipCfg, pJsonRoot);
    retStatus |= someipLoadLogging(pSomeipCfg, pJsonRoot);
    retStatus |= someipLoadTracing(pSomeipCfg, pJsonRoot);
    retStatus |= someipLoadApplications(pSomeipCfg, pJsonRoot);
    retStatus |= someipLoadClients(pSomeipCfg, pJsonRoot);
    retStatus |= someipLoadServices(pSomeipCfg, pJsonRoot);
    retStatus |= someipLoadSecurity(pSomeipCfg, pJsonRoot);
    retStatus |= someipLoadRouting(pSomeipCfg, pJsonRoot);
    retStatus |= someipLoadServiceDiscovery(pSomeipCfg, pJsonRoot);
    retStatus |= someipLoadE2E(pSomeipCfg, pJsonRoot);

    json_decref(pJsonRoot);
    return retStatus;
}

STATUS someipLoadRouterConfiguration(SOMEIP_CONFIGURATION* pSomeipCfg, const char* pConfigPath)
{
    int fd; /* file descriptor */
    off_t fileSize = 0; /* file size in bytes */
    off_t initialPosition = 0; /* file initial position */
    json_t* pJsonRoot; /* json root object - the whole
                        * configuration */
    json_error_t error; /* json error */
    char* pJsonContent; /* json content as string */
    ssize_t readStatus = OK; /* file read return status */
    STATUS retStatus = OK; /* function call return status */

    if (pConfigPath == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_INFO, "Loading someip default configuration");
        someipDefaultConfig(pSomeipCfg);
        return ERROR;
    }

    SOMEIP_LOG(SOMEIP_LOG_INFO, "Loading someip configuration from %s", pConfigPath);

    fd = open(pConfigPath, O_RDONLY);

    if (fd < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to open file %s !", pConfigPath);
        return ERROR;
    }

    initialPosition = lseek(fd, (size_t)0, SEEK_CUR);

    if (initialPosition < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to seek current position of file %s, errno %d !", pConfigPath, errnoGet());
        (void)close(fd);
        return ERROR;
    }

    fileSize = lseek(fd, (size_t)0, SEEK_END);

    if (fileSize < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to acquire size of file %s, errno %d !", pConfigPath, errnoGet());
        (void)close(fd);
        someipDefaultConfig(pSomeipCfg);
        return ERROR;
    }

    initialPosition = lseek(fd, initialPosition, SEEK_SET);

    if (initialPosition < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to seek to beginning of file %s, errno %d !", pConfigPath, errnoGet());
        (void)close(fd);
        return ERROR;
    }

    pJsonContent = malloc((size_t)fileSize);

    if (pJsonContent == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not alloc memory for json content buffer!");
        (void)close(fd);
        return ERROR;
    }

    readStatus = read(fd, pJsonContent, (size_t)fileSize);

    (void)close(fd);

    if (readStatus < fileSize) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "Failed to read the file %s with status %lu, errno %d !",
            pConfigPath,
            readStatus,
            errnoGet());
        free(pJsonContent);
        return ERROR;
    }

    pJsonRoot = json_loads(pJsonContent, JSON_DISABLE_EOF_CHECK, &error);
    free(pJsonContent);

    if (pJsonRoot == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "JSON content error: on line %d: %s\n", error.line, error.text);
        return ERROR;
    }

    SOMEIP_LOG(SOMEIP_LOG_INFO, "Successfuly loaded someip configuration from %s", pConfigPath);

    if (!json_is_object(pJsonRoot)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "JSON content error: root is not an object\n");
        json_decref(pJsonRoot);
        return ERROR;
    }

    retStatus |= someipLoadServiceDiscovery(pSomeipCfg, pJsonRoot);

    json_decref(pJsonRoot);
    return retStatus;
}

STATUS someipLoadApplicationConfiguration(SOMEIP_APPLICATION* pSomeipApp, const char* pConfigPath)
{
    int fd; /* file descriptor */
    off_t fileSize = 0; /* file size in bytes */
    off_t initialPosition = 0; /* file initial position */
    json_t* pJsonRoot; /* json root object - the whole
                        * configuration */
    json_error_t error; /* json error */
    char* pJsonContent; /* json content as string */

    ssize_t readStatus = OK; /* file read return status */
    STATUS retStatus = OK; /* function call return status */

    SOMEIP_CONFIGURATION* pTmp = NULL;

    if (pConfigPath == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_INFO, "Loading application default configuration");
        return OK;
    }

    SOMEIP_LOG(SOMEIP_LOG_INFO, "Loading application configuration from %s", pConfigPath);

    fd = open(pConfigPath, O_RDONLY);

    if (fd < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to open file %s !", pConfigPath);
        return ERROR;
    }

    initialPosition = lseek(fd, (size_t)0, SEEK_CUR);

    if (initialPosition < 0) {
        SOMEIP_LOG(
            SOMEIP_LOG_ERROR, "Failed to seek current position of file  %s, errno %d !", pConfigPath, errnoGet());
        (void)close(fd);
        return ERROR;
    }

    fileSize = lseek(fd, (size_t)0, SEEK_END);

    if (fileSize < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to acquire size of file %s, errno %d !", pConfigPath, errnoGet());
        (void)close(fd);
        return ERROR;
    }

    initialPosition = lseek(fd, initialPosition, SEEK_SET);

    if (initialPosition < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to seek to beginning of file  %s, errno %d !", pConfigPath, errnoGet());
        (void)close(fd);
        return ERROR;
    }

    pJsonContent = malloc((size_t)fileSize);

    if (pJsonContent == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not alloc memory for json content buffer!");
        (void)close(fd);
        return ERROR;
    }

    readStatus = read(fd, pJsonContent, (size_t)fileSize);
    (void)close(fd);

    if (readStatus < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to read file %s, errno %d !", pConfigPath, errnoGet());
        free(pJsonContent);
        return ERROR;
    }

    pJsonRoot = json_loads(pJsonContent, JSON_DISABLE_EOF_CHECK, &error);
    free(pJsonContent);

    if (!pJsonRoot) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "JSON content error: on line %d: %s\n", error.line, error.text);
        return ERROR;
    }

    SOMEIP_LOG(SOMEIP_LOG_INFO, "Successfuly loaded someip configuration from %s", pConfigPath);

    if (!json_is_object(pJsonRoot)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "JSON content error: root is not an object\n");
        json_decref(pJsonRoot);
        return ERROR;
    }

    pTmp = calloc(1, sizeof(SOMEIP_CONFIGURATION));

    if (pTmp == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "JSON can't malloc for temp someip config");
        return ERROR;
    }

    retStatus = someipLoadApplications(pTmp, pJsonRoot);

    if (pTmp->nrApps > 1) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "JSON content error: more than 1 application found in "
            "configuration");
        json_decref(pJsonRoot);
        free(pTmp);
        return ERROR;
    } else {
        pSomeipApp->id = pTmp->pApplications[0].id;
        pSomeipApp->pName = pTmp->pApplications[0].pName;
    }

    json_decref(pJsonRoot);
    free(pTmp);
    return retStatus;
}

/*******************************************************************************
 *
 * someipCfgFindServ - find service configuration
 *
 * This routine searches for service configuration identified by service id and
 * instance id provided as input parameters.
 *
 * RETURNS:
 *  - NULL - configuration available
 *         - specified service not found
 *  - pointer to found service configuration
 */

SOMEIP_SERVICE* someipCfgFindServ(const SOMEIP_CONFIGURATION* pSomeipCfg, uint16_t service, uint16_t instance)
{
    size_t i;

    if ((pSomeipCfg == NULL) || (pSomeipCfg->nrServices == 0)) {
        return NULL;
    }

    for (i = 0; i < pSomeipCfg->nrServices; i++) {
        if ((pSomeipCfg->pServices[i].service == service) && (pSomeipCfg->pServices[i].instance == instance)) {
            return &pSomeipCfg->pServices[i];
        }
    }
    return NULL;
}

/*******************************************************************************
 *
 * someipCfgFindClient - find client configuration
 *
 * This routine searches for client configuration identified by service id and
 * instance id provided as input parameters.
 *
 * RETURNS:
 *  - NULL - configuration unavailable
 *         - specified client not found
 *  - pointer to found client configuration
 */

SOMEIP_CLIENT* someipCfgFindClient(const SOMEIP_CONFIGURATION* pSomeipCfg, uint16_t service, uint16_t instance)
{
    size_t i;

    if ((pSomeipCfg == NULL) || (pSomeipCfg->nrClients == 0)) {
        return NULL;
    }

    for (i = 0; i < pSomeipCfg->nrClients; i++) {
        if ((pSomeipCfg->pClients[i].service == service) && (pSomeipCfg->pClients[i].instance == instance)) {
            return &pSomeipCfg->pClients[i];
        }
    }
    return NULL;
}

/****************************************************************************
 *
 * someipConfigCleanup -  SomeIP configure clean-up
 *
 * This routine cleans up the configuration parameters
 *
 * RETURNS: N/A
 */

void someipConfigCleanup(SOMEIP_CONFIGURATION* pWrsomeipConfig)
{

    if (pWrsomeipConfig != NULL) {
        size_t i;
        size_t j;
        for (i = 0; i < pWrsomeipConfig->nrApps; i++) {
            if (pWrsomeipConfig->pApplications[i].pName != NULL) {
                free(pWrsomeipConfig->pApplications[i].pName);
            }
        }
        for (i = 0; i < pWrsomeipConfig->nrClients; i++) {
            if (pWrsomeipConfig->pClients[i].nrReliable != 0) {
                free(pWrsomeipConfig->pClients[i].pReliable);
            }
            if (pWrsomeipConfig->pClients[i].nrUnreliable != 0) {
                free(pWrsomeipConfig->pClients[i].pUnreliable);
            }
        }
        for (i = 0; i < pWrsomeipConfig->nrServices; i++) {
            if (pWrsomeipConfig->pServices[i].nrEvgr > 0) {
                for (j = 0; j < pWrsomeipConfig->pServices[i].nrEvgr; j++) {
                    if (pWrsomeipConfig->pServices[i].pEvgr[j].pMcastAddr != NULL) {
                        free(pWrsomeipConfig->pServices[i].pEvgr[j].pMcastAddr);
                    }
                    free(pWrsomeipConfig->pServices[i].pEvgr[j].pEvents);
                }
            }
            if (pWrsomeipConfig->pServices[i].pUnicast != NULL) {
                free(pWrsomeipConfig->pServices[i].pUnicast);
            }
            if (pWrsomeipConfig->pServices[i].pMcastAddr != NULL) {
                free(pWrsomeipConfig->pServices[i].pMcastAddr);
            }
            if (pWrsomeipConfig->pServices[i].nrEvgr > 0 && pWrsomeipConfig->pServices[i].pEvgr != NULL) {
                free(pWrsomeipConfig->pServices[i].pEvgr);
            }
            if (pWrsomeipConfig->pServices[i].nrEvents > 0 && pWrsomeipConfig->pServices[i].pEvents) {
                free(pWrsomeipConfig->pServices[i].pEvents);
            }
        }
        for (i = 0; i < pWrsomeipConfig->nrSecPol; i++) {
            if (pWrsomeipConfig->pSecPol[i].pAllowOff != NULL) {
                free(pWrsomeipConfig->pSecPol[i].pAllowOff);
            }
            if (pWrsomeipConfig->pSecPol[i].pAllowReq != NULL) {
                free(pWrsomeipConfig->pSecPol[i].pAllowReq);
            }
        }
        if (pWrsomeipConfig->pUnicast != NULL) {
            free(pWrsomeipConfig->pUnicast);
        }
        if (pWrsomeipConfig->pNetmask != NULL) {
            free(pWrsomeipConfig->pNetmask);
        }
        if (pWrsomeipConfig->pLogFilePath != NULL) {
            free(pWrsomeipConfig->pLogFilePath);
        }
        if (pWrsomeipConfig->pRouting != NULL) {
            free(pWrsomeipConfig->pRouting);
        }
        if (pWrsomeipConfig->pSdMcast != NULL) {
            free(pWrsomeipConfig->pSdMcast);
        }
        if (pWrsomeipConfig->pSecPol != NULL) {
            free(pWrsomeipConfig->pSecPol);
        }
        if (pWrsomeipConfig->pClients != NULL) {
            free(pWrsomeipConfig->pClients);
        }
        if (pWrsomeipConfig->pServices != NULL) {
            free(pWrsomeipConfig->pServices);
        }
        if (pWrsomeipConfig->pApplications != NULL) {
            free(pWrsomeipConfig->pApplications);
        }
        if (pWrsomeipConfig->_config.profile != NULL) {
            free(pWrsomeipConfig->_config.profile);
        }
    }
}
