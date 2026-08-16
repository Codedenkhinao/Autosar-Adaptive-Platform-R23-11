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

#include "common/exception/service_validation_not_found.h"
#include "common/exception/insufficient_buffer_size_exception.h"
#include "common/exception/io_exception.h"
#include "common/exception/lookup_table_entry_not_found_exception.h"
#include "common/exception/no_connection_found_exception.h"
#include "common/exception/nrc_exception.h"
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;

namespace ara
{
namespace diag
{

TEST(InsufficientBufferSizeException, Throw)
{
    EXPECT_THROW(throw exception::InsufficientBufferSizeException(), std::exception);
}

TEST(IOException, Throw)
{
    EXPECT_THROW(throw exception::IOException(), std::exception);
}

TEST(LookupTableEntryNotFoundException, Throw)
{
    EXPECT_THROW(throw exception::LookupTableEntryNotFoundException(1), std::exception);
}

TEST(NoConnectionFoundException, Throw)
{
    EXPECT_THROW(throw exception::NoConnectionFoundException(), std::exception);
}

TEST(NrcException, Throw)
{
    EXPECT_THROW(throw exception::NrcException(UdsNegativeResponseCode::kGeneralReject), std::exception);
}

TEST(ServiceValidationNotFound, Throw)
{
    EXPECT_THROW(throw common::exception::ServiceValidationNotFound("Test1"), std::exception);
}

TEST(NrcException, What)
{
    exception::NrcException exception(static_cast<UdsNegativeResponseCode>(1));
    EXPECT_STREQ(exception.what(), "NRC Error (1)");
}

} /* namespace diag */
} /* namespace ara */
