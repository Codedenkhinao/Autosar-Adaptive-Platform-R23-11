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

/**
 * \brief   Test framework for DLT logging services
 * \note    Project: Adaptive Platform Test Applications
 * \ingroup DltTester
 */

#include "dlt_tester.h"

#include <sys/uio.h> /* for writev() */
#include <sys/socket.h>
#include <iostream>

#include "tester_utils.h"

namespace
{
/** String used for message query, if application ID or context ID are irrelevant */
constexpr auto idIrrelevant = "*";
/** Value used for message query, if log level is irrelevant */
constexpr uint8_t logLevelIrrelevant = 255;
}  // namespace

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DLT
{

DltTester::DltTester()
    : isConnected(false)
{ }

bool DltTester::Connect(const std::string& serverAddress)
{
    bool rv = false;
    T_UTILS_PRINT("Connect(): connecting to " + serverAddress);

    // set pointers to the message buffer in dltdata
    dltdata.inputBufferList = &inputBufferList;
    dltdata.inputBufferListMutex = &inputBufferListMutex;

    // set flags for dltlib
    dltdata.aflag = 1u;  // print payload in ASCII format
    dltdata.vflag = 0u;  // 1: verbose, 0: not verbose

    /* Initialize DLT Client */
    dlt_client_init(&dltclient, dltdata.vflag);

    /* Register callback to be called when message was received */
    dlt_client_register_message_callback(ReceiveMessageCallback);

    /* Setup DLT Client structure */
    if (DLT_RETURN_OK != dlt_client_set_server_ip(&dltclient, const_cast<char*>(serverAddress.c_str()))) {
        T_UTILS_PRINT("dlt_client_set_server_ip didn't succeed!");
    } else {
        if (0 == dltclient.servIP) {
            /* no hostname selected, terminate */
            T_UTILS_PRINT("ERROR: No hostname selected.");
        } else {
            dlt_set_id(dltdata.ecuid, ecuIdDltTester);

            /* Connect to TCP socket or open serial device */
            if (DLT_RETURN_OK == dlt_client_connect(&dltclient, dltdata.vflag)) {
                rv = true;

                // start reading thread
                t_reader = std::make_shared<std::thread>(&DltTester::LogMessageReaderThread, this);
                t_reader->detach();
                isConnected = true;
                T_UTILS_PRINT("LogMessageReaderThread started.");
            } else {
                T_UTILS_PRINT("ERROR: Dlt client could not be connected..");
            }
        }
    }
    return rv;
}

void DltTester::LogMessageReaderThread()
{
    DltReturnValue rv;
    /* Dlt Client Main Loop */
    rv = dlt_client_main_loop(&dltclient, &dltdata, dltdata.vflag);
    T_UTILS_PRINT("dlt_client_main_loop() exited with code " << rv);
    if (DLT_RETURN_ERROR == rv) {
        /* error occurred while reading data from dlt daemon */
        T_UTILS_PRINT("ERROR occurred in dlt_client_main_loop().");
        /* force shutdown socket */
        shutdown(dltclient.sock, SHUT_RDWR);
        /* Dlt Client Cleanup */
        rv = dlt_client_cleanup(&dltclient, dltdata.vflag);
        T_UTILS_PRINT("dlt_client_cleanup() exited with code " << rv);
    }
    isConnected = false;
}

bool DltTester::Disconnect()
{
    DltReturnValue rv;
    T_UTILS_PRINT("Disconnecting LoggingTester from logging daemon.");

    // force shutdown socket
    shutdown(dltclient.sock, SHUT_RDWR);

    /* Dlt Client Cleanup */
    rv = dlt_client_cleanup(&dltclient, dltdata.vflag);
    T_UTILS_PRINT("dlt_client_cleanup() exited with code " << rv);

    return true;
}

bool DltTester::GetNextLogMessage(DltMessageWrapper* dltMessage)
{
    return GetNextLogMessage(dltMessage, idIrrelevant, idIrrelevant, logLevelIrrelevant);
}

bool DltTester::GetNextLogMessage(DltMessageWrapper* dltMessage, const std::string appId)
{
    return GetNextLogMessage(dltMessage, appId, idIrrelevant, logLevelIrrelevant);
}

bool DltTester::GetNextLogMessage(DltMessageWrapper* dltMessage, const std::string appId, const std::string contextId)
{
    return GetNextLogMessage(dltMessage, appId, contextId, logLevelIrrelevant);
}

bool DltTester::GetNextLogMessage(DltMessageWrapper* dltMessage,
    const std::string appId,
    const std::string contextId,
    const uint8_t logLevel)
{
    bool rv = false;
    if (nullptr != dltMessage) {
        std::unique_lock<std::mutex> lock(inputBufferListMutex);
        if (false == inputBufferList.empty()) {
            for (std::list<DltMessageWrapper>::iterator i = inputBufferList.begin(); i != inputBufferList.end(); ++i) {
                if (((appId == idIrrelevant) || (appId == i->GetApplicationId()))
                    && ((contextId == idIrrelevant) || (contextId == i->GetContextId()))
                    && ((logLevel == logLevelIrrelevant) || (logLevel == i->GetLogLevel()))) {
                    rv = true;
                    *dltMessage = *i;
                    inputBufferList.erase(i);
                    break;
                }
            }
        }
    }
    return rv;
}

bool DltTester::GetMessageList(std::list<DltMessageWrapper>* dltMessageList,
    const std::string appId,
    const std::string contextId,
    const uint8_t logLevel,
    const bool withPrints)
{
    std::unique_lock<std::mutex> lock(inputBufferListMutex, std::defer_lock);
    bool rv = false;

    if (nullptr != dltMessageList) {
        // the given message list might contain objects, clear it here
        dltMessageList->clear();

        lock.lock();
        if (false == inputBufferList.empty()) {
            for (std::list<DltMessageWrapper>::iterator i = inputBufferList.begin(); i != inputBufferList.end(); ++i) {
                if (((appId == idIrrelevant) || (appId == i->GetApplicationId()))
                    && ((contextId == idIrrelevant) || (contextId == i->GetContextId()))
                    && ((logLevel == logLevelIrrelevant) || (logLevel == i->GetLogLevel()))) {
                    rv = true;
                    dltMessageList->push_back(*i);
                }
            }
        }
        lock.unlock();

        if (true == withPrints) {
            T_UTILS_PRINT("============== Application-ID: " << appId << " Context-ID: " << contextId << " Log-Level: "
                                                            << std::to_string(logLevel) << " ============== ");
            for (DltMessageWrapper m : *dltMessageList) {
                T_UTILS_PRINT(m.GetMessageString());
            }
        }
    }

    return rv;
}

void DltTester::ClearLogMessages()
{
    std::unique_lock<std::mutex> lock(inputBufferListMutex);
    // clear input buffer
    std::list<DltMessageWrapper>().swap(inputBufferList);
}

bool DltTester::SetLogLevel(const std::string applicationId, const std::string contextId, const uint8_t logLevel)
{
    bool rv = false;
    DltReturnValue dltRv;
    dltRv = dlt_client_send_log_level(
        &dltclient, const_cast<char*>(applicationId.c_str()), const_cast<char*>(contextId.c_str()), logLevel);
    T_UTILS_PRINT("dlt_client_send_log_level() returned code " << rv << ".");
    if (DLT_RETURN_OK == dltRv) {
        rv = true;
    }
    return rv;
}

int32_t DltTester::ReceiveMessageCallback(DltMessage* message, void* data)
{
    int32_t rv = -1;

    if ((nullptr == message) || (nullptr == data)) {
        T_UTILS_PRINT("ERROR: ReceiveMessageCallback with invalid input data!");
    } else {
        rv = 0;
        DltReceiveData* dltdata = reinterpret_cast<DltReceiveData*>(data);

        /* prepare storage header */
        if (DLT_IS_HTYP_WEID(message->standardheader->htyp)) {
            dlt_set_storageheader(message->storageheader, message->headerextra.ecu);
        } else {
            dlt_set_storageheader(message->storageheader, dltdata->ecuid);
        }

        // store message in the input queue
        std::unique_lock<std::mutex> lock(*(dltdata->inputBufferListMutex));
        dltdata->inputBufferList->push_back(DltMessageWrapper(message));
    }
    return rv;
}

} /* namespace DLT */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */
