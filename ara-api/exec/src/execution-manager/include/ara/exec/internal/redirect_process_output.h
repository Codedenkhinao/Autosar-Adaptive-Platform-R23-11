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

#ifndef ARA_EXEC_INTERNAL_REDIRECT_PROCESS_OUTPUT_H_
#define ARA_EXEC_INTERNAL_REDIRECT_PROCESS_OUTPUT_H_

#include "ara/exec/internal/posix_interface.h"

#include <memory>

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief Checks if the process output is redirected to a file.
/// @return True if it is redirected.
bool IsRedirectionEnabled();

/// @brief Redirects the running process terminal output
///
/// This call will call mkdir to create /var/redirected if it doesn't exist,
/// then it calls dup2 to replace the stdout and stderr descriptors with a
/// file descriptor to /var/redirected/<fileName> opened with a call to
/// open.
///
/// @param fileName output file name
void RedirectProcessOutput(const char* const fileName,
    std::shared_ptr<POSIXInterface> posix = std::make_shared<POSIXInterface>());

/// @brief Reverts the redirection of the process output if it was redirected.
void RevertRedirection();

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_REDIRECT_PROCESS_OUTPUT_H_
