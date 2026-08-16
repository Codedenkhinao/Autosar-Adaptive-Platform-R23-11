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

#include "ara/phm/async_handler_service.h"
#include "ara/log/logger.h"

namespace ara
{
namespace phm
{

static ara::log::Logger& logger()
{
    static ara::log::Logger& loggerInstance
        = ara::log::CreateLogger("PHM", "PHM context", ara::log::LogLevel::kVerbose);
    return loggerInstance;
}

AsyncHandlerService::AsyncHandlerService()
    : ioService_(new boost::asio::io_service())
    , work_(new boost::asio::io_service::work(*ioService_))
{
    asyncThread_ = std::thread([&] {
        // required to actually call the handler
        // blocks until all async calls are processed
        // run() returns the number of handlers that were executed.
        std::uint32_t runRetVal = ioService_->run();
        logger().LogError() << "Handlers executed:" << runRetVal;
    });
    // don't detach -> will be joined later
}  // namespace phm

AsyncHandlerService::~AsyncHandlerService()
{
    work_.reset();
    ioService_->stop();  // cancel pending async operations (if any)
    // the thread is guaranteed to be joinable as it was started and not detached
    if (asyncThread_.joinable()) {
        asyncThread_.join();
    } else {
        // somehow got un-joinable -> hoping for the best...
    }
}

}  // namespace phm
}  // namespace ara
