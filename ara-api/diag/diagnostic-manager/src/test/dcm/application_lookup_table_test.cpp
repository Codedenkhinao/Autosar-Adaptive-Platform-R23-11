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

#include <memory>
using std::make_shared;

#include "gtest/gtest.h"

#include "dcm/service/application_lookup_table.h"
using ara::diag::dcm::service::ApplicationLookupTable;

namespace
{
class TestEntry
{ };
}  // namespace

TEST(ApplicationLookupTable, DuplicateEntry)
{
    ApplicationLookupTable<TestEntry> did_lookup_table;
    auto e1 = std::make_shared<TestEntry>();
    auto e2 = std::make_shared<TestEntry>();

    EXPECT_NO_THROW(did_lookup_table.AddEntry(0x0001, e1));
    EXPECT_THROW(did_lookup_table.AddEntry(0x0001, e2), std::invalid_argument);
}

TEST(ApplicationLookupTable, EntryCorrectlyAdded)
{
    ApplicationLookupTable<TestEntry> did_lookup_table;
    auto e1 = std::make_shared<TestEntry>();
    ASSERT_NE(e1, nullptr);

    EXPECT_NO_THROW(did_lookup_table.AddEntry(0x0101, e1));

    auto e2 = did_lookup_table.GetEntry(0x0101);
    EXPECT_NE(e2, nullptr);
    EXPECT_EQ(e1, e2);
}

TEST(ApplicationLookupTable, EntryNotCorrectlyAdded)
{
    ApplicationLookupTable<TestEntry> did_lookup_table;
    auto e1 = std::make_shared<TestEntry>();
    auto e2 = std::make_shared<TestEntry>();
    ASSERT_NE(e1, nullptr);
    ASSERT_NE(e2, nullptr);

    EXPECT_NO_THROW(did_lookup_table.AddEntry(0x0101, e1));
    EXPECT_NO_THROW(did_lookup_table.AddEntry(0x0102, e2));

    auto e3 = did_lookup_table.GetEntry(0x0101);
    EXPECT_EQ(e3, e1);
    EXPECT_NE(e3, e2);
}
