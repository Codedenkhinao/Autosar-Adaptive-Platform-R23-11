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
 * \brief   Test framework for logging services
 * \note    Project: Adaptive Platform Test Applications
 * \ingroup DltTester
 */

#ifndef SYSTEM_TEST_INC_DLT_DLTTESTER_H_
#define SYSTEM_TEST_INC_DLT_DLTTESTER_H_

#include <string>
#include <queue>
#include <list>
#include <thread>  // NOLINT - no unapproved header for used compiler
#include <mutex>  // NOLINT - no unapproved header for used compiler

#include "dlt/dlt_common.h"
#include "dlt/dlt_client.h"
#include "dlt_message_wrapper.h"

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DLT
{

/** ECU ID of DltTester */
static constexpr auto ecuIdDltTester = "RECV";

/** Enumerator with log levels */
enum LogLevel : uint8_t
{
    Off = 0u,
    Fatal = 1u,
    Error = 2u,
    Warning = 3u,
    Info = 4u,
    Debug = 5u,
    Verbose = 6u
};

/** Struct with config data provided to the receive message callback function  */
typedef struct
{
    uint8_t aflag; /**< payload in ASCII format */
    uint8_t vflag; /**< verbose console messages */
    char ecuid[4]; /**< ECU ID of the DltTester */
    std::list<DltMessageWrapper>* inputBufferList; /**< pointer to the log message buffer */
    std::mutex* inputBufferListMutex; /**< pointer to the mutex for the log message buffer */
} DltReceiveData;

/**
 * Basic class of logging test framework.
 */
class DltTester
{
private:
    /* Private object data ------------------------------------------*/
    /** List of received logging messages*/
    std::list<DltMessageWrapper> inputBufferList;
    /** Mutex for thread safe access to the input buffer*/
    std::mutex inputBufferListMutex;
    /** dlt_client instance for logging communication*/
    DltClient dltclient;
    /** Configuration parameters for DltClient */
    DltReceiveData dltdata;
    /** Pointer to the message reader thread */
    std::shared_ptr<std::thread> t_reader;
    /** Status, if LoggingTester is connected to logging daemon of ECU */
    bool isConnected;

    /* Private function declarations --------------------------------*/
    /** Callback function which is called from libdlt when a message is received.
     *
     * \param[in]       data          Configuration data how to handle the message
     * \param[out]      message       Received message
     *
     * \return          int32_t
     * \retval          0:             successful
     * \retval          -1:            error occurred
     */
    static int32_t ReceiveMessageCallback(DltMessage* message, void* data);

    /**
     * Function to be executed in a separate thread to receive messages
     */
    void LogMessageReaderThread();

public:
    /* Public object data -------------------------------------------*/

    /* Public function declarations ---------------------------------*/
    /** Constructor
     *
     * \return          none
     */
    DltTester();
    /** Connect to a remote DLT daemon at the given IP address
     *
     * \param[in]       serverAddress   IP address of ECU where DLT daemon is running
     *
     * \return          bool
     * \retval          true            successful
     * \retval          false           error occurred
     */
    bool Connect(const std::string& serverAddress);

    /** Disconnect from remote DLT daemon.
     *
     * \return          bool
     * \retval          true            successful
     * \retval          false           error occurred
     */
    bool Disconnect();

    /** Gets the next received log message from the buffer queue.
     * Note: returned message is deleted from the receive buffer.
     *
     * \param[out]      message         Next log message
     *
     * \return          bool
     * \retval          true            message available
     * \retval          false           no more messages available
     */
    bool GetNextLogMessage(DltMessageWrapper* message);

    /** Gets the next received log message from the given application.
     * Note: returned message is deleted from the receive buffer.
     *
     * \param[out]      message         Next log message
     * \param[in]       appId           Application ID
     *
     * \return          bool
     * \retval          true            message available
     * \retval          false           no more messages available
     */
    bool GetNextLogMessage(DltMessageWrapper* message, const std::string appId);

    /** Gets the next received log message from the given context.
     * Note: returned message is deleted from the receive buffer.
     *
     * \param[out]      message         Next log message
     * \param[in]       appId           Application ID
     * \param[in]       contextId       Context ID
     *
     * \return          bool
     * \retval          true            message available
     * \retval          false           no more messages available
     */
    bool GetNextLogMessage(DltMessageWrapper* message, const std::string appId, const std::string contextId);

    /** Gets the next received log message from the given context with given log level.
     * Note: returned message is deleted from the receive buffer.
     *
     * \param[out]      message         Next log message
     * \param[in]       appId           Application ID
     * \param[in]       contextId       Context ID
     * \param[in]       logLevel        Log level
     *
     * \return          bool
     * \retval          true            message available
     * \retval          false           no more messages available
     */
    bool GetNextLogMessage(DltMessageWrapper* message,
        const std::string appId,
        const std::string contextId,
        const uint8_t logLevel);

    /** Gets a list of messages from the receive buffer which match the given criteria.
     * Note: Returned messages remain in the buffer.
     *
     * \param[out]      messageList     List of queried messages
     * \param[in]       appId           Application ID
     * \param[in]       contextId       Context ID
     * \param[in]       logLevel        Log level
     * \param[in]       withPrint       Prints the message list to the console
     *
     * \return          bool
     * \retval          true            messages available
     * \retval          false           no messages available
     */
    bool GetMessageList(std::list<DltMessageWrapper>* messageList,
        const std::string appId,
        const std::string contextId,
        const uint8_t logLevel,
        const bool withPrint);

    /** Delete all received messages from the buffer queue. */
    void ClearLogMessages();

    /** Sets the log level for a given application and context on the ECU
     *
     * \param[in]       applicationId   Application ID to set log level for
     * \param[in]       contextId       Context ID to set log level for
     * \param[in]       logLevel        Log level to set
     *
     * \return          bool
     * \retval          true            successful
     * \retval          false           error occurred
     */
    bool SetLogLevel(const std::string applicationId, const std::string contextId, const uint8_t logLevel);
};

} /* namespace DLT */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */

#endif /* SYSTEM_TEST_INC_DLT_DLTTESTER_H_ */
