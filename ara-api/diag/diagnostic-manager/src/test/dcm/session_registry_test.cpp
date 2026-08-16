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

#include "dcm/service/registry/session_registry.h"
using ara::diag::dcm::service::SessionRegistry;
#include "uds/session_type.h"
using ara::diag::uds::SessionType;

class NotificationMock
{
public:
    MOCK_METHOD2(Callback,
        void(const SessionRegistry::ClientAddress, const ara::core::Optional<const SessionRegistry::SessionType>));
};

struct SessionRegistryFixture : ara::diag::internal::test::DiagBaseTest
{
    SessionRegistry registry;
    NotificationMock notificationMock;
};

TEST_F(SessionRegistryFixture, Adding)
{
    ASSERT_NO_THROW(registry.SetSession(1, SessionType::kDefault));
    ASSERT_TRUE(registry.CurrentSession(1).has_value());
    ASSERT_EQ(*registry.CurrentSession(1), SessionType::kDefault);
    ASSERT_EQ(registry.NumberOfElevatedSessions(), 0);

    ASSERT_NO_THROW(registry.SetSession(2, SessionType::kProgramming));
    ASSERT_TRUE(registry.CurrentSession(1).has_value());
    ASSERT_EQ(*registry.CurrentSession(1), SessionType::kDefault);
    ASSERT_TRUE(registry.CurrentSession(2).has_value());
    ASSERT_EQ(*registry.CurrentSession(2), SessionType::kProgramming);
    ASSERT_EQ(registry.NumberOfElevatedSessions(), 1);

    ASSERT_NO_THROW(registry.SetSession(3, SessionType::kExtendedDiagnostic));
    ASSERT_TRUE(registry.CurrentSession(1).has_value());
    ASSERT_EQ(*registry.CurrentSession(1), SessionType::kDefault);
    ASSERT_TRUE(registry.CurrentSession(2).has_value());
    ASSERT_EQ(*registry.CurrentSession(2), SessionType::kProgramming);
    ASSERT_TRUE(registry.CurrentSession(3).has_value());
    ASSERT_EQ(*registry.CurrentSession(3), SessionType::kExtendedDiagnostic);
    ASSERT_EQ(registry.NumberOfElevatedSessions(), 2);
}

TEST_F(SessionRegistryFixture, Modify)
{
    ASSERT_NO_THROW(registry.SetSession(1, SessionType::kDefault));
    ASSERT_NO_THROW(registry.SetSession(2, SessionType::kProgramming));
    ASSERT_NO_THROW(registry.SetSession(3, SessionType::kExtendedDiagnostic));
    ASSERT_EQ(registry.NumberOfElevatedSessions(), 2);
    ASSERT_NO_THROW(registry.SetSession(1, SessionType::kSafetySystemDiagnostic));
    ASSERT_EQ(registry.NumberOfElevatedSessions(), 3);
    ASSERT_TRUE(registry.CurrentSession(1).has_value());
    ASSERT_EQ(*registry.CurrentSession(1), SessionType::kSafetySystemDiagnostic);
    ASSERT_TRUE(registry.CurrentSession(2).has_value());
    ASSERT_EQ(*registry.CurrentSession(2), SessionType::kProgramming);
    ASSERT_TRUE(registry.CurrentSession(3).has_value());
    ASSERT_EQ(*registry.CurrentSession(3), SessionType::kExtendedDiagnostic);

    ASSERT_NO_THROW(registry.SetSession(1, SessionType::kDefault));
    ASSERT_EQ(registry.NumberOfElevatedSessions(), 2);
    ASSERT_TRUE(registry.CurrentSession(1).has_value());
    ASSERT_EQ(*registry.CurrentSession(1), SessionType::kDefault);
}

TEST_F(SessionRegistryFixture, Elevate)
{
    ASSERT_TRUE(registry.TryToElevateSession(1, SessionType::kDefault));
    ASSERT_EQ(registry.NumberOfElevatedSessions(), 0);
    ASSERT_TRUE(registry.TryToElevateSession(2, SessionType::kProgramming));
    ASSERT_EQ(registry.NumberOfElevatedSessions(), 1);
    ASSERT_FALSE(registry.TryToElevateSession(3, SessionType::kExtendedDiagnostic));
    ASSERT_EQ(registry.NumberOfElevatedSessions(), 1);
    ASSERT_TRUE(registry.TryToElevateSession(2, SessionType::kDefault));
    ASSERT_EQ(registry.NumberOfElevatedSessions(), 0);
    ASSERT_TRUE(registry.TryToElevateSession(3, SessionType::kExtendedDiagnostic));
    ASSERT_EQ(registry.NumberOfElevatedSessions(), 1);
}

TEST_F(SessionRegistryFixture, Delete)
{
    ASSERT_NO_THROW(registry.SetSession(1, SessionType::kDefault));
    ASSERT_NO_THROW(registry.SetSession(2, SessionType::kProgramming));
    ASSERT_NO_THROW(registry.SetSession(3, SessionType::kExtendedDiagnostic));
    ASSERT_EQ(registry.NumberOfElevatedSessions(), 2);
    ASSERT_NO_THROW(registry.DeleteSession(1));
    ASSERT_FALSE(registry.CurrentSession(1).has_value());
    ASSERT_TRUE(registry.CurrentSession(2).has_value());
    ASSERT_EQ(*registry.CurrentSession(2), SessionType::kProgramming);
    ASSERT_TRUE(registry.CurrentSession(3).has_value());
    ASSERT_EQ(*registry.CurrentSession(3), SessionType::kExtendedDiagnostic);
    ASSERT_EQ(registry.NumberOfElevatedSessions(), 2);

    ASSERT_NO_THROW(registry.DeleteSession(3));
    ASSERT_FALSE(registry.CurrentSession(1).has_value());
    ASSERT_TRUE(registry.CurrentSession(2).has_value());
    ASSERT_EQ(*registry.CurrentSession(2), SessionType::kProgramming);
    ASSERT_FALSE(registry.CurrentSession(3).has_value());
    ASSERT_EQ(registry.NumberOfElevatedSessions(), 1);
}

MATCHER_P(IsOptionalValue, n, "")
{
    return arg.has_value() && *arg == n;
}
MATCHER(IsNullOptional, "")
{
    return !arg.has_value();
}

TEST_F(SessionRegistryFixture, Notification)
{
    registry.Subscribe([this](const SessionRegistry::ClientAddress clientAddress,
                           const ara::core::Optional<const SessionRegistry::SessionType> newSession) {
        notificationMock.Callback(clientAddress, newSession);
    });

    EXPECT_CALL(notificationMock, Callback(1, IsOptionalValue(SessionType::kDefault))).Times(1);
    ASSERT_NO_THROW(registry.SetSession(1, SessionType::kDefault));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));

    EXPECT_CALL(notificationMock, Callback(2, IsOptionalValue(SessionType::kProgramming))).Times(1);
    ASSERT_NO_THROW(registry.SetSession(2, SessionType::kProgramming));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));

    EXPECT_CALL(notificationMock, Callback(3, IsOptionalValue(SessionType::kExtendedDiagnostic))).Times(1);
    ASSERT_NO_THROW(registry.SetSession(3, SessionType::kExtendedDiagnostic));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));

    EXPECT_CALL(notificationMock, Callback(1, IsOptionalValue(SessionType::kSafetySystemDiagnostic))).Times(1);
    ASSERT_NO_THROW(registry.SetSession(1, SessionType::kSafetySystemDiagnostic));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));
}

TEST_F(SessionRegistryFixture, DeleteNotification)
{
    ASSERT_NO_THROW(registry.SetSession(1, SessionType::kDefault));

    registry.Subscribe([this](const SessionRegistry::ClientAddress clientAddress,
                           const ara::core::Optional<const SessionRegistry::SessionType> newSession) {
        notificationMock.Callback(clientAddress, newSession);
    });

    EXPECT_CALL(notificationMock, Callback(1, IsNullOptional())).Times(1);
    ASSERT_NO_THROW(registry.DeleteSession(1));
}

TEST_F(SessionRegistryFixture, NoRepeatNotification)
{
    registry.Subscribe([this](const SessionRegistry::ClientAddress clientAddress,
                           const ara::core::Optional<const SessionRegistry::SessionType> newSession) {
        notificationMock.Callback(clientAddress, newSession);
    });

    EXPECT_CALL(notificationMock, Callback(1, IsOptionalValue(SessionType::kDefault))).Times(1);
    ASSERT_NO_THROW(registry.SetSession(1, SessionType::kDefault));
    ASSERT_NO_THROW(registry.SetSession(1, SessionType::kDefault));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));

    EXPECT_CALL(notificationMock, Callback(1, IsNullOptional())).Times(1);
    ASSERT_NO_THROW(registry.DeleteSession(1));
    ASSERT_NO_THROW(registry.DeleteSession(1));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));
}

TEST_F(SessionRegistryFixture, Unsubscribe)
{
    const auto id = registry.Subscribe([this](const SessionRegistry::ClientAddress clientAddress,
                                           const ara::core::Optional<const SessionRegistry::SessionType> newSession) {
        notificationMock.Callback(clientAddress, newSession);
    });

    EXPECT_CALL(notificationMock, Callback(1, IsOptionalValue(SessionType::kDefault))).Times(1);
    ASSERT_NO_THROW(registry.SetSession(1, SessionType::kDefault));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));

    registry.Unsubscribe(id);
    EXPECT_CALL(notificationMock, Callback(1, IsNullOptional())).Times(0);
    ASSERT_NO_THROW(registry.DeleteSession(1));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));
}

TEST_F(SessionRegistryFixture, UnsubscribeInCallback)
{
    const SessionRegistry::SubscriberId id
        = registry.Subscribe([&, this](const SessionRegistry::ClientAddress clientAddress,
                                 const ara::core::Optional<const SessionRegistry::SessionType> newSession) {
              notificationMock.Callback(clientAddress, newSession);
              registry.Unsubscribe(id);
          });

    // First notification should come as usual
    EXPECT_CALL(notificationMock, Callback(1, IsOptionalValue(SessionType::kDefault))).Times(1);
    ASSERT_NO_THROW(registry.SetSession(1, SessionType::kDefault));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));

    // Second notification should not come
    // NB! This test shouldn't hang! If it hangs, then "unsubscription inside callback" doesn't work.
    EXPECT_CALL(notificationMock, Callback(1, IsNullOptional())).Times(0);
    ASSERT_NO_THROW(registry.DeleteSession(1));
    ASSERT_TRUE(Mock::VerifyAndClearExpectations(&notificationMock));
}
