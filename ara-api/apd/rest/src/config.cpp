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

/**********************************************************************************************************************
 *  INCLUDES
 *********************************************************************************************************************/
#include <rapidjson/document.h>
#include <rapidjson/istreamwrapper.h>
#include <rapidjson/ostreamwrapper.h>
#include <rapidjson/pointer.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/schema.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include "apd/rest/config.h"

namespace apd
{
namespace rest
{
namespace config
{

namespace additional
{

String DetermineAddressVersion(String address)
{
    String result = address;
    bool ipv6 = false;
    for (auto& character : result) {
        if (character == ':') {
            ipv6 = true;
            break;
        }
    }
    // check if ipv6 address is eclosed by brackets
    if (ipv6 && result[0] != '[') {
        result = "[" + result + "]";
    }
    return result;
}

}  // namespace additional

Binding::Binding(String id, String type, TransportProtocol_t tp)
    : Id_(id)
    , type_(type)
    , transport_protocol_(tp)
{ }

ClientBinding::ClientBinding(String id, String type, TransportProtocol_t tp, Authorization_t auth, Proxy_t proxy)
    : Binding(id, type, tp)
    , authorization_(auth)
    , proxy_(proxy)
{ }

ServerBinding::ServerBinding(String id, String type, TransportProtocol_t tp, String address, int port)
    : Binding(id, type, tp)
    , address_(address)
    , port_(port)
{ }

Configuration::Configuration(String id, String type)
    : Id_(id)
    , type_(type)
{ }

ClientConfiguration::ClientConfiguration(String id, String type, String binding_id)
    : Configuration(id, type)
    , BindingId_(binding_id)
{ }

ServerConfiguration::ServerConfiguration(String id, String type, std::vector<String> binding_ids)
    : Configuration(id, type)
    , BindingIds_(binding_ids)
{ }

ConfigurationHandler::ConfigurationHandler(String path)
{
    rapidjson::Document config_json = apd::rest::config::LoadFile(path);

    for (auto& configuration_entry : config_json["Configurations"].GetArray()) {
        if (strcmp(configuration_entry["Type"].GetString(), "client") == 0) {
            String client_identifier = configuration_entry["Identifier"].GetString();
            String client_binding_id = configuration_entry["BindingId"].GetString();

            // iterate bindings and find the one with corresponding binding id
            for (auto& binding_entry : config_json["Bindings"].GetArray()) {
                if (strcmp(binding_entry["Identifier"].GetString(), client_binding_id.c_str()) == 0) {
                    Authorization_t auth;
                    auth.Adress_ = binding_entry["Authorization"]["Address"].GetString();
                    auth.Port_ = binding_entry["Authorization"]["Port"].GetInt();

                    Proxy_t proxy;
                    proxy.Adress_ = binding_entry["Proxy"]["Address"].GetString();
                    proxy.Port_ = binding_entry["Proxy"]["Port"].GetInt();

                    client_configs_.emplace_back(client_identifier,
                        configuration_entry["Type"].GetString(),
                        binding_entry["Identifier"].GetString());

                    client_bindings_.emplace_back(binding_entry["Identifier"].GetString(),
                        binding_entry["Type"].GetString(),
                        binding_entry["TransportProtocol"].GetString(),
                        auth,
                        proxy);
                }
            }
        } else if (strcmp(configuration_entry["Type"].GetString(), "server") == 0) {
            std::vector<String> server_binding_ids;
            for (auto& bindingids : configuration_entry["BindingIds"].GetArray()) {
                server_binding_ids.emplace_back(bindingids.GetString());
            }
            server_configs_.emplace_back(configuration_entry["Identifier"].GetString(),
                configuration_entry["Type"].GetString(),
                server_binding_ids);
            // iterate bindings to find corresponding bindings ids
            for (auto& binding_entry : config_json["Bindings"].GetArray()) {
                for (auto binding_id : server_binding_ids) {
                    if (strcmp(binding_entry["Identifier"].GetString(), binding_id.c_str()) == 0) {
                        // alter ipv6 version into url notation
                        String server_address
                            = additional::DetermineAddressVersion(binding_entry["Address"].GetString());

                        server_bindings_.emplace_back(binding_entry["Identifier"].GetString(),
                            binding_entry["Type"].GetString(),
                            binding_entry["TransportProtocol"].GetString(),
                            server_address,
                            binding_entry["Port"].GetInt());
                    }
                }
            }
        } else {
            log_.LogError() << "Unkown Type";
        }
    }
}

std::vector<String> ConfigurationHandler::GetServerBindingIds(const String& config_id)
{
    std::vector<String> result;
    for (auto& config : server_configs_) {
        if (config.Id_.compare(config_id) == 0) {
            result = config.BindingIds_;
        }

        if (result.empty()) {
            log_.LogError() << "ERROR: config id: " << config_id << " not found in config file. \n";
        }
    }

    return result;
}

ServerBinding ConfigurationHandler::GetServerBinding(const String& binding_id)
{
    ServerBinding result;
    for (auto& binding : server_bindings_) {
        if (binding.Id_.compare(binding_id) == 0) {
            result = binding;
        }
    }
    return result;
}

String ConfigurationHandler::GetClientBindingIds(const String& config_id)
{
    String result;
    for (auto& config : client_configs_) {
        if (config.Id_.compare(config_id) == 0) {
            result = config.BindingId_;
        }

        if (result.empty()) {
            log_.LogError() << "ERROR: config id: " << config_id << " not found in config file. \n";
        }
    }

    return result;
}

ClientBinding ConfigurationHandler::GetClientBinding(const String& binding_id)
{
    ClientBinding result;
    for (auto& binding : client_bindings_) {
        if (binding.Id_.compare(binding_id) == 0) {
            result = binding;
        }
    }
    return result;
}

rapidjson::Document LoadFile(const std::string& path)
{
    std::ifstream configuration_file_stream(path);
    rapidjson::Document configuration;
    if (configuration_file_stream.is_open()) {
        rapidjson::IStreamWrapper configuration_file_stream_wrapper(configuration_file_stream);
        configuration.ParseStream(configuration_file_stream_wrapper);
        if (configuration.HasParseError()) {
            throw std::runtime_error("Config parse error.");
        }
    } else {
        throw std::runtime_error("File not found.");
    }
    return configuration;
}

}  // namespace config
}  // namespace rest
}  // namespace apd
