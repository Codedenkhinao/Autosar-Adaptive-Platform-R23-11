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

#include "gmock/gmock.h"
using ::testing::Mock;
#include "gtest/gtest.h"
#include "diag_base_test.h"

#include "dcm/service/registry/security_registry.h"
using ara::diag::dcm::service::SecurityRegistry;

class NotificationMock
{
public:
    MOCK_METHOD2(Callback,
        void(const SecurityRegistry::ClientAddress,
            const ara::core::Optional<const SecurityRegistry::SecurityLevelType>));
};

struct SecurityRegistryFixture : ara::diag::internal::test::DiagBaseTest
{
    SecurityRegistry registry;
    NotificationMock notificationMock;
};

TEST_F(SecurityRegistryFixture, Adding)
{
    ASSERT_NO_THROW(registry.UpdateSecurityLevel(1, 1));
    ASSERT_TRUE(registry.CurrentSecurityLevel(1).has_value());
    ASSERT_EQ(*registry.CurrentSecurityLevel(1), 1u);

    ASSERT_NO_THROW(registry.UpdateSecurityLevel(2, 3));
    ASSERT_FALSE(registry.CurrentSecurityLevel(1).has_value());
    ASSERT_TRUE(registry.CurrentSecurityLevel(2).has_value());
    ASSERT_EQ(*registry.CurrentSecurityLevel(2), 3u);
}

TEST_F(SecurityRegistryFixture, Modify)
{
    ASSERT_NO_THROW(registry.UpdateSecurityLevel(1, 1));
    ASSERT_NO_THROW(registry.UpdateSecurityLevel(1, 3));
    ASSERT_TRUE(registry.CurrentSecurityLevel(1).has_value());
    ASSERT_EQ(*registry.CurrentSecurityLevel(1), 3u);
}

TEST_F(SecurityRegistryFixture, Delete)
{
    ASSERT_NO_THROW(registry.UpdateSecurityLevel(1, 1));
    ASSERT_NO_THROW(registry.LockEcu(1));
    ASSERT_FALSE(registry.CurrentSecurityLevel(1).has_value());
}

MATCHER_P(IsOptionalValue, n, "")
{
    return arg.has_value() && *arg == static_cast<unsigned>(n);
}
MATCHER(IsNullOptional, "")
{
    return !arg.has_value();
}

TEST_F(SecurityRegistryFixture, Notification)
{
    registry.Subscribe([this](const SecurityRegistry::ClientAddress clientAddress,
                           const ara::core::Optional<const SecurityRegistry::SecurityLevelType> newLevel) {
        notificationMock.Callback(clientAddress, newLevel);
    });

    EXPECT_CALL(notificationMock, Callback(1, IsOptionalValue(1))).Times(1);
    ASSERT_NO_THROW(registry.UpdateSecurityLevel(1, 1));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));

    EXPECT_CALL(notificationMock, Callback(1, IsNullOptional())).Times(1);
    EXPECT_CALL(notificationMock, Callback(2, IsOptionalValue(3))).Times(1);
    ASSERT_NO_THROW(registry.UpdateSecurityLevel(2, 3));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));
}

TEST_F(SecurityRegistryFixture, DeleteNotification)
{
    ASSERT_NO_THROW(registry.UpdateSecurityLevel(1, 1));

    registry.Subscribe([this](const SecurityRegistry::ClientAddress clientAddress,
                           const ara::core::Optional<const SecurityRegistry::SecurityLevelType> newLevel) {
        notificationMock.Callback(clientAddress, newLevel);
    });

    EXPECT_CALL(notificationMock, Callback(1, IsNullOptional())).Times(1);
    ASSERT_NO_THROW(registry.LockEcu(1));
}

TEST_F(SecurityRegistryFixture, NoRepeatNotification)
{
    registry.Subscribe([this](const SecurityRegistry::ClientAddress clientAddress,
                           const ara::core::Optional<const SecurityRegistry::SecurityLevelType> newLevel) {
        notificationMock.Callback(clientAddress, newLevel);
    });

    EXPECT_CALL(notificationMock, Callback(1, IsOptionalValue(1))).Times(1);
    ASSERT_NO_THROW(registry.UpdateSecurityLevel(1, 1));
    ASSERT_NO_THROW(registry.UpdateSecurityLevel(1, 1));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));

    EXPECT_CALL(notificationMock, Callback(1, IsNullOptional())).Times(1);
    ASSERT_NO_THROW(registry.LockEcu(1));
    ASSERT_NO_THROW(registry.LockEcu(1));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));
}

TEST_F(SecurityRegistryFixture, Unsubscribe)
{
    const auto id
        = registry.Subscribe([this](const SecurityRegistry::ClientAddress clientAddress,
                                 const ara::core::Optional<const SecurityRegistry::SecurityLevelType> newLevel) {
              notificationMock.Callback(clientAddress, newLevel);
          });

    EXPECT_CALL(notificationMock, Callback(1, IsOptionalValue(1))).Times(1);
    ASSERT_NO_THROW(registry.UpdateSecurityLevel(1, 1));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));

    registry.Unsubscribe(id);
    EXPECT_CALL(notificationMock, Callback(1, IsNullOptional())).Times(0);
    ASSERT_NO_THROW(registry.LockEcu(1));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));
}

TEST_F(SecurityRegistryFixture, UnsubscribeInCallback)
{
    const SecurityRegistry::SubscriberId id
        = registry.Subscribe([&, this](const SecurityRegistry::ClientAddress clientAddress,
                                 const ara::core::Optional<const SecurityRegistry::SecurityLevelType> newLevel) {
              notificationMock.Callback(clientAddress, newLevel);
              registry.Unsubscribe(id);
          });

    // First notification should come as usual
    EXPECT_CALL(notificationMock, Callback(1, IsOptionalValue(1))).Times(1);
    ASSERT_NO_THROW(registry.UpdateSecurityLevel(1, 1));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));

    // Second notification should not come
    // NB! This test shouldn't hang! If it hangs, then "unsubscription inside callback" doesn't work.
    EXPECT_CALL(notificationMock, Callback(1, IsNullOptional())).Times(0);
    ASSERT_NO_THROW(registry.LockEcu(1));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));
}
