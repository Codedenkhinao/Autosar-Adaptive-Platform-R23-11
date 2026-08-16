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

#ifndef SRC_DEM_EVENTS_EVENT_RELATED_DATA_DIAGNOSTIC_FREEZE_FRAME_H_
#define SRC_DEM_EVENTS_EVENT_RELATED_DATA_DIAGNOSTIC_FREEZE_FRAME_H_

#include "ara/core/map.h"
#include "ara/core/vector.h"
#include "ara/log/logger.h"

#include "dem/config/did_configuration.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace eventdata
{

enum class RecordTriggerEnum
{
    CONFIRMED = 0,
    FDC_THRESHOLD = 1,
    PENDING = 2,
    TEST_FAILED = 3
};

/// @brief DiagnosticFreezeFrame class implements a diagnostic freeze frame
///
/// @uptrace{SWS_DM_00153}
class DiagnosticFreezeFrame
{
public:
    using Ptr = std::shared_ptr<DiagnosticFreezeFrame>;

    DiagnosticFreezeFrame(const unsigned recNo,
        const RecordTriggerEnum trigger = RecordTriggerEnum::CONFIRMED,
        const bool update = false);
    virtual ~DiagnosticFreezeFrame() = default;
    uint32_t getSize();

    /// @brief Get the number of dids saved in this freeze frame
    ///
    /// @returns the number of dids saved in this freeze frame
    ///
    /// @uptrace{SWS_DM_00246}
    virtual uint32_t getDidCount() const;

    void addDidRef(DidConfiguration::Ptr did);
    bool storeFF(std::fstream& file /*MemoryMappingHandler& mmh_ref*/);
    unsigned getRecordNumber()
    {
        return recordNumber_;
    };
    RecordTriggerEnum getTriggerConfig();

    /// @brief Gathers all snapshot data of this Diagnostic Freeze Frame.
    ///
    /// This returns a ByteVector as needed by UDS Service 0x19, specified in
    /// Table 274 of ISO-14229-1:2013, A_Data bytes #9..#r and continued.
    /// As there is no length of individual snapshot data defined, it might
    /// prove hard to directly parse this Byte Vector without using other funcionality.
    ///
    /// @returns the Snapshot Data referred to by this Diagnostic Freeze Frame
    /// @uptrace{SWS_DM_00246}
    virtual const ara::core::Vector<uint8_t> GetSnapshotData();

protected:
    virtual bool gatherDidInfo(uint32_t didId, ara::core::Vector<uint8_t>& didData, size_t* didSize);

private:
    unsigned recordNumber_;
    RecordTriggerEnum trigger_;
    bool update_;

    /// @brief For logging errors during file handling
    log::Logger& log_;

    /// @brief map holds all configured DID's related to this Freeze Frame
    ara::core::Map<uint32_t, DidConfiguration::Ptr> ff_dids_;
};

} /* namespace eventdata */
} /* namespace dem */
} /* namespace diag */
} /* namespace ara */

#endif /* SRC_DEM_EVENTS_EVENT_RELATED_DATA_DIAGNOSTIC_FREEZE_FRAME_H_ */
