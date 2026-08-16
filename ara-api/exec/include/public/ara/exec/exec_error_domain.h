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
 * @file
 */

#ifndef ARA_EXEC_EXEC_ERROR_DOMAIN_H_
#define ARA_EXEC_EXEC_ERROR_DOMAIN_H_

#include "ara/core/error_domain.h"
#include "ara/core/error_code.h"
#include "ara/core/exception.h"

namespace ara
{
namespace exec
{

/**
 * @brief Defines an enumeration class for the Execution Management error codes.
 *
 * @uptrace{SWS_EM_02281, 2f237c1dee8bd6122c11404f4b181205a6dbb284}
 */
enum class ExecErrc : ara::core::ErrorDomain::CodeType
{
    kGeneralError = 1,  ///< Some unspecified error occurred
    kCommunicationError = 3,  ///< Communication error occurred
    kMetaModelError = 4,  ///< Wrong meta model identifier passed to a function
    kCancelled = 5,  ///< Transition to the requested Function Group state was cancelled by a newer request
    kFailed = 6,  ///< Requested operation could not be performed
    kFailedUnexpectedTerminationOnEnter = 8,  ///< Unexpected Termination during transition in Process of
                                              ///< target Function Group State happened
    kInvalidTransition = 9,  ///<  Transition invalid (e.g. to Terminating when already in Terminating state)
    kAlreadyInState = 10,  ///< Transition to the requested Function Group state failed
                           ///< because it is already in requested state
    kInTransitionToSameState = 11,  ///< Transition to the requested Function Group state failed because transition to
                                    ///< requested state is already in progress
    kNoTimeStamp = 12,  ///< DeterministicClient time stamp information is not available
    kCycleOverrun = 13,  ///< Deterministic activation cycle time exceeded
    kIntegrityOrAuthenticityCheckFailed = 14  ///< Integrity or authenticity check for a Process to be spawned
                                              ///< in the requested FunctionGroup state failed
};

/**
 * @brief Defines a class for exceptions to be thrown by the Execution Management.
 *
 * @uptrace{SWS_EM_02282, 2bb37ddb47946ef2dba938eb36ac5b7eda3d1562}
 */
class ExecException : public ara::core::Exception
{
public:
    /**
     * @brief Constructs a new ExecException object containing an error code
     * @param[in] errorCode The error code.
     *
     * @uptrace{SWS_EM_02283, d071b2afbbf9544313497c2c7141e5b4507520c9}
     */
    explicit ExecException(ara::core::ErrorCode errorCode) noexcept;
};

/**
 * @brief Defines a class representing the Execution Management error domain.
 *
 * @uptrace{SWS_EM_02284, a256976386a0ddc5dd2ec58b074d0422c972122c}
 * @domainid{0x8000'0000'0000'0202ULL}
 */
class ExecErrorDomain final : public ara::core::ErrorDomain
{
    /**
     * @brief Key ID for Execution Management error domain.
     */
    static constexpr ErrorDomain::IdType kId{0x8000000000000202ULL};

public:
    using Errc = ExecErrc;
    using Exception = ExecException;

    /**
     * @brief Constructs a new ExecErrorDomain object
     *
     * @uptrace{SWS_EM_02286, 91c37ab1c8ee61c8b4e316ebf758ab1a2872f21c}
     */
    ExecErrorDomain() noexcept;

    /**
     * @brief Returns a string constant associated with ExecErrorDomain
     * @returns "Exec".
     *
     * @uptrace{SWS_EM_02287, cd32bae946856a1285e3fd0722cc8f1333d9b9fd}
     */
    const char* Name() const noexcept override;

    /**
     * @brief Returns the message associated with errorCode.
     * @param[in] errorCode The error code number.
     * @returns The message associated with the error code.
     *
     * @uptrace{SWS_EM_02288, 01204460a7669c52f75f0434315a391df9567d07}
     */
    const char* Message(CodeType errorCode) const noexcept override;

    /**
     * @brief Creates a new instance of ExecException from errorCode and throws it as a C++ exception.
     * @param[in] errorCode The error to throw.
     *
     * @uptrace{SWS_EM_02289, 64777c591498a5dd4f8e563a63fda8a887822e93}
     */
    [[noreturn]] void ThrowAsException(const ara::core::ErrorCode& errorCode) const noexcept(false) override;
};

/**
 * @brief Returns a reference to the global ExecErrorDomain object.
 * @returns Return a reference to the global ExecErrorDomain object.
 *
 * @uptrace{SWS_EM_02290, ba312dbea1f059b942b1a8ec111c1da8b1d7e994}
 */
const ara::core::ErrorDomain& GetExecErrorDomain() noexcept;

/**
 * @brief Creates an instance of ErrorCode.
 *
 * @param[in] code Error code number.
 * @param[in] data Vendor defined data associated with the error.
 * @returns An ErrorCode object.
 *
 * @uptrace{SWS_EM_02291, e4daf74b12b98974bd53824456737cdf7967c238}
 * @uptrace{SWS_EM_02547, a0ed92eae9c9a6d7f1d013909e9eebf955f62086}
 * @uptrace{SWS_EM_02548, 4c54055e724dfd9993adf1931ea04b6077ea7538}
 */
ara::core::ErrorCode MakeErrorCode(ara::exec::ExecErrc code, ara::core::ErrorDomain::SupportDataType data) noexcept;

}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_EXEC_ERROR_DOMAIN_H_
