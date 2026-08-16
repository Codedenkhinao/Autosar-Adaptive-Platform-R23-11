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

#ifndef LIB_LIBDMCOMMON_INCLUDE_COMMON_EXCEPTION_NRC_EXCEPTION_H_
#define LIB_LIBDMCOMMON_INCLUDE_COMMON_EXCEPTION_NRC_EXCEPTION_H_

#include <exception>
#include <string>

#include "ara/com/exception.h"
#include "uds/uds_error_code.h"

namespace ara
{
namespace diag
{
namespace exception
{

/**
 * \brief Abstract base class for all exceptions related to calls that set the errno variable.
 */
class NrcException : public std::exception
{
private:
    /**
     * \brief negative return code from Uds spec.
     */
    ara::diag::uds::UdsNegativeResponseCode nrc_;

    /**
     * \brief holds the message for the exception.
     */
    ara::core::String message_;

public:
    /**
     * \brief Gets the error number (errno) recorded in this exception.
     *
     * \returns the errno set in this exception.
     */
    ara::diag::uds::UdsNegativeResponseCode GetNrc() const
    {
        return nrc_;
    }

    /**
     * \brief Construct a new ErrnoExcpetion and record the error message for the given errno.
     *
     * \param nrc The C errno that has occurred.
     */
    explicit NrcException(const ara::diag::uds::UdsNegativeResponseCode nrc)
        : nrc_(nrc)
    {
        message_ = "NRC Error (" + std::to_string(static_cast<unsigned>(nrc)) + ")";
    }

    /**
     * \brief Returns a null terminated character sequence that may be used to identify the exception.
     */
    const char* what() const noexcept override
    {
        return message_.c_str();
    }
};

class ApplicationErrorHelper
{
public:
    inline static ara::diag::uds::UdsNegativeResponseCode extractNRC(ara::com::ApplicationErrorException& e)
    {
        std::string msg = e.what();
        std::string errorCodeStr = "ErrorCode: ";
        std::size_t pos = msg.find(errorCodeStr);
        std::string codeStr = msg.substr(pos + errorCodeStr.length());
        uint8_t codeInt = std::stoi(codeStr);
        return static_cast<ara::diag::uds::UdsNegativeResponseCode>(codeInt);
    }
};

} /* namespace exception */
} /* namespace diag */
} /* namespace ara */

#endif /* LIB_LIBDMCOMMON_INCLUDE_COMMON_EXCEPTION_NRC_EXCEPTION_H_ */
