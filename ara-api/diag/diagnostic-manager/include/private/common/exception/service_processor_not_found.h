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

#ifndef LIB_LIBDMCOMMON_INCLUDE_COMMON_EXCEPTION_SERVICE_PROCESSOR_NOT_FOUND_H_
#define LIB_LIBDMCOMMON_INCLUDE_COMMON_EXCEPTION_SERVICE_PROCESSOR_NOT_FOUND_H_

#include <stdexcept>
#include <string>
#include "ara/core/string.h"

namespace ara
{
namespace diag
{
namespace common
{
namespace exception
{

/**
 * \brief Exception to signal that no service processor could be found for a given SID.
 */
class ServiceProcessorNotFound : public std::runtime_error
{
public:
    /**
     * \brief Constructor if ServiceProcessorNotFound exception.
     *
     * \param sid For this service ID no service processor was found.
     * \param class_name The name of the service processor.
     */
    ServiceProcessorNotFound(uint8_t sid, const ara::core::String& class_name)
        : std::runtime_error("No Service Processor of type '" + std::string{class_name.c_str()} + "' found for SID "
            + std::to_string(static_cast<unsigned>(sid)))
    { }
};

} /* namespace exception */
} /* namespace common */
} /* namespace diag */
} /* namespace ara */

#endif /* LIB_LIBDMCOMMON_INCLUDE_COMMON_EXCEPTION_SERVICE_PROCESSOR_NOT_FOUND_H_ */
