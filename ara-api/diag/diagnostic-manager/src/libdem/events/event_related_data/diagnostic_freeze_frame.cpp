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

#include "dem/events/event_related_data/diagnostic_freeze_frame.h"

#include <fstream>

#include "dem/dem_runtime_context.h"
#include "runtime_dm.h"
#include "dcm/service/processors/did_handler.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace eventdata
{

DiagnosticFreezeFrame::DiagnosticFreezeFrame(const unsigned recNo, const RecordTriggerEnum trigger, const bool update)
    : recordNumber_(recNo)
    , trigger_(trigger)
    , update_(update)
    , log_(log::CreateLogger("FFLI", "Freeze Frame logger instance"))
{ }

uint32_t DiagnosticFreezeFrame::getSize()
{
    uint32_t size = 0;
    for (auto& did_item : ff_dids_) {
        size += did_item.second->getSize();
    }
    return size;
}

uint32_t DiagnosticFreezeFrame::getDidCount() const
{
    return ff_dids_.size();
}

RecordTriggerEnum DiagnosticFreezeFrame::getTriggerConfig()
{
    return trigger_;
}

void DiagnosticFreezeFrame::addDidRef(DidConfiguration::Ptr did)
{
    ff_dids_.insert(std::pair<uint32_t, eventdata::DidConfiguration::Ptr>(did->getDidId(), did));
}

bool DiagnosticFreezeFrame::storeFF(std::fstream& file)
{
    /* get all DID's and store them */
    for (auto& did_item : ff_dids_) {
        ara::core::Vector<uint8_t> didData;
        didData.reserve(did_item.second->getSize());
        size_t didSize;
        if (gatherDidInfo(did_item.second->getDidId(), didData, &didSize))
            file.write(reinterpret_cast<char*>(&didData[0]), didSize);
        else
            return false;
    }

    /* solution for MemoryMappingHandler => not working because just 1 byte can be written at the moment
     * => file stream solution better */
    //    uint8_t dummy_did_data = 254;
    //    file.write(reinterpret_cast<const char*>(&dummy_did_data), did_item->getSize());
    //    if (MemMapError::kEMemMapNoError != mmh_ref.write(offset, &dummy_did_data,
    //                                                      static_cast<int>(did_item->getSize())))
    //        return false;
    //    offset += did_item->getSize();
    return true;
}

const ara::core::Vector<uint8_t> DiagnosticFreezeFrame::GetSnapshotData()
{
    ara::core::Vector<uint8_t> snapshotData;
    for (auto& did_item : ff_dids_) {
        ara::core::Vector<uint8_t> didData;
        didData.reserve(did_item.second->getSize());
        size_t didSize;
        // TODO(AP-8003): getDidId returns a 4 byte value which is wrong.
        // I just downcast here as RuntimeDM::GetInstance().GetDCMInterface().GetReadDidHandler
        // uses a uint16_t anyways, see gatherDidInfo() below.
        uint16_t didId = did_item.second->getDidId();
        if (gatherDidInfo(didId, didData, &didSize)) {
            uint8_t didIdLowByte = didId;
            uint8_t didIdHighByte = didId << 8;
            snapshotData.push_back(didIdHighByte);
            snapshotData.push_back(didIdLowByte);
            snapshotData.insert(snapshotData.end(), didData.begin(), didData.end());
        }
    }

    return snapshotData;
}

bool DiagnosticFreezeFrame::gatherDidInfo(uint32_t didId, ara::core::Vector<uint8_t>& didData, size_t* didSize)
{
    /* try to retrieve DID handler through DCM interface */
    dcm::service::DidHandler::Ptr didHandler;
    dcm::service::DidHandler::ReadDidResult readDidResult;
    try {
        didHandler = RuntimeDM::GetInstance().GetDCMInterface().GetReadDidHandler(didId);
        if (didHandler == nullptr) {
            log_.LogError() << "DID handler could not be retrieved";
            return false;
        }

        readDidResult = didHandler->HandleReadDid();

        if (readDidResult.error_code == dcm::service::DidStatus::kEDidNoError) {
            // copy by iterators
            std::copy(readDidResult.data_rec.begin(), readDidResult.data_rec.end(), std::back_inserter(didData));
            *didSize = didHandler->GetDataSize();
        }
    } catch (...) {
        log_.LogError() << "DID handler could not be retrieved";
    }
    return true;
}

} /* namespace eventdata */
} /* namespace dem */
} /* namespace diag */
} /* namespace ara */
