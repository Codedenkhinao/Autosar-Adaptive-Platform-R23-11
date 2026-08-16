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

#include "gtest/gtest.h"
#include "diag_base_test.h"

#include "dummy_middleware/middleware/middleware_stub.h"
#include "dummy_middleware/middleware/proxy_stub.h"

namespace ara
{
namespace diag
{
namespace plugins
{
namespace dummy_middleware
{
namespace middleware
{

class ServiceMock : public SkeletonStub
{ };
class OtherServiceMock : public SkeletonStub
{ };

struct MiddlewareStubTestFixture : ara::diag::internal::test::DiagBaseTest
{
    MiddlewareStub* middleware_;

    std::shared_ptr<ServiceMock> service_;
    std::shared_ptr<ProxyStub> proxy_;

    void SetUp()
    {
        MiddlewareStub::instance_.reset();
        ASSERT_FALSE(MiddlewareStub::instance_);
        middleware_ = MiddlewareStub::GetRuntime();
        service_ = std::make_shared<ServiceMock>();
    }

    void TearDown()
    {
        MiddlewareStub::instance_.reset();
    }

    size_t GetRegistrySize() const
    {
        return middleware_->registry_.size();
    }
};

TEST_F(MiddlewareStubTestFixture, OfferService)
{
    EXPECT_EQ(0, GetRegistrySize());
    MiddlewareStub::InstanceId id;
    EXPECT_NO_THROW(id = middleware_->OfferService(service_, 1));
    // TODO: it is unclear why OfferService returns InstanceId at all.
    // Current implementation simply return the passed value (or throws an exception).
    // Not sure if this is the intended behavior, so no EXPECT_EQ test here, simply
    // ignore the 'unused variable' warning for now.
    (void)id;
    EXPECT_EQ(1, GetRegistrySize());
}

TEST_F(MiddlewareStubTestFixture, OfferService_Duplicate)
{
    EXPECT_EQ(0, GetRegistrySize());
    MiddlewareStub::InstanceId id;
    EXPECT_NO_THROW(id = middleware_->OfferService(service_, 1));
    // TODO: it is unclear why OfferService returns InstanceId at all.
    // Current implementation simply return the passed value (or throws an exception).
    // Not sure if this is the intended behavior, so no EXPECT_EQ test here, simply
    // ignore the 'unused variable' warning for now.
    (void)id;
    EXPECT_EQ(1, GetRegistrySize());
    EXPECT_THROW(id = middleware_->OfferService(service_, 1), std::range_error);
    EXPECT_EQ(1, GetRegistrySize());
}

TEST_F(MiddlewareStubTestFixture, FindService_Empty)
{
    ProxyStub::Ptr proxy;
    EXPECT_THROW(proxy = middleware_->FindService<ProxyStub>(1), std::out_of_range);
}

TEST_F(MiddlewareStubTestFixture, FindService_WrongIndex)
{
    middleware_->OfferService(service_, 1);
    EXPECT_EQ(1, GetRegistrySize());

    ProxyStub::Ptr proxy;
    EXPECT_THROW(proxy = middleware_->FindService<OtherServiceMock>(2), std::out_of_range);
}

TEST_F(MiddlewareStubTestFixture, FindService_WrongType)
{
    middleware_->OfferService(service_, 1);

    ProxyStub::Ptr proxy;
    EXPECT_THROW(proxy = middleware_->FindService<OtherServiceMock>(1), std::runtime_error);
}

TEST_F(MiddlewareStubTestFixture, FindService_OK)
{
    middleware_->OfferService(service_, 1);

    ProxyStub::Ptr proxy;
    EXPECT_NO_THROW(proxy = middleware_->FindService<ProxyStub>(1));
    EXPECT_TRUE(proxy);
}

TEST_F(MiddlewareStubTestFixture, StopOfferService_Empty)
{
    EXPECT_NO_THROW(middleware_->StopOfferService(1));
}

TEST_F(MiddlewareStubTestFixture, StopOfferService_OK)
{
    middleware_->OfferService(service_, 1);
    EXPECT_EQ(1, GetRegistrySize());
    EXPECT_NO_THROW(middleware_->StopOfferService(1));
    EXPECT_EQ(0, GetRegistrySize());
}

} /* namespace middleware */
} /* namespace dummy_middleware */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */
