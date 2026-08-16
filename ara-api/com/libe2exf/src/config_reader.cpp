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

#include <iostream>
#include <type_traits>

#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/xml_parser.hpp>

#include "ara/com/e2e/profiles.h"

#include "config_reader.h"
#include "config_helpers.h"

#include "ara/core/string.h"

namespace
{

using ProfileName = ara::com::profile::ProfileName;
using DataIdMode = ara::com::profile::profile11::DataIdMode;
using DataIdentifier = ara::com::e2exf::DataIdentifier;

struct ProfileNameTranslator
{
    using internal_type = ara::core::String;
    using external_type = ProfileName;

    ProfileName get_value(const ara::core::String& name)
    {
        static const ara::core::Map<ara::core::String, ProfileName> names{{"PROFILE_01", ProfileName::PROFILE_01},
            {"PROFILE_02", ProfileName::PROFILE_02},
            {"PROFILE_04", ProfileName::PROFILE_04},
            {"PROFILE_05", ProfileName::PROFILE_05},
            {"PROFILE_06", ProfileName::PROFILE_06},
            {"PROFILE_07", ProfileName::PROFILE_07},
            {"PROFILE_11", ProfileName::PROFILE_11},
            {"PROFILE_22", ProfileName::PROFILE_22}};

        auto it = names.find(name);
        if (it == names.end())
            throw std::out_of_range("profile is no supported");

        return it->second;
    }
};

struct DataIdModeTranslator
{
    using internal_type = ara::core::String;
    using external_type = DataIdMode;

    DataIdMode get_value(const ara::core::String& mode)
    {
        if (mode == "0")
            return DataIdMode::ALL_16_BIT;
        if (mode == "1")
            return DataIdMode::LOWER_12_BIT;
        throw std::out_of_range("invalid data ID mode");
    }
};

template <typename T>
struct SafeUnsignedTranslator
{
    using internal_type = ara::core::String;
    using external_type = T;

    static_assert(std::is_unsigned<T>::value, "type is not unsigned");

    T get_value(const ara::core::String& param)
    {
        const auto value = std::stoull(param.c_str());
        static constexpr T maxValue = std::numeric_limits<T>::max();
        if (value > maxValue) {
            throw std::invalid_argument{"Parameter value exceeds the max value of type."};
        }
        return static_cast<T>(value);
    }
};

struct NullTranslator
{ };

template <typename T, typename Tr = NullTranslator>
class ConfigurationParameter
{
    static_assert(std::is_default_constructible<T>::value, "Template argument is not default constructible");

public:
    using TranslatorType = Tr;
    explicit ConfigurationParameter(const ara::core::String& paramName)
        : name{paramName}
        , value{}
        , isSet{false}
    { }

    ConfigurationParameter(const ara::core::String& paramName, const T& val)
        : name(paramName)
        , value(val)
        , isSet{true}
    { }

    ConfigurationParameter& operator=(const T& val)
    {
        Set(val);
        return *this;
    }

    const T& Get() const
    {
        if (!isSet) {
            throw std::invalid_argument{
                ara::core::String("Configuration parameter \"" + name + "\" is not correctly set").c_str()};
        }
        return value;
    }

    inline const ara::core::String GetName() const
    {
        return name;
    }

    void Set(const T& val)
    {
        value = val;
        isSet = true;
    }

    void Reset() noexcept(std::is_nothrow_default_constructible<T>::value)
    {
        value = T{};
        isSet = false;
    }

    template <typename Translator = TranslatorType>
    std::enable_if_t<std::is_same<Translator, NullTranslator>::value> Load(const boost::property_tree::ptree& config)
    {
        const auto it = config.find(name.c_str());
        if (it != config.not_found())
            Set(it->second.get_value(T{}));

        // This return statement is only necessary for letting cppcheck shut up about "missingReturn".
        return;
    }

    template <typename Translator = TranslatorType>
    std::enable_if_t<!std::is_same<Translator, NullTranslator>::value> Load(const boost::property_tree::ptree& config)
    {
        const auto it = config.find(name.c_str());
        if (it != config.not_found()) {
            Set(it->second.get_value<T>(Translator{}));
        }

        // This return statement is only necessary for letting cppcheck shut up about "missingReturn".
        return;
    }

private:
    ara::core::String name;
    T value;
    bool isSet;
};

struct E2EXfConfiguration
{
    // End2EndEventProtectionProps
    ConfigurationParameter<DataIdentifier> dataId{"dataId"};
    ConfigurationParameter<std::uint16_t, SafeUnsignedTranslator<std::uint16_t>> maxDataLength{"maxDataLength"};
    ConfigurationParameter<std::uint16_t, SafeUnsignedTranslator<std::uint16_t>> minDataLength{"minDataLength"};

    // E2EProfileConfiguration
    ConfigurationParameter<DataIdMode, DataIdModeTranslator> dataIdMode{"dataIdMode"};
    ConfigurationParameter<std::uint16_t, SafeUnsignedTranslator<std::uint16_t>> maxDeltaCounter{"maxDeltaCounter"};
    ConfigurationParameter<std::uint8_t, SafeUnsignedTranslator<std::uint8_t>> maxErrorStateInit{"maxErrorStateInit"};
    ConfigurationParameter<std::uint8_t, SafeUnsignedTranslator<std::uint8_t>> maxErrorStateInvalid{
        "maxErrorStateInvalid"};
    ConfigurationParameter<std::uint8_t, SafeUnsignedTranslator<std::uint8_t>> maxErrorStateValid{"maxErrorStateValid"};
    ConfigurationParameter<std::uint8_t, SafeUnsignedTranslator<std::uint8_t>> minOkStateInit{"minOkStateInit"};
    ConfigurationParameter<std::uint8_t, SafeUnsignedTranslator<std::uint8_t>> minOkStateInvalid{"minOkStateInvalid"};
    ConfigurationParameter<std::uint8_t, SafeUnsignedTranslator<std::uint8_t>> minOkStateValid{"minOkStateValid"};
    ConfigurationParameter<ProfileName, ProfileNameTranslator> profileName{"profileName"};
    ConfigurationParameter<std::uint8_t, SafeUnsignedTranslator<std::uint8_t>> windowSize{"windowSize"};

    // parameters below are not descirbed in manifest but needed according PRS_E2EProtocol
    // required by profiles: 4,5,6,7,22
    ConfigurationParameter<std::uint16_t, SafeUnsignedTranslator<std::uint16_t>> offset{"offset"};

    // required by profile 22
    ara::core::Array<std::uint8_t, 16> dataIdList;

    void ParseTree(const boost::property_tree::ptree& tree);
};

void E2EXfConfiguration::ParseTree(const boost::property_tree::ptree& tree)
{
    const auto& config = tree;
    profileName.Load(config);
    dataId.Load(config);
    offset.Load(config);
    minDataLength.Load(config);
    maxDataLength.Load(config);
    maxDeltaCounter.Load(config);
    windowSize.Load(config);
    minOkStateInit.Load(config);
    maxErrorStateInit.Load(config);
    minOkStateValid.Load(config);
    maxErrorStateValid.Load(config);
    minOkStateInvalid.Load(config);
    maxErrorStateInvalid.Load(config);
    dataIdMode.Load(config);

    const auto it = config.find("dataIdList");
    if (it != config.not_found()) {
        uint8_t idx{0U};
        for (const auto& element : it->second) {
            dataIdList[idx] = element.second.get_value<uint8_t>(SafeUnsignedTranslator<std::uint8_t>());
            ++idx;
        }
    }
}

ara::com::e2exf::Config GetE2EXfConfiguration(const boost::property_tree::ptree& propertyTree)
{
    using ara::com::e2exf::RegisterProfile;
    using ara::com::e2exf::RegisterStateMachine;
    using namespace ara::com::profile;

    if (propertyTree.empty()) {
        throw std::invalid_argument{"Unable to parse empty property tree."};
    }

    auto it = propertyTree.find("End2EndEventProtectionPropsSet");
    if (it == propertyTree.not_found())
        throw std::runtime_error("failed to find root element in E2E configuration");

    ara::com::e2exf::Config config;
    for (const auto& props : it->second) {
        E2EXfConfiguration parameters;
        parameters.ParseTree(props.second);

        const auto dataIdentifier = parameters.dataId.Get();

        // both varaints are enabled
        const bool isProtector = true;
        const bool isChecker = true;

        try {
            switch (parameters.profileName.Get()) {
            case ProfileName::PROFILE_04: {
                const profile04::Config profileConfig(dataIdentifier,
                    parameters.offset.Get(),
                    parameters.minDataLength.Get(),
                    parameters.maxDataLength.Get(),
                    parameters.maxDeltaCounter.Get());

                RegisterProfile<profile04::Protector, profile04::Checker>(
                    config, dataIdentifier, profileConfig, isProtector, isChecker);
            } break;
            case ProfileName::PROFILE_05: {
                const profile05::Config profileConfig(dataIdentifier,
                    profile05::Profile05::dataLength,
                    parameters.maxDeltaCounter.Get(),
                    parameters.offset.Get());

                RegisterProfile<profile05::Protector, profile05::Checker>(
                    config, dataIdentifier, profileConfig, isProtector, isChecker);
            } break;
            case ProfileName::PROFILE_06: {
                const profile06::Config profileConfig{dataIdentifier,
                    parameters.minDataLength.Get(),
                    parameters.maxDataLength.Get(),
                    parameters.maxDeltaCounter.Get(),
                    parameters.offset.Get()};

                RegisterProfile<profile06::Protector, profile06::Checker>(
                    config, dataIdentifier, profileConfig, isProtector, isChecker);
            } break;
            case ProfileName::PROFILE_07: {
                const profile07::Config profileConfig{dataIdentifier,
                    parameters.maxDataLength.Get(),
                    parameters.minDataLength.Get(),
                    parameters.maxDeltaCounter.Get(),
                    parameters.offset.Get()};

                RegisterProfile<profile07::Protector, profile07::Checker>(
                    config, dataIdentifier, profileConfig, isProtector, isChecker);
            } break;
            case ProfileName::PROFILE_11: {
                const profile11::Config profileConfig(profile11::Profile11::counterOffset,
                    profile11::Profile11::crcOffset,
                    dataIdentifier,
                    parameters.dataIdMode.Get(),
                    profile11::Profile11::dataIdNibbleOffset,
                    profile11::Profile11::dataLength,
                    parameters.maxDeltaCounter.Get());

                RegisterProfile<profile11::Protector, profile11::Checker>(
                    config, dataIdentifier, profileConfig, isProtector, isChecker);
            } break;
            case ProfileName::PROFILE_22: {
                const profile22::Config profileConfig(dataIdentifier,
                    parameters.dataIdList,
                    profile22::Profile22::dataLength,
                    parameters.maxDeltaCounter.Get(),
                    parameters.offset.Get());

                RegisterProfile<profile22::Protector, profile22::Checker>(
                    config, dataIdentifier, profileConfig, isProtector, isChecker);
            } break;
            default:
                throw std::invalid_argument("unsupported profile");
            }  // switch

            const ara::com::e2e::Config stateMachineConfig{parameters.windowSize.Get(),
                parameters.minOkStateInit.Get(),
                parameters.maxErrorStateInit.Get(),
                parameters.minOkStateValid.Get(),
                parameters.maxErrorStateValid.Get(),
                parameters.minOkStateInvalid.Get(),
                parameters.maxErrorStateInvalid.Get()};
            RegisterStateMachine(config, dataIdentifier, stateMachineConfig);

        } catch (const std::invalid_argument& e) {
            std::cerr << "Could not create config for " << static_cast<std::uint32_t>(dataIdentifier) << " Id. "
                      << e.what() << '\n';
            throw;
        }
    }

    return config;
}

struct DataIdMappingConfiguration
{
    ConfigurationParameter<DataIdentifier> dataId{"dataId"};
    ConfigurationParameter<std::uint16_t, SafeUnsignedTranslator<std::uint16_t>> serviceId{"serviceId"};
    ConfigurationParameter<std::uint16_t, SafeUnsignedTranslator<std::uint16_t>> instanceId{"instanceId"};
    ConfigurationParameter<std::uint16_t, SafeUnsignedTranslator<std::uint16_t>> eventId{"eventId"};

    explicit DataIdMappingConfiguration(const boost::property_tree::ptree& tree)
    {
        dataId.Load(tree);
        serviceId.Load(tree);
        instanceId.Load(tree);
        eventId.Load(tree);
    }
};

using dataid_mapping_type_t = ara::core::Map<std::tuple<std::uint16_t, std::uint16_t, std::uint16_t>, DataIdentifier>;
dataid_mapping_type_t GetDataIdMapping(const boost::property_tree::ptree& propertyTree)
{
    if (propertyTree.empty()) {
        throw std::invalid_argument{"Unable to parse empty property tree."};
    }

    auto it = propertyTree.find("End2EndEventDataIdMappingSet");
    if (it == propertyTree.not_found()) {
        throw std::runtime_error("failed to find root element in dataid configuration");
    }

    dataid_mapping_type_t result;
    for (const auto& props : it->second) {
        DataIdMappingConfiguration parameters(props.second);
        const auto dataIdentifier = parameters.dataId.Get();

        const auto serviceId = parameters.serviceId.Get();
        const auto instanceId = parameters.instanceId.Get();
        const auto eventId = parameters.eventId.Get();

        auto key = std::make_tuple(serviceId, instanceId, eventId);
        if (result.count(key)) {
            throw std::invalid_argument("Wrong configuration of dataid mapping: overlapping configuration");
        }

        result[key] = dataIdentifier;
    }

    return result;
}

using state_machines_t = ara::core::Map<ara::com::e2exf::DataIdentifier, std::shared_ptr<ara::com::e2e::StateMachine>>;
state_machines_t GetStateMachinesConfiguration(const boost::property_tree::ptree& propertyTree)
{
    using ara::com::e2exf::RegisterProfile;
    using ara::com::e2exf::RegisterStateMachine;
    using namespace ara::com::profile;

    if (propertyTree.empty()) {
        throw std::invalid_argument{"Unable to parse empty property tree."};
    }

    auto it = propertyTree.find("End2EndEventProtectionPropsSet");
    if (it == propertyTree.not_found()) {
        throw std::runtime_error("failed to find root element in E2E configuration");
    }

    ara::com::e2exf::Config config;
    for (const auto& props : it->second) {
        E2EXfConfiguration parameters;
        parameters.ParseTree(props.second);

        const auto dataIdentifier = parameters.dataId.Get();
        try {
            const ara::com::e2e::Config stateMachineConfig{parameters.windowSize.Get(),
                parameters.minOkStateInit.Get(),
                parameters.maxErrorStateInit.Get(),
                parameters.minOkStateValid.Get(),
                parameters.maxErrorStateValid.Get(),
                parameters.minOkStateInvalid.Get(),
                parameters.maxErrorStateInvalid.Get()};
            RegisterStateMachine(config, dataIdentifier, stateMachineConfig);
        } catch (const std::invalid_argument& e) {
            std::cerr << "Could not create config for " << static_cast<std::uint32_t>(dataIdentifier) << " Id. "
                      << e.what() << '\n';
            throw;
        }
    }

    return config.stateMachines;
}

template <typename ResultType, typename ProcessorType>
ResultType LoadConfiguration(const ara::core::String& filePath,
    ara::com::e2exf::ConfigurationFormat configurationFormat,
    ProcessorType processor)
{
    if (filePath.empty()) {
        throw std::invalid_argument("Empty filename given, cannot load configuration.");
    }

    boost::property_tree::ptree propertyTree;
    switch (configurationFormat) {
    case ara::com::e2exf::ConfigurationFormat::JSON:
        try {
            boost::property_tree::json_parser::read_json(filePath.c_str(), propertyTree);
        } catch (const boost::property_tree::json_parser::json_parser_error& ex) {
            std::cerr << "Error: " << ex.what() << '\n';
        }
        break;
    case ara::com::e2exf::ConfigurationFormat::XML:
        try {
            boost::property_tree::xml_parser::read_xml(filePath.c_str(), propertyTree);
        } catch (const boost::property_tree::xml_parser::xml_parser_error& ex) {
            std::cerr << "Error: " << ex.what() << '\n';
        }
        break;
    default:
        throw std::out_of_range{"Unknown configuration format."};
    }

    return processor(propertyTree);
}

}  // anonymous namespace

namespace ara
{
namespace com
{
namespace e2exf
{

Config LoadE2EConfiguration(const ara::core::String& filePath, ConfigurationFormat format)
{
    return LoadConfiguration<Config>(filePath, format, GetE2EXfConfiguration);
}

dataid_mapping_type_t LoadE2EDataIdMapping(const ara::core::String& filePath, ConfigurationFormat format)
{
    return LoadConfiguration<dataid_mapping_type_t>(filePath, format, GetDataIdMapping);
}

state_machines_t LoadE2EStateMachines(const ara::core::String& filePath, ConfigurationFormat format)
{
    return LoadConfiguration<state_machines_t>(filePath, format, GetStateMachinesConfiguration);
}

}  // namespace e2exf
}  // namespace com
}  // namespace ara
