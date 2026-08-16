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

#ifndef SOURCE_DEM_TYPES_STD_TYPES_H_
#define SOURCE_DEM_TYPES_STD_TYPES_H_

#include <bitset>

namespace ara
{
namespace diag
{
namespace dem
{

typedef uint32_t EventIdType;
typedef uint32_t OperationCycleIdType;

typedef uint32_t DtcType;

typedef enum
{
    DEM_DEBOUNCE_STATUS_FREEZE,
    DEM_DEBOUNCE_STATUS_RESET
} DebounceResetStatusType;

typedef enum
{
    COUNTER_BASED,
    TIMER_BASED,
    NO_DEBOUNCE
} DemDebounceAlgorithmType;

typedef struct
{
    int16_t counter_failed_threshold_;
    int16_t counter_passed_threshold_;
    int8_t decrement_step_size_;
    int8_t increment_step_size_;
    int8_t counter_jump_down_value_;
    int8_t counter_jump_up_value_;
    bool counter_jump_down_;
    bool counter_jump_up_;
} CounterBasedParams;

typedef int TimeValueType; /* ToDo change time value type */

/// @brief Timer based debounce algorithm params
typedef struct
{
    TimeValueType time_passed_threshold_;
    TimeValueType time_failed_threshold_;
} TimeBasedParams;

/// @brief This enum defines the possible triggers when a DTC shall be written into memory
enum DiagnosticMemoryEntryStorageTriggerEnum
{
    CONFIRMED,
    FDC_THRESHOLD,
    PENDING,
    TEST_FAILED
};

/*
 * Following types should be defined when functionality is addded
 *
 *	IndicatorIdType (SWS_DM_00221)
 *	ConditionIdType
 *	DTCOriginType
 */

} /* namespace dem */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DEM_TYPES_STD_TYPES_H_
