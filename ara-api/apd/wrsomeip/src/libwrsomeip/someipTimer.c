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

/*
DESCRIPTION
This file implements a simple timer interface without using signals.
Each timer has a background thread that is used to call the user specified
handler routine whenever a timeout occurs.
Timer handler is called in a new thread (deferred execution).
The current implementation does not check if the handler execution exceeds the
timer period/timeout value !
*/

/* includes */

#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>

#include <wrsomeip/someipUtil.h>
#include <wrsomeip/someipTimer.h>
#include <wrsomeip/someipLogger.h>

/* defines */

#ifdef SOMEIP_TIMER_DBG_ON

#    define SOMEIP_TIMER_DBG_API 0x00000001
#    define SOMEIP_TIMER_DBG_THREAD 0x00000002
#    define SOMEIP_TIMER_DBG_OP 0x00000004
#    define SOMEIP_TIMER_DBG_STATE 0x00000008
#    define SOMEIP_TIMER_DBG_SYNC 0x00000010
#    define SOMEIP_TIMER_DBG_ALL 0xffffffff
#    define SOMEIP_TIMER_DBG_OFF 0x00000000

LOCAL uint32_t someipTimerDbgMask = SOMEIP_TIMER_DBG_API | SOMEIP_TIMER_DBG_THREAD | SOMEIP_TIMER_DBG_OP
    | SOMEIP_TIMER_DBG_STATE | SOMEIP_TIMER_DBG_SYNC;

#    define SOMEIP_DBG(mask, string, ...)                            \
        if ((someipTimerDbgMask & mask) != SOMEIP_TIMER_DBG_OFF) {   \
            someip_logger_wrapper(LOG_DEBUG, string, ##__VA_ARGS__); \
        }
#else /* SOMEIP_TIMER_DBG_ON */
#    define SOMEIP_DBG(mask, string, ...)
#endif /* SOMEIP_TIMER_DBG_ON */

/* locals */

/* forward declarations */

LOCAL int timeGet(struct timespec* time);
LOCAL void timespecMsecAdd(struct timespec* time, uint32_t msec);
LOCAL void timespecSub(struct timespec* time1, struct timespec* time2, uint32_t* msec);

LOCAL int timerRearm(SOMEIP_TIMER* pTimer);
LOCAL void timerFree(SOMEIP_TIMER* pTimer);
LOCAL void timerOpIdWait(SOMEIP_TIMER* pTimer, uint32_t opId);
LOCAL uint32_t timerNopWait(SOMEIP_TIMER* pTimer);
LOCAL BOOL timerProcessOp(SOMEIP_TIMER* pTimer);
LOCAL void timerProcessState(SOMEIP_TIMER* pTimer);
LOCAL void* timerHandlerWrapper(void* arg);
LOCAL void timerThreadCreate(SOMEIP_TIMER* pTimer);
LOCAL void* timerMainThread(void* arg);

/*******************************************************************************
 *
 * timeGet - get current CLOCK_MONOTONIC clock time
 *
 * This routine returns the current CLOCK_MONOTONIC clock time value.
 *
 * RETURNS: 0 on success, or -1 for failure
 *
 * ERRNO: N/A
 *
 * SEE ALSO: clock_gettime()
 */

LOCAL int timeGet(struct timespec* time)
{
    int rc;

    rc = clock_gettime(CLOCK_MONOTONIC, time);
    if (rc != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer - failed to get current time, errno %d", errnoGet());
    }

    return rc;
}

/*******************************************************************************
 *
 * timespecMsecAdd - add a millisecond value to a timespec structure
 *
 * This routine adds <msec> milliseconds to <time> timespec parameter.
 *
 * RETURNS: N/A
 *
 * ERRNO: N/A
 *
 */

LOCAL void timespecMsecAdd(struct timespec* time, uint32_t msec)
{
    uint32_t sec;
    uint64_t nsec;

    sec = msec / 1000;
    nsec = (msec % 1000) * 1000000;

    time->tv_sec = time->tv_sec + sec;
    time->tv_nsec = time->tv_nsec + (long)nsec;

    if (time->tv_nsec >= 1000000000) {
        time->tv_sec++;
        time->tv_nsec -= 1000000000;
    }
}

/*******************************************************************************
 *
 * timespecSub - subtract one timespec structure from another
 *
 * This routine subtracts <time2> timespec from <time1> timespec and returns the
 * difference in milliseconds in the msec parameter. If <time2> is not after
 * <time1> the returned value in <msec> is zero.
 *
 * RETURNS: N/A
 *
 * ERRNO: N/A
 *
 */

LOCAL void timespecSub(struct timespec* time1, struct timespec* time2, uint32_t* msec)
{

    /* check if time2 is after time1 */

    if ((time2->tv_sec < time1->tv_sec) || ((time2->tv_sec == time1->tv_sec) && (time2->tv_nsec < time1->tv_nsec))) {
        *msec = 0;
    }

    *msec = (uint32_t)(time2->tv_sec - time1->tv_sec) * 1000;
    if (time2->tv_nsec > time1->tv_nsec) {
        *msec += (time2->tv_nsec - time1->tv_nsec) / 1000000;
    } else {
        *msec -= 1000;
        *msec += (1000000000 + time2->tv_nsec - time1->tv_nsec) / 1000000;
    }
}

/*******************************************************************************
 *
 * timerOpIdWait - wait for the background thread to complete an operation
 *
 * This routine blocks until a specific operation is complete. When the
 * routine returns, the timer mutex is in unlocked state.
 *
 * RETURNS: N/A
 *
 * ERRNO: N/A
 *
 * SEE ALSO: timerNopWait()
 */

LOCAL void timerOpIdWait(SOMEIP_TIMER* pTimer, uint32_t opId)
{
    (void)pthread_mutex_lock(&pTimer->mutex);
    while (pTimer->opId == opId) {
        SOMEIP_DBG(SOMEIP_TIMER_DBG_SYNC, "Timer %p - wait for opId %u", pTimer, opId);
        (void)pthread_cond_wait(&pTimer->ackOpCond, &pTimer->mutex);
    }
    (void)pthread_mutex_unlock(&pTimer->mutex);
}

/*******************************************************************************
 *
 * timerNopWait - wait for the background thread to be ready for a new operation
 *
 * This routine waits until any previous operation is complete. When the
 * routine returns, the timer mutex is in locked state.
 *
 * RETURNS: current operation identifier
 *
 * ERRNO: N/A
 *
 * SEE ALSO: timerOpIdWait()
 */

LOCAL uint32_t timerNopWait(SOMEIP_TIMER* pTimer)
{
    (void)pthread_mutex_lock(&pTimer->mutex);
    while (pTimer->op != TIMER_OP_NOP) {
        SOMEIP_DBG(SOMEIP_TIMER_DBG_SYNC, "Timer %p - wait for TIMER_OP_NOP", pTimer);
        (void)pthread_cond_wait(&pTimer->ackOpCond, &pTimer->mutex);
    }
    return pTimer->opId;
}

/*******************************************************************************
 *
 * timerProcessOp - process timer operation
 *
 * This function handles timer operations.
 *
 * RETURNS: True if the TIMER_OP_DESTROY was issued, False otherwise
 *
 * ERRNO: N/A
 *
 * SEE ALSO: timerProcessState()
 */

LOCAL BOOL timerProcessOp(SOMEIP_TIMER* pTimer)
{
    BOOL alive;

    alive = TRUE;

    switch (pTimer->op) {
    case TIMER_OP_NOP:
        SOMEIP_DBG(SOMEIP_TIMER_DBG_OP,
            "Timer %p - "
            "TIMER_OP_NOP op",
            pTimer);
        break;
    case TIMER_OP_SET:
        SOMEIP_DBG(SOMEIP_TIMER_DBG_OP,
            "Timer %p - "
            "TIMER_OP_SET op, timeout %u msec",
            pTimer,
            pTimer->msecTimeout);

        /* timeout set to 0 means timer is canceled */

        if (pTimer->msecTimeout == 0) {
            pTimer->state = TIMER_STATE_INIT;
        } else {
            (void)timerRearm(pTimer);
            pTimer->state = TIMER_STATE_RUNNING;
        }
        break;
    case TIMER_OP_DESTROY:
        SOMEIP_DBG(SOMEIP_TIMER_DBG_OP,
            "Timer %p - "
            "TIMER_OP_DESTROY op",
            pTimer);

        alive = FALSE;
        break;
    default:
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer %p - unknown op", pTimer);
        break;
    } /* end switch (pTimer->op) */

    /* if an operation was handled, signal and unblock any blocked clients */

    if (pTimer->op != TIMER_OP_NOP) {
        pTimer->op = TIMER_OP_NOP;
        pTimer->opId++;

        /*
         * use pthread_cond_broadcast because timerNopWait() and timerOpIdWait()
         * have different waiting conditions
         */

        pthread_cond_broadcast(&pTimer->ackOpCond);
    }

    return alive;
}

/*******************************************************************************
 *
 * timerProcessState - process timer state
 *
 * This function implementes the state machine needed to emulate timer behavior.
 *
 * RETURNS: N/A
 *
 * ERRNO: N/A
 *
 * SEE ALSO: timerProcessOp()
 */

LOCAL void timerProcessState(SOMEIP_TIMER* pTimer)
{
    int rc;

    switch (pTimer->state) {
    case TIMER_STATE_INIT:
        SOMEIP_DBG(SOMEIP_TIMER_DBG_STATE,
            "Timer %p - "
            "TIMER_STATE_INIT state",
            pTimer);

        /* in TIMER_STATE_INIT phase wait forever */

        (void)pthread_cond_wait(&pTimer->newOpCond, &pTimer->mutex);
        break;
    case TIMER_STATE_RUNNING:
        SOMEIP_DBG(SOMEIP_TIMER_DBG_STATE,
            "Timer %p - "
            "TIMER_STATE_RUNNING state, timeout %u msec",
            pTimer,
            pTimer->msecTimeout);

        rc = pthread_cond_timedwait(&pTimer->newOpCond, &pTimer->mutex, &pTimer->setTime);
        if (pTimer->op != TIMER_OP_NOP) {
            /* handle new op in timerProcessOp() */

            break;
        }
        if (rc == ETIMEDOUT) {
            (void)timerRearm(pTimer);

            SOMEIP_DBG(SOMEIP_TIMER_DBG_STATE,
                "Timer %p - "
                "call handler %p",
                pTimer,
                pTimer->handler);

            timerThreadCreate(pTimer);
        }
        break;
    default:
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer %p - unknown state", pTimer);
        break;
    } /* end switch (pTimer->state)*/
}

/*******************************************************************************
 *
 * timerHandlerWrapper - timer handler wrapper routine
 *
 * This routine is a simple wrapper for the timer handler function.
 *
 * RETURNS: NULL
 *
 * ERRNO: N/A
 */

LOCAL void* timerHandlerWrapper(void* arg)
{
    SOMEIP_TIMER* pTimer;

    pTimer = arg;
    pTimer->handler(pTimer, pTimer->arg);

    (void)pthread_mutex_lock(&pTimer->mutex);
    pTimer->threadCount--;
    (void)pthread_cond_signal(&pTimer->threadCond);
    (void)pthread_mutex_unlock(&pTimer->mutex);

    (void)pthread_exit(NULL);

    /* not reached */
    return NULL;
}

/*******************************************************************************
 *
 * timerThreadCreate - create thread that will execute handler
 *
 * This routine creates a thread that will execute the timer handler function.
 *
 * RETURNS: N/A
 *
 * ERRNO: N/A
 *
 * SEE ALSO: timerCreate()
 */

LOCAL void timerThreadCreate(SOMEIP_TIMER* pTimer)
{
    pthread_t thread;

    int tstatus = someipThreadCreate(&thread, &timerHandlerWrapper, pTimer, "sipTmrWrp");
    if (tstatus != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer %p - failed to create handler thread, err: %d", pTimer, tstatus);
        return;
    }

    pTimer->threadCount++;

    tstatus = pthread_detach(thread);
    if (tstatus != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer %p - failed to detach handler thread, err: %d", pTimer, tstatus);
    }
}

/*******************************************************************************
 *
 * timerThreadFunc - timer main thread
 *
 * Timer main thread routine.
 *
 * RETURNS: N/A
 *
 * ERRNO: N/A
 *
 * SEE ALSO: timerCreate()
 */

LOCAL void* timerMainThread(void* arg)
{
    SOMEIP_TIMER* pTimer;

    pTimer = arg;

    SOMEIP_DBG(SOMEIP_TIMER_DBG_THREAD, "Timer %p - thread started", pTimer);

    (void)pthread_mutex_lock(&pTimer->mutex);
    while (timerProcessOp(pTimer)) {
        timerProcessState(pTimer);
    }
    (void)pthread_mutex_unlock(&pTimer->mutex);

    /* wait for all handler threads */

    (void)pthread_mutex_lock(&pTimer->mutex);
    while (pTimer->threadCount != 0) {
        SOMEIP_DBG(SOMEIP_TIMER_DBG_THREAD, "Timer %p - waiting %u threads", pTimer, pTimer->threadCount);
        (void)pthread_cond_wait(&pTimer->threadCond, &pTimer->mutex);
    }
    (void)pthread_mutex_unlock(&pTimer->mutex);

    SOMEIP_DBG(SOMEIP_TIMER_DBG_THREAD, "Timer %p - thread done", pTimer);

    timerFree(pTimer);
    (void)pthread_exit(NULL);

    /* not reached */

    return NULL;
}

/*******************************************************************************
 *
 * timerRearm - rearm timer
 *
 * This routine tries to rearm a timer, if it fails it will disarm the timer.
 *
 * RETURNS: 0 on success, or -1 for failure
 *
 * ERRNO: N/A
 *
 */

LOCAL int timerRearm(SOMEIP_TIMER* pTimer)
{
    int rc;

    rc = timeGet(&pTimer->setTime);
    if (rc != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer %p - failed to rearm", pTimer);

        pTimer->state = TIMER_STATE_INIT;
        return rc;
    }

    pTimer->state = TIMER_STATE_RUNNING;
    timespecMsecAdd(&pTimer->setTime, pTimer->msecTimeout);

    return 0;
}

/*******************************************************************************
 *
 * timerFree - free timer resources
 *
 * This routine frees all the resources used by a timer.
 *
 * RETURNS: N/A
 *
 * ERRNO: N/A
 *
 * SEE ALSO: timerDelete(), timerCreate()
 */

LOCAL void timerFree(SOMEIP_TIMER* pTimer)
{
    (void)pthread_cond_destroy(&pTimer->newOpCond);
    (void)pthread_cond_destroy(&pTimer->ackOpCond);
    (void)pthread_cond_destroy(&pTimer->threadCond);
    (void)pthread_mutex_destroy(&pTimer->mutex);
    free(pTimer);
}

/*******************************************************************************
 *
 * timerCreate - create a timer
 *
 * This routine creates a CLOCK_MONOTONIC timer using pthreads and
 * pthread_cond_timedwait(). Initially, the timer is disarmed.
 *
 * RETURNS: pointer to the new timer, or NULL in case of failure.
 *
 * ERRNO: N/A
 *
 * SEE ALSO: timerDelete()
 */

SOMEIP_TIMER* timerCreate(void)
{
    pthread_condattr_t cattr;
    SOMEIP_TIMER* pTimer;
    int rc;

    pTimer = (SOMEIP_TIMER*)calloc(1, sizeof(SOMEIP_TIMER));
    if (pTimer == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer - failed to allocate memory");
        return NULL;
    }

    pTimer->state = TIMER_STATE_INIT;
    pTimer->op = TIMER_OP_NOP;

    rc = pthread_mutex_init(&pTimer->mutex, NULL);
    if (rc != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer - failed to initialize mutex, err: %d", rc);
        goto outAlloc;
    }

    rc = pthread_condattr_init(&cattr);
    if (rc != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer - failed to initialize condition attribute, err: %d", rc);
        goto outMutex;
    }

    rc = pthread_condattr_setclock(&cattr, CLOCK_MONOTONIC);
    if (rc != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer - failed to set condition clock attribute, err: %d", rc);
        (void)pthread_condattr_destroy(&cattr);
        goto outMutex;
    }

    rc = pthread_cond_init(&pTimer->newOpCond, &cattr);
    if (rc != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer - failed to initialize condition, err: %d", rc);
        (void)pthread_condattr_destroy(&cattr);
        goto outMutex;
    }

    (void)pthread_condattr_destroy(&cattr);

    rc = pthread_cond_init(&pTimer->ackOpCond, NULL);
    if (rc != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer - failed to initialize condition, err: %d", rc);
        goto outNewOpCond;
    }

    rc = pthread_cond_init(&pTimer->threadCond, NULL);
    if (rc != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer - failed to initialize condition, err: %d", rc);
        goto outAckOpCond;
    }

    rc = someipThreadCreate(&pTimer->thread, &timerMainThread, pTimer, "sipTmr");
    if (rc != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer - failed to create thread, err: %d", rc);
        goto outThreadCond;
    }

    SOMEIP_DBG(SOMEIP_TIMER_DBG_API, "Timer %p - created", pTimer);
    return pTimer;

outThreadCond:
    (void)pthread_cond_destroy(&pTimer->threadCond);
outAckOpCond:
    (void)pthread_cond_destroy(&pTimer->ackOpCond);
outNewOpCond:
    (void)pthread_cond_destroy(&pTimer->newOpCond);
outMutex:
    (void)pthread_mutex_destroy(&pTimer->mutex);
outAlloc:
    free(pTimer);
    return NULL;
}

/*******************************************************************************
 *
 * timerDelete - remove a timer
 *
 * This routine removes a timer.
 * If this routine is called from the timer handler it will return imediately,
 * and the cleanup of resouces will be performed when the timer thread
 * finishes. No timer routines should be called timerDelete, any such calls will
 * have an undefined behaviour.
 *
 * RETURNS: 0 for success, or -1 for failure.
 *
 * ERRNO: N/A
 *
 * SEE ALSO: timerCreate(), timerConnect()
 */

int timerDelete(SOMEIP_TIMER* pTimer)
{
    int rc;
    pthread_t thread;

    SOMEIP_DBG(SOMEIP_TIMER_DBG_API, "Timer %p - delete", pTimer);

    (void)timerNopWait(pTimer);

    pTimer->op = TIMER_OP_DESTROY;
    thread = pTimer->thread;

    (void)pthread_cond_signal(&pTimer->newOpCond);
    (void)pthread_mutex_unlock(&pTimer->mutex);

    rc = pthread_join(thread, NULL);
    if (rc != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Timer - failed to join thread, err: %d", rc);
    }

    return rc;
}

/*******************************************************************************
 *
 * timerSetTime - set the timeout (in msec) and arm timer
 *
 * This routine sets the timer timeout, thus arming the timer.
 * If the timer is already armed, this call resets the time until the next
 * expiration.  If <msecTimeout> timeout is zero, the timer is disarmed.
 *
 * RETURNS: 0 for success, or -1 for failure.
 *
 * ERRNO: N/A
 *
 * SEE ALSO: timerGetTime(), timerThreadFunc()
 */

int timerSetTime(SOMEIP_TIMER* pTimer, uint32_t msecTimeout)
{
    uint32_t opId;

    SOMEIP_DBG(SOMEIP_TIMER_DBG_API, "Timer %p - set to %u msec", pTimer, msecTimeout);

    opId = timerNopWait(pTimer);

    pTimer->msecTimeout = msecTimeout;
    pTimer->op = TIMER_OP_SET;

    (void)pthread_cond_signal(&pTimer->newOpCond);
    (void)pthread_mutex_unlock(&pTimer->mutex);

    (void)timerOpIdWait(pTimer, opId);

    return 0;
}

/*******************************************************************************
 *
 * timerGetTime - get the remaining time before timer expiration (in msec)
 *
 * This routine returns the remaining time in msec for a timer.
 * Sets <msecRem> output parameter to:
 *   - 0 if the timer is disarmed.
 *   - remaining time (in msec) until timer expires.
 *
 * RETURNS: 0 for success, or -1 for failure.
 *
 * ERRNO: N/A
 *
 * SEE ALSO: timerSetTime()
 */

int timerGetTime(SOMEIP_TIMER* pTimer, uint32_t* msecRem)
{
    struct timespec curTime;
    struct timespec setTime;
    int rc;

    (void)pthread_mutex_lock(&pTimer->mutex);

    if (pTimer->state != TIMER_STATE_RUNNING) {
        *msecRem = 0;
        (void)pthread_mutex_unlock(&pTimer->mutex);
        return 0;
    }
    setTime = pTimer->setTime;

    (void)pthread_mutex_unlock(&pTimer->mutex);

    rc = timeGet(&curTime);
    if (rc == 0) {
        timespecSub(&curTime, &setTime, msecRem);
    }

    return rc;
}

/*******************************************************************************
 *
 * timerConnect - connect a user routine to the timer
 *
 * This routine sets the specified <routine> to be invoked with <arg> when
 * a timeout occurs.
 *
 * RETURNS: 0 for success, or -1 for failure.
 *
 * ERRNO: N/A
 *
 * SEE ALSO: timerCreate(), timerThreadFunc()
 */

void timerConnect(SOMEIP_TIMER* pTimer, SOMEIP_TIMER_CONNECT_FUNC routine, void* arg)
{
    SOMEIP_DBG(SOMEIP_TIMER_DBG_API, "Timer %p - connect to handler %p", pTimer, routine);

    (void)pthread_mutex_lock(&pTimer->mutex);

    pTimer->handler = routine;
    pTimer->arg = arg;

    (void)pthread_mutex_unlock(&pTimer->mutex);
}

/*******************************************************************************
 *
 * timerCancel - cancel a timer
 *
 * This routine disarms a timer.
 *
 * RETURNS: 0 for success, or -1 for failure.
 *
 * ERRNO: N/A
 *
 * SEE ALSO: timerSetTime(), timerThreadFunc()
 */

int timerCancel(SOMEIP_TIMER* pTimer)
{
    SOMEIP_DBG(SOMEIP_TIMER_DBG_API, "Timer %p - cancel", pTimer);

    return timerSetTime(pTimer, 0);
}
