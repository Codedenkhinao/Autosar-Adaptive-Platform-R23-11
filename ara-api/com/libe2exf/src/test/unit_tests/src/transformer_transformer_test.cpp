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

#include "boost/filesystem.hpp"

#include <gtest/gtest.h>
#include <iostream>
#include <tuple>
#include <ara/com/e2exf/transformer.h>

namespace fs = boost::filesystem;
namespace e2exf = ara::com::e2exf;
using ara::com::e2exf::ConfigurationFormat;

namespace
{

class TransformerTest : public ::testing::TestWithParam<std::tuple<const char*, ConfigurationFormat>>
{
protected:
    fs::path path;
    ConfigurationFormat format;

public:
    void SetUp() override
    {
        fs::path thisDir = fs::canonical("/proc/self/exe").parent_path();

        path = thisDir / std::get<0>(GetParam());
        format = std::get<1>(GetParam());
    }
};

TEST_P(TransformerTest, Construct)
{
    auto transformer = std::make_unique<e2exf::Transformer>(path.c_str(), format);
    ASSERT_TRUE(transformer != nullptr);
}

INSTANTIATE_TEST_CASE_P(CreateFromJSONConfig,
    TransformerTest,
    ::testing::Values(std::make_tuple(JSON_P04_CONFIG, ConfigurationFormat::JSON),
        std::make_tuple(JSON_P05_CONFIG, ConfigurationFormat::JSON),
        std::make_tuple(JSON_P06_CONFIG, ConfigurationFormat::JSON),
        std::make_tuple(JSON_P07_CONFIG, ConfigurationFormat::JSON),
        std::make_tuple(JSON_P11_CONFIG, ConfigurationFormat::JSON),
        std::make_tuple(JSON_P22_CONFIG, ConfigurationFormat::JSON)));

INSTANTIATE_TEST_CASE_P(CreateFromXMLConfig,
    TransformerTest,
    ::testing::Values(std::make_tuple(XML_P04_CONFIG, ConfigurationFormat::XML),
        std::make_tuple(XML_P05_CONFIG, ConfigurationFormat::XML),
        std::make_tuple(XML_P06_CONFIG, ConfigurationFormat::XML),
        std::make_tuple(XML_P07_CONFIG, ConfigurationFormat::XML),
        std::make_tuple(XML_P11_CONFIG, ConfigurationFormat::XML),
        std::make_tuple(XML_P22_CONFIG, ConfigurationFormat::XML)));
}  // namespace
