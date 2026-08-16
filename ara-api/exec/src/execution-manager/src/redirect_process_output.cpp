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

#include "ara/exec/internal/redirect_process_output.h"
#include "ara/exec/internal/logger.h"
#include "ara/exec/internal/constant.h"

#include <cstring>
#include <string>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

namespace ara
{
namespace exec
{
namespace internal
{

namespace
{
ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger
        = ara::log::CreateLogger("RDRT", "Redirect Process Output", ara::exec::internal::kLogLevel);
    return logger;
}

static int stdOutFD = -1;
static int stdErrFD = -1;
constexpr std::uint8_t kFailed = -1;
}  // namespace

static constexpr auto kEnvironmentVar = "REDIRECT_TERMINAL";

bool IsRedirectionEnabled()
{
    auto val = getenv(kEnvironmentVar);
    return val == nullptr || strcasecmp(val, "true") == 0 || std::strcmp(val, "1") == 0;
}

void RedirectProcessOutput(const char* const fileName, std::shared_ptr<POSIXInterface> posix_)
{
    static bool redirectionEnabled = IsRedirectionEnabled();
    if (!redirectionEnabled) {
        return;
    }
    if (fileName == nullptr || std::strlen(fileName) < 1) {
        return;
    }
    mkdir(kOutputDirectory, S_IRWXU);
    ara::core::String outputFile{kOutputDirectory};
    outputFile += '/';
    outputFile += fileName;
    int fd = open(outputFile.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, S_IRUSR | S_IWUSR);
    bool isError = false;

    stdOutFD = posix_->dup(STDOUT_FILENO);
    stdErrFD = posix_->dup(STDOUT_FILENO);

    if (stdOutFD == kFailed || stdErrFD == kFailed) {
        isError = true;
    }
    if (posix_->dup2(fd, STDOUT_FILENO) == kFailed) {
        isError = true;
    }
    if (posix_->dup2(fd, STDERR_FILENO) == kFailed) {
        isError = true;
    }
    ara::core::String inputFile(fileName);
    if (not isError) {
        GetLogger().LogInfo() << "Output of" << '\'' + inputFile.c_str() + '\'' << "file has been redirected to"
                              << '\'' + outputFile.c_str() + '\'';
    } else {
        GetLogger().LogError() << "Output of" << '\'' + inputFile.c_str() + '\'' << "file has NOT been redirected to"
                               << '\'' + outputFile.c_str() + '\'';
    }
}

void RevertRedirection()
{
    if (IsRedirectionEnabled()) {
        dup2(stdOutFD, STDOUT_FILENO);
        dup2(stdErrFD, STDERR_FILENO);
        close(stdOutFD);
        close(stdErrFD);
    }
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
