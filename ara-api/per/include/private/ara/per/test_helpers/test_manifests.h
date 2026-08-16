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

#ifndef ARA_PER_TEST_HELPERS_TEST_MANIFESTS_H_
#define ARA_PER_TEST_HELPERS_TEST_MANIFESTS_H_

#include "ara/per/manifestaccess/manifest_instance.h"
#include "ara/per/manifestaccess/manifest_helper.h"
#include "ara/per/test_helpers/manifest_data.h"
#include "ara/per/utility/smartptr.h"

#include "ara/core/string.h"
#include "ara/core/vector.h"
#include "ara/core/map.h"
#include "ara/core/instance_specifier.h"

#include "ara/per/per_error_domain.h"
#include <memory>

namespace ara
{
namespace per
{

template <typename T, typename... Args>
class TestManifestInstance : private ManifestInstance
{
public:
    TestManifestInstance(Args&&... args)
    {
        previous_ = ara::per::smartptr::make_unique<T>(std::forward<Args>(args)...);
        std::swap(instance_, previous_);
    }

    ~TestManifestInstance()
    {
        std::swap(instance_, previous_);
    }

    T& AccessInstance()
    {
        return *(static_cast<T*>(instance_.get()));
    }

private:
    std::unique_ptr<IManifest> previous_;
};

class DefaultTestManifestImplementation : public IManifest
{
public:
    void AddData(ManifestData item) noexcept
    {
        data_[item.specifier_] = item;
        if (item.executableVersion_.size())
            execVersion_ = item.executableVersion_;
        if (item.softwareClusterVersion_.size())
            softwareClusterVersion_ = item.softwareClusterVersion_;
        if (item.perDataRequiredComSpec_.size())
            perDataRequiredComSpec_ = item.perDataRequiredComSpec_;
        if (item.keyValuePairs_.size())
            kvsSpecifier_.push_back(item.specifier_);
        else if (!item.fileInitialData_.empty())
            fileStorageSpecifier_.push_back(item.specifier_);
    }

    void AddData(const ara::core::Vector<ManifestData>& data) noexcept
    {
        for (const auto& item : data) {
            data_[item.specifier_] = item;
            if (item.executableVersion_.size())
                execVersion_ = item.executableVersion_;
            if (item.softwareClusterVersion_.size())
                softwareClusterVersion_ = item.softwareClusterVersion_;
            if (item.perDataRequiredComSpec_.size())
                perDataRequiredComSpec_ = item.perDataRequiredComSpec_;
            if (item.keyValuePairs_.size())
                kvsSpecifier_.push_back(item.specifier_);
            else if (!item.fileInitialData_.empty())
                fileStorageSpecifier_.push_back(item.specifier_);
        }
    }

    void ChangeEncryptionData(const ara::core::InstanceSpecifier& port, const ara::core::String newEncryptionData)
    {
        data_[port].cypherParameters_ = newEncryptionData;
    }

    ara::core::Result<ara::core::String> GetPortPath(const ara::core::InstanceSpecifier& port) const override
    {
        const auto& info = data_.find(port);

        if (info == data_.end()) {
            return ara::core::Result<ara::core::String>::FromError(ara::per::PerErrc::kStorageNotFound);
        }

        return ara::core::Result<ara::core::String>::FromValue(ara::core::String(info->second.uri_));
    }

    std::size_t GetMinimumSustainedSize(const ara::core::InstanceSpecifier& port) const override
    {
        const auto& info = data_.find(port);

        if (info == data_.end()) {
            return -1;
        }

        return info->second.minSize_;
    }

    std::size_t GetMaximumAllowedSize(const ara::core::InstanceSpecifier& port) const override
    {
        const auto& info = data_.find(port);

        if (info == data_.end()) {
            return -1;
        }

        return info->second.maxSize_;
    }

    ara::core::String GetExecutableVersion() const override
    {
        return execVersion_;
    }

    ara::core::String GetSoftwareClusterVersion() const override
    {
        return softwareClusterVersion_;
    }

    ara::core::String GetPerDataRequiredComSpec() const override
    {
        return perDataRequiredComSpec_;
    }

    ara::core::Vector<ara::core::InstanceSpecifier> GetKvsInstanceSpecifiers() const override
    {
        return kvsSpecifier_;
    }

    ara::core::Vector<ara::core::InstanceSpecifier> GetKvsInterfaceInstanceSpecifiers() const override
    {
        return kvsSpecifier_;
    }

    ara::core::Vector<ara::core::InstanceSpecifier> GetFileStorageInstanceSpecifiers() const override
    {
        return fileStorageSpecifier_;
    }

    ara::core::Vector<ara::core::InstanceSpecifier> GetFileStorageInterfaceInstanceSpecifiers() const override
    {
        return fileStorageSpecifier_;
    }

    std::int32_t GetUpdateStrategy(const ara::core::InstanceSpecifier& port) const override
    {
        const auto& info = data_.find(port);

        if (info == data_.end()) {
            return -1;
        }

        return info->second.updateStrategy_;
    }

    ara::core::String GetKeyValuePairs(const ara::core::InstanceSpecifier& port) const override
    {
        const auto& info = data_.find(port);

        if (info == data_.end()) {
            return "";
        }

        return info->second.keyValuePairs_;
    }

    ara::core::String GetInterfaceKeyValuePairs(const ara::core::InstanceSpecifier& port) const override
    {
        return GetKeyValuePairs(port);
    }

    ara::core::Vector<FileInitData> GetFileInitialData(const ara::core::InstanceSpecifier& port) const override
    {
        const auto& info = data_.find(port);

        if (info == data_.end()) {
            return ara::core::Vector<FileInitData>();
        }

        return info->second.fileInitialData_;
    }

    ara::core::Vector<FileInitData> GetInterfaceFileInitialData(const ara::core::InstanceSpecifier& port) const override
    {
        return GetFileInitialData(port);
    }

    bool IsPortReadOnly(const ara::core::InstanceSpecifier& port) const override
    {
        const auto& info = data_.find(port);

        if (info == data_.end()) {
            return false;
        }

        return info->second.isReadOnly_;
    }

    ara::core::String GetDatabaseCypherParameters(const ara::core::InstanceSpecifier& port) const override
    {
        const auto& info = data_.find(port);

        if (info == data_.end()) {
            return "";
        }

        return info->second.cypherParameters_;
    }

    std::size_t GetRedundantCopiesCount(const ara::core::InstanceSpecifier& port) const override
    {
        const auto& info = data_.find(port);

        if (info == data_.end()) {
            return 0;
        }

        return info->second.redundancyTotal_;
    }

    std::size_t GetMinimumNumberOfValidRedundantDatabases(const ara::core::InstanceSpecifier& port) const override
    {
        const auto& info = data_.find(port);

        if (info == data_.end()) {
            return 0;
        }

        return info->second.redundancyMinimal_;
    }

    bool UseCRCForPort(const ara::core::InstanceSpecifier& port) const override
    {
        const auto& info = data_.find(port);

        if (info == data_.end()) {
            return false;
        }

        return info->second.useCrc_;
    }

    bool UseRedundantDatabases(const ara::core::InstanceSpecifier& port) const override
    {
        const auto& info = data_.find(port);

        if (info == data_.end()) {
            return false;
        }

        return info->second.useRedundancy_;
    }

private:
    ara::core::Map<ara::core::InstanceSpecifier, ManifestData> data_;
    ara::core::Vector<ara::core::InstanceSpecifier> kvsSpecifier_;
    ara::core::Vector<ara::core::InstanceSpecifier> fileStorageSpecifier_;
    ara::core::String execVersion_;
    ara::core::String softwareClusterVersion_;
    ara::core::String perDataRequiredComSpec_;
};

using DefaultTestManifest = TestManifestInstance<DefaultTestManifestImplementation>;

void OverrideManifestPath(ara::core::StringView overridedPath);

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_TEST_HELPERS_TEST_MANIFESTS_H_
