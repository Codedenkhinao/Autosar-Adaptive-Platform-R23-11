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

#include "ara/per/manifestaccess/manifest_interface.h"
#include "ara/per/manifestaccess/manifest_constants.h"

#include "apd/manifestreader/manifest_reader.h"
#include "apd/manifestreader/manifest_node.h"

#include "ara/per/utility/logging.h"
#include "ara/per/utility/smartptr.h"

#include "ara/core/map.h"
#include "ara/core/string.h"
#include "ara/core/string_view.h"
#include "ara/core/vector.h"

#include "ara/per/per_error_domain.h"

using ara::core::Result;
using ara::core::String;
using ara::core::StringView;
using ara::core::Vector;
using ara::core::Map;

using ara::per::utility::logger;
using ara::per::manifest_interface::FileInitData;
using ara::per::manifest_interface::IManifest;

namespace mc = ara::per::manifest_constants;

namespace
{

struct RedundancyCrcData
{
    ara::core::String algorithmFamily;
    std::uint32_t length;
};

struct RedundancyDuplicationData
{
    std::uint32_t m;
    std::uint32_t n;  // N should be bigger than M
};

struct RedundancyConfig
{
    ara::core::Vector<RedundancyDuplicationData> redundancy;
    ara::core::Vector<RedundancyCrcData> crc;
};

struct PersistencyObject
{
    ara::core::String name;
    ara::core::String path;
    std::uint32_t minimumSize;
    std::uint32_t maximumSize;
    std::uint32_t updateStrategy;
    ara::core::String keyValuePair;
    ara::core::Vector<FileInitData> initialFileValue;
    RedundancyConfig redundancySettings;
};

struct PersistencyPort
{
    ara::core::String instanceSpecifierStr;
    ara::core::String portType;
    ara::core::String encryption;
    PersistencyObject portInfo;
};

struct KVSData : public PersistencyPort
{ };

struct FileStorageData : public PersistencyPort
{ };

}  // namespace

MR_HEADER(RedundancyCrcData)
    MR_FIELD(mc::kRedundancyCrcFamilyTag, algorithmFamily)
    MR_FIELD(mc::kRedundancyCrcLengthTag, length)
MR_FOOTER

MR_HEADER(RedundancyDuplicationData)
    MR_FIELD(mc::kRedundancyMTag, m)
    MR_FIELD(mc::kRedundancyNTag, n)
MR_FOOTER

MR_HEADER(FileInitData)
    MR_FIELD(mc::kInitContentTag, initContent)
    MR_FIELD(mc::kFileNameTag, fileName)
    MR_OPTIONAL_FIELD(mc::kUpdateStrategyTag, updateStrategy)
MR_FOOTER

MR_HEADER(RedundancyConfig)
    MR_FIELD(mc::kRedundancyMNTag, redundancy)
    MR_FIELD(mc::kRedundancyCRCTag, crc)
MR_FOOTER

MR_HEADER(PersistencyObject)
    MR_FIELD(mc::kDatabaseNameTag, name)
    MR_FIELD(mc::kDatabasePathTag, path)
    MR_OPTIONAL_FIELD(mc::kMinimumSizeTag, minimumSize)
    MR_OPTIONAL_FIELD(mc::kMaximumSizeTag, maximumSize)
    MR_OPTIONAL_FIELD(mc::kUpdateStrategyTag, updateStrategy)
    MR_OPTIONAL_FIELD(mc::kDatabaseKeyValuePairTag, keyValuePair)
    MR_OPTIONAL_FIELD(mc::kFileInitTag, initialFileValue)
    MR_FIELD(mc::kRedundancyConfigurationTag, redundancySettings)
MR_FOOTER

MR_HEADER(KVSData)
    MR_FIELD(mc::kSpecifierTag, instanceSpecifierStr)
    MR_FIELD(mc::kPortTypeTag, portType)
    MR_OPTIONAL_FIELD(mc::kEncryptionTag, encryption)
    MR_FIELD(mc::kDatabaseInfoTag, portInfo)
MR_FOOTER

MR_HEADER(FileStorageData)
    MR_FIELD(mc::kSpecifierTag, instanceSpecifierStr)
    MR_FIELD(mc::kPortTypeTag, portType)
    MR_OPTIONAL_FIELD(mc::kEncryptionTag, encryption)
    MR_FIELD(mc::kFileStorageInfoTag, portInfo)
MR_FOOTER

namespace
{
ara::core::String g_overridedManifestPath;
}  // namespace

namespace ara
{
namespace per
{

void ara::per::manifest_interface::OverrideManifestPath(ara::core::StringView overridedPath)
{
    g_overridedManifestPath = overridedPath;
}

class Manifest : public IManifest
{
public:
    Manifest();
    ~Manifest() override = default;

    Result<String> GetPortPath(const ara::core::InstanceSpecifier& port) const override;
    String GetExecutableVersion() const override;
    String GetSoftwareClusterVersion() const override;
    String GetPerDataRequiredComSpec() const override;
    Vector<ara::core::InstanceSpecifier> GetKvsInstanceSpecifiers() const override;
    Vector<ara::core::InstanceSpecifier> GetKvsInterfaceInstanceSpecifiers() const override;
    Vector<ara::core::InstanceSpecifier> GetFileStorageInstanceSpecifiers() const override;
    Vector<ara::core::InstanceSpecifier> GetFileStorageInterfaceInstanceSpecifiers() const override;
    std::int32_t GetUpdateStrategy(const ara::core::InstanceSpecifier& port) const override;
    String GetKeyValuePairs(const ara::core::InstanceSpecifier& port) const override;
    String GetInterfaceKeyValuePairs(const ara::core::InstanceSpecifier& port) const override;
    Vector<FileInitData> GetFileInitialData(const ara::core::InstanceSpecifier& port) const override;
    Vector<FileInitData> GetInterfaceFileInitialData(const ara::core::InstanceSpecifier& port) const override;
    bool IsPortReadOnly(const ara::core::InstanceSpecifier& port) const override;
    String GetDatabaseCypherParameters(const ara::core::InstanceSpecifier& port) const override;
    std::size_t GetRedundantCopiesCount(const ara::core::InstanceSpecifier& port) const override;
    std::size_t GetMinimumNumberOfValidRedundantDatabases(const ara::core::InstanceSpecifier& port) const override;
    std::size_t GetMinimumSustainedSize(const ara::core::InstanceSpecifier& port) const override;
    std::size_t GetMaximumAllowedSize(const ara::core::InstanceSpecifier& port) const override;
    bool UseCRCForPort(const ara::core::InstanceSpecifier& port) const override;
    bool UseRedundantDatabases(const ara::core::InstanceSpecifier& port) const override;

private:
    ara::core::Map<String, PersistencyPort> ports_;
    ara::core::Map<String, PersistencyPort> portsInterface_;
    ara::core::Vector<ara::core::InstanceSpecifier> kvsInstanceSpecifier_;
    ara::core::Vector<ara::core::InstanceSpecifier> kvsInterfaceInstanceSpecifier_;
    ara::core::Vector<ara::core::InstanceSpecifier> fileStorageInstanceSpecifier_;
    ara::core::Vector<ara::core::InstanceSpecifier> fileStorageInterfaceInstanceSpecifier_;
    ara::core::String executableVersion_;
    ara::core::String softwareClusterVersion_;
    ara::core::String perDataRequiredComSpec_;

    void ReadKVSData(const std::unique_ptr<apd::manifestreader::Manifest>& manifest);
    void ReadKVSInterfaceData(const std::unique_ptr<apd::manifestreader::Manifest>& manifest);
    void ReadFileStorageData(const std::unique_ptr<apd::manifestreader::Manifest>& manifest);
    void ReadFileStorageInterfaceData(const std::unique_ptr<apd::manifestreader::Manifest>& manifest);
    void ReadExecutableVersion(const std::unique_ptr<apd::manifestreader::Manifest>& manifest);
    void ReadSoftwareClusterVersion(const std::unique_ptr<apd::manifestreader::Manifest>& manifest);
    void ReadPerRequiredComSpec(const std::unique_ptr<apd::manifestreader::Manifest>& manifest);
};

Manifest::Manifest()
{
    ara::core::String manifestPath = g_overridedManifestPath.empty() ? mc::kPersistencyManifestFileName : g_overridedManifestPath;
    logger().LogDebug() << "Reading manifest from" << manifestPath;
    auto manifestRes = apd::manifestreader::OpenManifest(manifestPath);

    if (!manifestRes) {
        logger().LogError() << "Failed to load manifest database due to:" << manifestRes.Error();
        return;
    }
    auto manifest = std::move(manifestRes).Value();

    logger().LogDebug() << "Reading KVS mapping";
    ReadKVSData(manifest);
    logger().LogDebug() << "Reading KVS interface mapping";
    ReadKVSInterfaceData(manifest);
    logger().LogDebug() << "Reading file storage";
    ReadFileStorageData(manifest);
    logger().LogDebug() << "Reading file storage interface";
    ReadFileStorageInterfaceData(manifest);
    logger().LogDebug() << "Reading exec version";
    ReadExecutableVersion(manifest);
    logger().LogDebug() << "Reading softwarecluster version";
    ReadSoftwareClusterVersion(manifest);
    logger().LogDebug() << "Reading persistency required com spec";
    ReadPerRequiredComSpec(manifest);
    logger().LogDebug() << "Reading from manifest done";
}

/// @uptrace{SWS_PER_00379, 5d2cbf546e832cb1b61be2825aaa753363028ed6}
void Manifest::ReadKVSData(const std::unique_ptr<apd::manifestreader::Manifest>& manifest)
{
    auto portsDataRes = manifest->GetArray<KVSData>(mc::kPersistencyKVSPortTag);
    if (!portsDataRes) {
        logger().LogError() << "Failed to get kvs ports information from deployment data" << mc::kPersistencyKVSPortTag;
        portsDataRes = manifest->GetArray<KVSData>(mc::kPersistencyKVSInterfacePortTag);
        if (!portsDataRes) {
            logger().LogError() << "Failed to get kvs ports information from interface data in ReadKVSData"
                                << mc::kPersistencyKVSInterfacePortTag;
            return;
        }
    }

    auto portsData = std::move(portsDataRes).Value();
    for (auto& port : portsData) {
        ports_[port.instanceSpecifierStr] = port;
    }

    kvsInstanceSpecifier_.reserve(portsData.size());
    for (auto& kvsport : portsData) {
        kvsInstanceSpecifier_.push_back(ara::core::InstanceSpecifier(kvsport.instanceSpecifierStr));
    }
}

void Manifest::ReadKVSInterfaceData(const std::unique_ptr<apd::manifestreader::Manifest>& manifest)
{
    auto portsDataRes = manifest->GetArray<KVSData>(mc::kPersistencyKVSInterfacePortTag);
    if (!portsDataRes) {
        logger().LogError() << "Failed to get kvs ports information from interface data in ReadKVSInterfaceData"
                            << mc::kPersistencyKVSInterfacePortTag;
        return;
    }

    auto portsData = std::move(portsDataRes).Value();
    for (auto& port : portsData) {
        portsInterface_[port.instanceSpecifierStr] = port;
    }

    kvsInterfaceInstanceSpecifier_.reserve(portsData.size());
    for (auto& kvsport : portsData) {
        kvsInterfaceInstanceSpecifier_.push_back(ara::core::InstanceSpecifier(kvsport.instanceSpecifierStr));
    }
}

/// @uptrace{SWS_PER_00379, 5d2cbf546e832cb1b61be2825aaa753363028ed6}
void Manifest::ReadFileStorageData(const std::unique_ptr<apd::manifestreader::Manifest>& manifest)
{
    auto portsDataRes = manifest->GetArray<FileStorageData>(mc::kPersistencyFileStoragePortTag);
    if (!portsDataRes) {
        logger().LogError() << "Failed to get file storages ports information from deployment data"
                            << mc::kPersistencyFileStoragePortTag;
        portsDataRes = manifest->GetArray<FileStorageData>(mc::kPersistencyFileStorageInterfacePortTag);
        if (!portsDataRes) {
            logger().LogError()
                << "Failed to get file storages ports information from interface data in ReadFileStorageData"
                << mc::kPersistencyFileStorageInterfacePortTag;
            return;
        }
    }
    auto data = std::move(portsDataRes).Value();

    for (auto& port : data) {
        ports_[port.instanceSpecifierStr] = port;
    }

    fileStorageInstanceSpecifier_.reserve(data.size());
    for (auto& fileport : data) {
        fileStorageInstanceSpecifier_.push_back(ara::core::InstanceSpecifier(fileport.instanceSpecifierStr));
    }
}

void Manifest::ReadFileStorageInterfaceData(const std::unique_ptr<apd::manifestreader::Manifest>& manifest)
{
    auto portsDataRes = manifest->GetArray<FileStorageData>(mc::kPersistencyFileStorageInterfacePortTag);
    if (!portsDataRes) {
        logger().LogError()
            << "Failed to get file storages ports information from interface data in ReadFileStorageInterfaceData"
            << mc::kPersistencyFileStorageInterfacePortTag;
        return;
    }
    auto data = std::move(portsDataRes).Value();
    for (auto& port : data) {
        portsInterface_[port.instanceSpecifierStr] = port;
    }

    fileStorageInterfaceInstanceSpecifier_.reserve(data.size());
    for (auto& fileport : data) {
        fileStorageInterfaceInstanceSpecifier_.push_back(ara::core::InstanceSpecifier(fileport.instanceSpecifierStr));
    }
}

void Manifest::ReadExecutableVersion(const std::unique_ptr<apd::manifestreader::Manifest>& manifest)
{
    auto portsDataRes = manifest->GetValue<ara::core::String>("executable.version");
    if (!portsDataRes) {
        logger().LogError() << "Failed to get executables version";
        return;
    }

    executableVersion_ = portsDataRes.Value();
}

void Manifest::ReadSoftwareClusterVersion(const std::unique_ptr<apd::manifestreader::Manifest>& manifest)
{
    auto portsDataRes = manifest->GetValue<ara::core::String>("SoftwareCluster.version");
    if (!portsDataRes) {
        logger().LogError() << "Failed to get software cluster version";
        return;
    }

    softwareClusterVersion_ = portsDataRes.Value();
}

void Manifest::ReadPerRequiredComSpec(const std::unique_ptr<apd::manifestreader::Manifest>& manifest)
{
    auto portsDataRes = manifest->GetValue<ara::core::String>("persistency_data_required_com_spec");
    if (!portsDataRes) {
        logger().LogError() << "Failed to get persistency_data_required_com_spec information";
        return;
    }

    perDataRequiredComSpec_ = portsDataRes.Value();
}

String Manifest::GetExecutableVersion() const
{
    return executableVersion_;
}

String Manifest::GetSoftwareClusterVersion() const
{
    return softwareClusterVersion_;
}

String Manifest::GetPerDataRequiredComSpec() const
{
    return perDataRequiredComSpec_;
}

Vector<ara::core::InstanceSpecifier> Manifest::GetKvsInstanceSpecifiers() const
{
    return kvsInstanceSpecifier_;
}

Vector<ara::core::InstanceSpecifier> Manifest::GetKvsInterfaceInstanceSpecifiers() const
{
    return kvsInterfaceInstanceSpecifier_;
}

Vector<ara::core::InstanceSpecifier> Manifest::GetFileStorageInstanceSpecifiers() const
{
    return fileStorageInstanceSpecifier_;
}

Vector<ara::core::InstanceSpecifier> Manifest::GetFileStorageInterfaceInstanceSpecifiers() const
{
    return fileStorageInterfaceInstanceSpecifier_;
}

/// @uptrace{SWS_PER_00538, 1c1af7916e689918ffd80b62f11de415f08e407e}
Result<String> Manifest::GetPortPath(const ara::core::InstanceSpecifier& port) const
{
    const String instanceSpecifierStr(port.ToString());
    const auto& info = ports_.find(instanceSpecifierStr);

    if (info == ports_.end()) {
        return Result<String>::FromError(ara::per::PerErrc::kStorageNotFound);
    }

    return Result<String>::FromValue(String(info->second.portInfo.path));
}

std::size_t Manifest::GetMinimumSustainedSize(const ara::core::InstanceSpecifier& port) const
{
    const String instanceSpecifierStr(port.ToString());
    const auto& info = ports_.find(instanceSpecifierStr);

    if (info == ports_.end()) {
        return -1;
    }

    return info->second.portInfo.minimumSize;
}

std::size_t Manifest::GetMaximumAllowedSize(const ara::core::InstanceSpecifier& port) const
{
    const String instanceSpecifierStr(port.ToString());
    const auto& info = ports_.find(instanceSpecifierStr);

    if (info == ports_.end()) {
        return -1;
    }

    return info->second.portInfo.maximumSize;
}

/// @uptrace{SWS_PER_00251, e10f5c055219089e5d849b955914b2189e5bf660}
std::int32_t Manifest::GetUpdateStrategy(const ara::core::InstanceSpecifier& port) const
{
    const String instanceSpecifierStr(port.ToString());
    const auto& info = ports_.find(instanceSpecifierStr);

    if (info == ports_.end()) {
        const auto& infoInterface = portsInterface_.find(instanceSpecifierStr);
        if (infoInterface == portsInterface_.end()) {
            return -1;
        }
        return infoInterface->second.portInfo.updateStrategy;
    }

    return info->second.portInfo.updateStrategy;
}

String Manifest::GetKeyValuePairs(const ara::core::InstanceSpecifier& port) const
{
    // TODO: change to ara::core::Result or ara::core::Optional

    const String instanceSpecifierStr(port.ToString());
    const auto& info = ports_.find(instanceSpecifierStr);
    if (info == ports_.end()) {
        const auto& infoInterface = portsInterface_.find(instanceSpecifierStr);
        if (infoInterface == portsInterface_.end()) {
            return "";
        }
        return infoInterface->second.portInfo.keyValuePair;
    }

    return info->second.portInfo.keyValuePair;
}

String Manifest::GetInterfaceKeyValuePairs(const ara::core::InstanceSpecifier& port) const
{
    const String instanceSpecifierStr(port.ToString());
    const auto& infoInterface = portsInterface_.find(instanceSpecifierStr);

    if (infoInterface == portsInterface_.end()) {
        return "";
    }

    return infoInterface->second.portInfo.keyValuePair;
}

Vector<FileInitData> Manifest::GetFileInitialData(const ara::core::InstanceSpecifier& port) const
{
    // TODO: change to ara::core::Result or ara::core::Optional

    const String instanceSpecifierStr(port.ToString());
    const auto& info = ports_.find(instanceSpecifierStr);

    if (info == ports_.end()) {
        const auto& infoInterface = portsInterface_.find(instanceSpecifierStr);
        if (infoInterface == portsInterface_.end()) {
            return Vector<FileInitData>();
        }
        return infoInterface->second.portInfo.initialFileValue;
    }

    return info->second.portInfo.initialFileValue;
}

Vector<FileInitData> Manifest::GetInterfaceFileInitialData(const ara::core::InstanceSpecifier& port) const
{
    const String instanceSpecifierStr(port.ToString());
    const auto& infoInterface = portsInterface_.find(instanceSpecifierStr);

    if (infoInterface == portsInterface_.end()) {
        return Vector<FileInitData>();
    }

    return infoInterface->second.portInfo.initialFileValue;
}

bool Manifest::IsPortReadOnly(const ara::core::InstanceSpecifier& port) const
{
    // TODO: change to ara::core::Result or ara::core::Optional

    const String instanceSpecifierStr(port.ToString());
    const auto& info = ports_.find(instanceSpecifierStr);

    if (info == ports_.end()) {
        return false;
    }

    return info->second.portType == mc::kReadOnlyPortType;
}

String Manifest::GetDatabaseCypherParameters(const ara::core::InstanceSpecifier& port) const
{
    // TODO: change to ara::core::Result or ara::core::Optional

    // NOTE: encryption is not modelled in PER SWS at the moment =>
    // there is no info about it at arxml's => there is no such data field =>
    // this function almost always return empty string.
    // It will return filled string only if someone will add the field in
    // manifest by hand, as like it was made in persistency_encryption_demo app
    // This functionality is present in the code and waiting for spec to adapt

    const String instanceSpecifierStr(port.ToString());
    const auto& info = ports_.find(instanceSpecifierStr);

    if (info == ports_.end()) {
        return String();
    }

    return info->second.encryption;
}

std::size_t Manifest::GetRedundantCopiesCount(const ara::core::InstanceSpecifier& port) const
{
    // TODO: change to ara::core::Result or ara::core::Optional

    const String instanceSpecifierStr(port.ToString());
    const auto& info = ports_.find(instanceSpecifierStr);

    if (info == ports_.end()) {
        return 0;
    }

    const RedundancyConfig& redConf = info->second.portInfo.redundancySettings;

    if (!redConf.redundancy.size()) {
        return 0;
    }

    return redConf.redundancy[0].n;
}

std::size_t Manifest::GetMinimumNumberOfValidRedundantDatabases(const ara::core::InstanceSpecifier& port) const
{
    // TODO: change to ara::core::Result or ara::core::Optional

    const String instanceSpecifierStr(port.ToString());
    const auto& info = ports_.find(instanceSpecifierStr);

    if (info == ports_.end()) {
        return 0;
    }

    const RedundancyConfig& redConf = info->second.portInfo.redundancySettings;

    if (!redConf.redundancy.size()) {
        return 0;
    }

    return redConf.redundancy[0].m;
}

bool Manifest::UseCRCForPort(const ara::core::InstanceSpecifier& port) const
{
    // TODO: change to ara::core::Result or ara::core::Optional

    const String instanceSpecifierStr(port.ToString());
    const auto& info = ports_.find(instanceSpecifierStr);

    return info == ports_.end() ? false : info->second.portInfo.redundancySettings.crc.size() > 0;
}

bool Manifest::UseRedundantDatabases(const ara::core::InstanceSpecifier& port) const
{
    // TODO: change to ara::core::Result or ara::core::Optional

    const String instanceSpecifierStr(port.ToString());
    const auto& info = ports_.find(instanceSpecifierStr);

    return info == ports_.end() ? false : (info->second.portInfo.redundancySettings.redundancy.size() > 0);
}

}  // namespace per
}  // namespace ara

namespace ara
{
namespace per
{
namespace manifest_interface
{

std::unique_ptr<IManifest> CreateManifest()
{
    return ara::per::smartptr::make_unique<Manifest>();
}

}  // namespace manifest_interface
}  // namespace per
}  // namespace ara
