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

#ifndef ARA_UCM_PKGMGR_STORAGE_BOOST_PROPERTY_TREE_JSON_HELPER_H_
#define ARA_UCM_PKGMGR_STORAGE_BOOST_PROPERTY_TREE_JSON_HELPER_H_

#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>
#include "json_helper.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

struct BoostPropertyTreeJsonHelper : public JsonHelper
{
    bool removeAllElementsStartingWithPrefix(ara::core::String const& filenameFrom,
        ara::core::String const& filenameTo,
        ara::core::String const& prefixToRemove,
        ara::core::String const& logPrefix,
        ara::log::Logger& log) override
    {
        try {
            boost::property_tree::ptree tree;

            boost::property_tree::read_json(filenameFrom.c_str(), tree);

            if (filenameFrom != filenameTo) {
                log.LogDebug() << logPrefix << "creating" << filenameTo << "from" << filenameFrom;
            } else {
                log.LogDebug() << logPrefix << "overwriting" << filenameTo;
            }

            auto& listOfProcesses = tree.get_child("value").get_child("string");

            // removing
            for (auto it = listOfProcesses.begin(); it != listOfProcesses.end();) {

                const ara::core::String pathToProcess = it->second.get_value<ara::core::String>();

                if (pathToProcess.rfind(ara::core::String(prefixToRemove.c_str()), 0) == 0) {
                    log.LogDebug() << logPrefix << "removed" << pathToProcess;
                    it = listOfProcesses.erase(it);
                } else {
                    ++it;
                }
            }

            boost::property_tree::write_json(filenameTo.c_str(), tree);

            return true;

        } catch (const boost::property_tree::file_parser_error& error) {
            log.LogWarn() << logPrefix << "failed on file_parser_error" << error.what();
        } catch (const boost::property_tree::ptree_error& parseError) {
            log.LogWarn() << logPrefix << "failed on ptree_error" << parseError.what();
        } catch (const std::invalid_argument& a) {
            log.LogWarn() << logPrefix << "failed on invalid_argument" << a.what();
        } catch (const std::exception& a) {
            log.LogWarn() << logPrefix << "failed on exception" << a.what();
        } catch (...) {
            log.LogWarn() << logPrefix << "unknown exception";
        }

        return false;
    }

    bool appendItemsToProcesses(ara::core::String const& filenameFrom,
        ara::core::String const& filenameTo,
        ara::core::Vector<ara::core::String> const& itemsToAdd,
        ara::core::String const& logPrefix,
        ara::log::Logger& log) override
    {
        try {
            boost::property_tree::ptree tree;

            boost::property_tree::read_json(filenameFrom.c_str(), tree);

            if (filenameFrom != filenameTo) {
                log.LogDebug() << logPrefix << "creating" << filenameTo << "from" << filenameFrom;
            } else {
                log.LogDebug() << logPrefix << "overwriting" << filenameTo;
            }

            // adding
            for (auto const& itemToAdd : itemsToAdd) {
                boost::property_tree::ptree newElement;
                newElement.put("", itemToAdd);
                tree.get_child("value").get_child("string").push_back(std::make_pair("", newElement));
                log.LogDebug() << logPrefix << "added" << itemToAdd;
            }

            boost::property_tree::write_json(filenameTo.c_str(), tree);

            return true;

        } catch (const boost::property_tree::file_parser_error& error) {
            log.LogWarn() << logPrefix << "failed on file_parser_error" << error.what();
        } catch (const boost::property_tree::ptree_error& parseError) {
            log.LogWarn() << logPrefix << "failed on ptree_error" << parseError.what();
        } catch (const std::invalid_argument& a) {
            log.LogWarn() << logPrefix << "failed on invalid_argument" << a.what();
        } catch (const std::exception& a) {
            log.LogWarn() << logPrefix << "failed on exception" << a.what();
        } catch (...) {
            log.LogWarn() << logPrefix << "unknown exception";
        }

        return false;
    }
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_STORAGE_SWCL_BASE_ACTION_H_
