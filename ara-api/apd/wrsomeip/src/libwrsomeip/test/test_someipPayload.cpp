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

#include "wrsomeip/someipPayload.h"

#include "gtest/gtest.h"

/**
 * Create a new payload when
 *            - NULL data is sent
 *            - request size of data is 5(any)
 *
 * Expected : SOMEIP_PAYLOAD struct will created with member
 *            local assigned to  true,
 *            pData is allocated with requested size;
 */
TEST(PayloadTest, create_new_payload_nulldata)
{
    uint8_t* data = nullptr;  // Not local
    uint32_t data_size = 5;

    SOMEIP_PAYLOAD* payload_ptr = someipPayloadNew(data, data_size);

    EXPECT_NE(payload_ptr, nullptr);
    EXPECT_NE(payload_ptr->pData, nullptr);
    EXPECT_EQ(payload_ptr->local, false);
}

/**
 * Create a new payload when
 *            - NULL data is sent
 *            - request size of data is 5(any)
 *
 * Expected : SOMEIP_PAYLOAD struct will created with member
 *            local assigned to  true,
 *            pData is allocated with requested size;
 */
TEST(PayloadTest, create_new_payload_validdata)
{
    uint32_t data_size = 5;
    uint8_t* data = static_cast<uint8_t*>(malloc(data_size));  // local
    data[0] = 0x01;
    data[1] = 0x02;

    SOMEIP_PAYLOAD* payload_ptr = someipPayloadNew(data, data_size);

    EXPECT_NE(payload_ptr, nullptr);
    EXPECT_NE(payload_ptr->pData, nullptr);
    EXPECT_EQ(payload_ptr->pData[1], 0x02);
    EXPECT_EQ(payload_ptr->local, true);
}

/**
 * Delete payload when
 *            payload_ptr->local assigned to  true,
 *
 * Expected : payload_ptr will be free
 *            but payload_ptr_>data will have valid pointer
 */
TEST(PayloadTest, create_new_payload_deletelocal)
{
    uint32_t data_size = 5;
    uint8_t* data = static_cast<uint8_t*>(malloc(data_size));  // local
    data[0] = 0x01;
    data[1] = 0x02;

    SOMEIP_PAYLOAD* payload_ptr = someipPayloadNew(data, data_size);

    someipPayloadDelete(payload_ptr);
    // EXPECT_EQ(payload_ptr, nullptr);
    // EXPECT_NE(data, nullptr);
    EXPECT_EQ(data[1], 0x02);
}

/**
 * Delete payload when
 *            payload_ptr->local assigned to false,
 *
 * Expected : payload_ptr will be free
 *            but payload_ptr_>data will be free
 */
TEST(PayloadTest, create_new_payload_delete_nonlocal)
{
    uint32_t data_size = 5;
    uint8_t* data = nullptr;  // non local

    SOMEIP_PAYLOAD* payload_ptr = someipPayloadNew(data, data_size);
    payload_ptr->pData[0] = 0x01;
    payload_ptr->pData[1] = 0x02;

    someipPayloadDelete(payload_ptr);
    // EXPECT_EQ(payload_ptr, nullptr);
    // EXPECT_EQ(data, nullptr);
}
