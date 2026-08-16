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

#include "utils.h"
#include <stdlib.h>
#include <unistd.h>
#include <time.h>

struct Params getParamsFromArgs(int argc, char* argv[])
{
    struct Params params = {0, Enabled};
    int option;
    while ((option = getopt(argc, argv, "d:q")) != -1) {
        switch (option) {
        case 'd':
            params.delay = atoi(optarg);
            break;
        case 'q':
            params.logMode = Quiet;
            break;
        default:
            break;
        }
    }
    return params;
}

void waitMilliSecs(int timeInMsecs)
{
    static const int msecToNsec = 1000 * 1000;
    int secs = timeInMsecs / 1000;
    int msecs = timeInMsecs % 1000;
    struct timespec delay;
    delay.tv_sec = secs;
    delay.tv_nsec = msecToNsec * msecs;
    (void)nanosleep(&delay, NULL);
}
