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

#include "ara/core/abort.h"

#include "gtest/gtest.h"

#include <csignal>
#include <csetjmp>
#include <iostream>

static struct sigaction g_originalHandler;
static volatile std::sig_atomic_t g_gotSigAbort;

static bool g_enteredAbortHandler;

static std::jmp_buf g_jmpbuf;

// ----

constexpr bool DEBUG = false;

template <typename... Args>
static void xtrace(Args const&... args)
{
    if (DEBUG) {
        std::cerr << "ABORT TEST: ";
        using expander = int[];
        static_cast<void>(expander{0, (static_cast<void>(std::cerr << args), 0)...});
        std::cerr << "\n";
    }
}

// ----

static void sigabrtHandler(int signo)
{
    static_cast<void>(signo);
    xtrace("caught SIGABRT");

    g_gotSigAbort = 1;
    std::longjmp(g_jmpbuf, 1);
}

static void MyHandler() noexcept
{
    xtrace("entering ", __func__);

    g_enteredAbortHandler = true;

    xtrace("exiting ", __func__);
}

TEST(AbortTest, CustomAbortHandler_AbortSignalIsRaised)
{
    ara::core::AbortHandler oldHandler = ara::core::SetAbortHandler(MyHandler);
    static_cast<void>(oldHandler);

    xtrace("start");
    if (setjmp(g_jmpbuf) == 0) {
        xtrace("setting up setjmp");

        struct sigaction act
        { };
        act.sa_handler = sigabrtHandler;
        sigaction(SIGABRT, &act, &g_originalHandler);

        xtrace("calling Abort...");
        ara::core::Abort("foobar");

        // never reached, unless no SIGABRT is raised/caught
        xtrace("returned from Abort?!?");
    } else {
        xtrace("returned from signal handler via longjmp");
    }
    xtrace("end");

    sigaction(SIGABRT, &g_originalHandler, nullptr);

    EXPECT_TRUE(g_enteredAbortHandler);
    EXPECT_EQ(g_gotSigAbort, 1);
}
