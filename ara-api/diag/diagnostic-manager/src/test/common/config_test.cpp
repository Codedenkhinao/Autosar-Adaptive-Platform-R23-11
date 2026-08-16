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

#include <cstdio>
#include <sstream>
#include <string>

#include "boost/property_tree/json_parser.hpp"
#include "boost/property_tree/ptree.hpp"
#include "gtest/gtest.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;

namespace ara
{
namespace diag
{

struct ConfigTestFixture : ara::diag::internal::test::DiagBaseTest
{
    const std::string kPath = "config_test.json";
    std::string config_string_;
    std::stringstream config_stream_;

    boost::property_tree::ptree config_;

    void SetUp()
    {
        boost::property_tree::ptree cfg;
        cfg.put("section1.str", "1");
        cfg.put("section1.int", 2);
        cfg.put("section2.int", 1);
        boost::property_tree::write_json(kPath, cfg);
        boost::property_tree::write_json(config_stream_, cfg);
        config_string_ = config_stream_.str();
    }

    void TearDown()
    {
        EXPECT_EQ(std::remove(kPath.c_str()), 0);
    }
};

TEST_F(ConfigTestFixture, Load)
{
    ASSERT_NO_THROW(boost::property_tree::read_json(kPath, config_, std::locale()));

    std::string str1;
    int s1Int, s2Int;

    EXPECT_NO_THROW(str1 = config_.get<std::string>("section1.str"));
    EXPECT_NO_THROW(s1Int = config_.get<int>("section1.int"));
    EXPECT_NO_THROW(s2Int = config_.get<int>("section2.int"));

    EXPECT_EQ(str1, "1");
    EXPECT_EQ(s1Int, 2);
    EXPECT_EQ(s2Int, 1);
}

TEST_F(ConfigTestFixture, FromStream)
{
    ASSERT_NO_THROW(boost::property_tree::read_json(config_stream_, config_));

    std::string str1;
    int s1Int, s2Int;

    EXPECT_NO_THROW(str1 = config_.get<std::string>("section1.str"));
    EXPECT_NO_THROW(s1Int = config_.get<int>("section1.int"));
    EXPECT_NO_THROW(s2Int = config_.get<int>("section2.int"));

    EXPECT_EQ(str1, "1");
    EXPECT_EQ(s1Int, 2);
    EXPECT_EQ(s2Int, 1);
}

TEST_F(ConfigTestFixture, FromString)
{
    ASSERT_NO_THROW(config_ = common::StringToPropertyTree(config_string_));

    std::string str1;
    int s1Int, s2Int;

    EXPECT_NO_THROW(str1 = config_.get<std::string>("section1.str"));
    EXPECT_NO_THROW(s1Int = config_.get<int>("section1.int"));
    EXPECT_NO_THROW(s2Int = config_.get<int>("section2.int"));

    EXPECT_EQ(str1, "1");
    EXPECT_EQ(s1Int, 2);
    EXPECT_EQ(s2Int, 1);
}

TEST(Config, FileNotFound)
{
    boost::property_tree::ptree config;
    EXPECT_THROW(
        boost::property_tree::read_json("THISFILEDOESNOTEXIST.ini", config, std::locale()), std::runtime_error);
}

} /* namespace diag */
} /* namespace ara */
