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

#include <fstream>
#include <iostream>
#include <cstdlib>

#include "gtest/gtest.h"

#include "diag_base_test.h"
#include "general_test_helpers.h"
#include "dem/events/event_related_data/memory_mapping_handler.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace eventdata
{

struct MemoryMappingHandlerTestFixture : ara::diag::internal::test::DiagBaseTest
{
    std::string test_file_name = "./test1";
    std::fstream file;

    virtual void SetUp()
    {
        // create file if not available
        file.open(test_file_name);
        if (!file.is_open()) {
            file.clear();
            file.open(test_file_name, std::fstream::out);  // create
            file.write("00000000", 8);
            file.close();
        }
    }

    virtual void TearDown()
    {
        if (file.is_open()) {
            file.close();
            std::remove(test_file_name.c_str());
        }
    }
};

class MemoryMappingTestHandler : public MemoryMappingHandler
{
public:
    using MemoryMappingHandler::MemoryMappingHandler;
    virtual ~MemoryMappingTestHandler() = default;

    auto MemoryPtr()
    {
        return memory_area_ptr_;
    }
};

TEST_F(MemoryMappingHandlerTestFixture, InitMapFile)
{
    MemoryMappingTestHandler mem_map_handler_test(test_file_name.c_str());

    // test if mmap_enabled_ was set to true, when MapFile was correctly set up
    EXPECT_TRUE(mem_map_handler_test.mmap_enabled_);
}

TEST_F(MemoryMappingHandlerTestFixture, OverWriteByte)
{
    MemoryMappingTestHandler mem_map_handler_test(test_file_name.c_str());

    EXPECT_TRUE(mem_map_handler_test.mmap_enabled_);

    auto test_data = reinterpret_cast<const uint8_t*>("U");
    int test_data_len = 1;
    MemMapError ret = mem_map_handler_test.write(0, test_data, test_data_len);
    ASSERT_EQ(ret, MemMapError::kEMemMapNoError);

    EXPECT_EQ(memcmp(mem_map_handler_test.MemoryPtr(), test_data, test_data_len), 0);
}

TEST_F(MemoryMappingHandlerTestFixture, OverWrite8Byte)
{
    MemoryMappingTestHandler mem_map_handler_test(test_file_name.c_str());

    EXPECT_TRUE(mem_map_handler_test.mmap_enabled_);

    auto test_data = reinterpret_cast<const uint8_t*>("AUTOSAR_");
    int test_data_len = 8;
    MemMapError ret = mem_map_handler_test.write(0, test_data, test_data_len);
    ASSERT_EQ(ret, MemMapError::kEMemMapNoError);

    EXPECT_EQ(memcmp(mem_map_handler_test.MemoryPtr(), test_data, test_data_len), 0);
}

TEST_F(MemoryMappingHandlerTestFixture, OverWriteInitialFileSize)
{
    MemoryMappingTestHandler mem_map_handler_test(test_file_name.c_str());

    EXPECT_TRUE(mem_map_handler_test.mmap_enabled_);

    auto test_data = reinterpret_cast<const uint8_t*>("AUTOSAR_AUTOSAR_");
    int test_data_len = 16;
    MemMapError ret = mem_map_handler_test.write(0, test_data, test_data_len);

    ASSERT_EQ(ret, MemMapError::kEMemMapSizeError);
}

TEST_F(MemoryMappingHandlerTestFixture, ReturnMMapNotEnabledOnWritingToNonExistingFile)
{
    MemoryMappingTestHandler mem_map_handler_test("nonExistent.winrar");

    auto test_data = reinterpret_cast<const uint8_t*>("nope");
    int test_data_len = 4;
    MemMapError ret = mem_map_handler_test.write(0, test_data, test_data_len);

    ASSERT_EQ(ret, MemMapError::kEMemMapNotEnabled);
}

TEST_F(MemoryMappingHandlerTestFixture, ReturnMMapNotEnabledOnWritingToFileWithNoNameGiven)
{
    MemoryMappingTestHandler mem_map_handler_test("");

    auto test_data = reinterpret_cast<const uint8_t*>("nope");
    int test_data_len = 4;
    MemMapError ret = mem_map_handler_test.write(0, test_data, test_data_len);

    ASSERT_EQ(ret, MemMapError::kEMemMapNotEnabled);
}

}  // namespace eventdata
}  // namespace dem
}  // namespace diag
}  // namespace ara
