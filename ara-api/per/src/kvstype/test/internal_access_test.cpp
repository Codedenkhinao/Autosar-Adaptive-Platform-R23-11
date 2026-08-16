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
#include <string>

#include "ara/per/test/per_base_test.h"

#include "ara/per/kvstype/kvs_type.h"

#include "ara/per/kvsparser/json_parser.h"
#include "ara/per/kvstype/internal_access.h"
#include "ara/per/kvstype/kvs_type_impl_internal_type.h"

using ara::per::kvsparser::checksum_type_t;
using ara::per::kvstype::InternalAccess;
using ara::per::kvstype::KvsType;
using ara::per::kvstype::KvsTypeInternalType;

namespace ara
{
namespace per
{

/// @brief Simple tests for all InternalAccess getters and setters
struct InternalAccessSimpleTest : test::PerBaseTest
{
    InternalAccessSimpleTest()
        : type_()
    { }

protected:
    KvsType type_;
};

TEST_F(InternalAccessSimpleTest, Checksum)
{
    ASSERT_EQ(static_cast<checksum_type_t>(0u), InternalAccess::GetChecksum(type_));

    const checksum_type_t expected = 1337u;
    InternalAccess::SetChecksum(type_, expected);
    ASSERT_EQ(expected, InternalAccess::GetChecksum(type_));
}

TEST_F(InternalAccessSimpleTest, Documentation)
{
    ASSERT_EQ(ara::core::String(""), InternalAccess::GetDocumentation(type_));

    const ara::core::String expected = "This is a test!";
    InternalAccess::SetDocumentation(type_, expected);
    ASSERT_EQ(expected, InternalAccess::GetDocumentation(type_));
}

TEST_F(InternalAccessSimpleTest, InternalType)
{
    ASSERT_EQ(KvsType::Type::kObject, InternalAccess::GetInternalType(type_));

    const KvsType::Type expected = KvsType::Type::kNotSupported;
    InternalAccess::SetInternalType(type_, expected);
    ASSERT_EQ(expected, InternalAccess::GetInternalType(type_));
}

TEST_F(InternalAccessSimpleTest, InternalValue)
{
    ASSERT_EQ(KvsTypeInternalType::InternalType::kNotSet, InternalAccess::GetInternalValue(type_).GetType());

    KvsTypeInternalType overwriteCurrentInternalValue(static_cast<std::uint64_t>(1337u));
    InternalAccess::SetInternalValue(type_, overwriteCurrentInternalValue);
    ASSERT_EQ(KvsTypeInternalType::InternalType::kUInt64, InternalAccess::GetInternalValue(type_).GetType());
}

TEST_F(InternalAccessSimpleTest, Key)
{
    ASSERT_EQ(ara::core::String(""), InternalAccess::GetKey(type_));

    const ara::core::String expected = "This is a test!";
    InternalAccess::SetKey(type_, expected);
    ASSERT_EQ(expected, InternalAccess::GetKey(type_));
}

TEST_F(InternalAccessSimpleTest, Status)
{
    ASSERT_EQ(KvsType::Status::kNotFound, InternalAccess::GetStatus(type_));

    const KvsType::Status expected = KvsType::Status::kIntegrityCorrupted;
    InternalAccess::SetStatus(type_, expected);
    ASSERT_EQ(expected, InternalAccess::GetStatus(type_));
}

TEST_F(InternalAccessSimpleTest, GetType)
{
    ASSERT_EQ(KvsType::Type::kObject, InternalAccess::GetType(type_));
}

TEST_F(InternalAccessSimpleTest, getKvsTypeAsString)
{
    ASSERT_EQ(ara::core::String("string"), InternalAccess::getKvsTypeAsString(type_, KvsType::Type::kString));
}

TEST_F(InternalAccessSimpleTest, getKvsTypeFromString)
{
    ASSERT_EQ(KvsType::Type::kString, InternalAccess::getKvsTypeFromString(type_, "string"));
}

}  // namespace per
}  // namespace ara
