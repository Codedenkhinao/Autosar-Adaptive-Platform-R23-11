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

#ifndef SOURCE_DCM_SERVICE_APPLICATION_LOOKUP_TABLE_H_
#define SOURCE_DCM_SERVICE_APPLICATION_LOOKUP_TABLE_H_

#include <iostream>
#include <memory>
#include <sstream>
#include <utility>
#include "ara/core/map.h"

#include "common/exception/lookup_table_entry_not_found_exception.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

/**
 * \brief Class which represents a lookup-table for applications
 */
template <typename HandlerType>
class ApplicationLookupTable : public ara::core::Map<unsigned, std::shared_ptr<HandlerType>>
{
public:
    /**
     * \brief A shared pointer to ApplicationLookupTable.
     */
    typedef std::shared_ptr<ApplicationLookupTable<HandlerType>> Ptr;

    ApplicationLookupTable() = default;
    virtual ~ApplicationLookupTable() = default;

    /**
     * \brief Register a new Lookup entry in this ApplicationLookupTable.
     *
     * \param lookupId The id of the entry.
     * \param handler proxy object to register.
     */
    virtual void AddEntry(const unsigned lookupId, std::shared_ptr<HandlerType> handler);

    /**
     * \brief Return an LookupTable entry for the given Id.
     *
     * \param lookupId
     */
    virtual std::shared_ptr<HandlerType> GetEntry(const unsigned lookupId) const;
};

template <typename HandlerType>
void ApplicationLookupTable<HandlerType>::AddEntry(const unsigned lookupId, std::shared_ptr<HandlerType> handler)
{
    if (this->find(lookupId) != this->end()) {
        std::stringstream ss;
        ss << "Entry " << lookupId << " already exists in lookup table" << std::endl;
        throw std::invalid_argument(ss.str());
    }
    this->insert(std::make_pair(lookupId, handler));
}

template <typename HandlerType>
std::shared_ptr<HandlerType> ApplicationLookupTable<HandlerType>::GetEntry(const unsigned lookupId) const
{
    auto it = this->find(lookupId);
    if (it != this->end()) {
        return it->second;
    } else {
        // Nothing found?
        std::stringstream ss;
        ss << "No Entry for " << lookupId << " found" << std::endl;
        throw exception::LookupTableEntryNotFoundException(lookupId);
    }
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_SERVICE_APPLICATION_LOOKUP_TABLE_H_
