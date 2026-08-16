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

#include "ara/exec/internal/execution_ordering.h"
#include "ara/exec/internal/process.h"

#include <algorithm>

namespace ara
{
namespace exec
{
namespace internal
{

ExecutionOrdering::ExecutionOrdering(ara::core::Vector<std::shared_ptr<Process>>& applications)
{
    // Initially add all applications
    for (const auto& application : applications) {
        dependencies_.insert(DependencyMap::value_type(application->GetName(), application->GetDependencies()));
    }

    // For each application add all transitive dependencies
    // Continue adding transitives until there is no longer any change
    // Limit iterations to the number of entries in the dependency set
    bool updatedDependencies = true;
    for (size_t i(0); i < dependencies_.size() && updatedDependencies; ++i) {
        updatedDependencies = false;
        for (DependencyMap::iterator it(dependencies_.begin()); it != dependencies_.end(); ++it) {
            int oldDependencyCount(it->second.size());

            // Gather transitive dependencies
            Process::DependencyCollectionType newDependencies;
            for (Process::DependencyCollectionType::iterator application_dependency_it(it->second.begin());
                 application_dependency_it != it->second.end();
                 ++application_dependency_it) {
                DependencyMap::iterator transitiveDependencyIt(dependencies_.find(application_dependency_it->first));
                if (transitiveDependencyIt != dependencies_.end()) {
                    newDependencies.insert(
                        transitiveDependencyIt->second.begin(), transitiveDependencyIt->second.end());
                }
            }
            it->second.insert(newDependencies.begin(), newDependencies.end());

            int newDependencyCount(it->second.size());
            // The dependency set was updated when the number of dependencies has changed.
            updatedDependencies |= (oldDependencyCount != newDependencyCount);
        }
    }

    // order the application in the vector based on their transitive dependencies

    std::sort(applications.begin(),
        applications.end(),
        [&](const std::shared_ptr<Process> app1, const std::shared_ptr<Process> app2) {
            return dependencies_.at(app2->GetName()).count(app1->GetName()) > 0;
        });
}

bool ExecutionOrdering::operator()(const Process& left, const Process& right) const
{
    DependencyMap::const_iterator itRight(dependencies_.find(right.GetName()));
    if (itRight == dependencies_.end()) {
        return false;
    } else {
        Process::DependencyCollectionType::const_iterator itLeft(itRight->second.find(left.GetName()));
        return (itLeft != itRight->second.end());
    }
}

bool ExecutionOrdering::IsValid() const
{
    for (DependencyMap::const_iterator it(dependencies_.begin()); it != dependencies_.end(); ++it) {
        if (it->second.find(it->first) != it->second.end()) {
            return false;
        }
    }
    return true;
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
