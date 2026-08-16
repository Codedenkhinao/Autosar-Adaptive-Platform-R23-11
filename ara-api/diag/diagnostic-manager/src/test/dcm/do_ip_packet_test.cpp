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
using std::make_unique;
#include "netinet/in.h"

#include "ara/core/array.h"

#include "gtest/gtest.h"
#include "diag_base_test.h"

#include "connection/do_ip_packet.h"
using ara::diag::dcm::connection::DoIpPacket;
using ara::diag::dcm::connection::DoIpProtocolVersions;
using ara::diag::dcm::connection::kDoIp_HeaderTotal_fields;
using ara::diag::dcm::connection::kDoIp_ProtocolVersion_length;
using ara::diag::dcm::connection::kDoIp_InvProtocolVersion_length;
using ara::diag::dcm::connection::kDoIp_PayloadType_length;
using ara::diag::dcm::connection::kDoIp_PayloadLength_length;
using ara::diag::dcm::connection::kIncorrectPatternFormat;
using ara::diag::dcm::connection::kOutOfMemory;

namespace
{
const uint16_t kLogicalAddress = 0xAAAA;
}

struct DoIpPacketTest
    : ara::diag::internal::test::DiagBaseTest
    , ::testing::WithParamInterface<DoIpPacket::ByteOrder>
{
    DoIpPacket::ByteOrder byte_order_;
    std::unique_ptr<DoIpPacket> packet_1_;
    std::unique_ptr<DoIpPacket> reference_packet_;

    void SetUp()
    {
        byte_order_ = GetParam();
        packet_1_ = std::make_unique<DoIpPacket>(byte_order_, kLogicalAddress);
        reference_packet_ = std::make_unique<DoIpPacket>(byte_order_, kLogicalAddress);
    }
};

TEST_P(DoIpPacketTest, IsProtocolVersionSupported)
{
    reference_packet_->SetProtocolVersion(DoIpProtocolVersions::kDoIpIsoDis13400_2_2010);
    ASSERT_FALSE(reference_packet_->IsProtocolVersionSupported());
    reference_packet_->SetProtocolVersion(DoIpProtocolVersions::kDoIpIsoDis13400_2_2012);
    ASSERT_TRUE(reference_packet_->IsProtocolVersionSupported());
}

TEST_P(DoIpPacketTest, SetPayloadLength)
{
    EXPECT_EQ(packet_1_->payload_length_, 0u);
    EXPECT_EQ(nullptr, packet_1_->payload_.data());
    EXPECT_EQ(packet_1_->payload_.size(), 0u);

    packet_1_->SetPayloadLength(5);
    EXPECT_EQ(packet_1_->payload_length_, 5u);
    EXPECT_NE(nullptr, packet_1_->payload_.data());
    EXPECT_EQ(packet_1_->payload_.size(), 5u);

    packet_1_->SetPayloadLength(0);
    EXPECT_EQ(packet_1_->payload_length_, 0u);
    EXPECT_NE(nullptr, packet_1_->payload_.data());
    EXPECT_EQ(packet_1_->payload_.size(), 0u);
}

TEST_P(DoIpPacketTest, GetScatterArray)
{
    ara::core::Array<struct iovec, kDoIp_HeaderTotal_fields> scatter_array(packet_1_->GetScatterArray());

    ASSERT_EQ(packet_1_->payload_.data(), nullptr);

    ASSERT_EQ(scatter_array[0].iov_len, kDoIp_ProtocolVersion_length);
    const auto pVer = static_cast<DoIpPacket::ProtocolVersion*>(scatter_array[0].iov_base);
    ASSERT_NE(pVer, nullptr);
    EXPECT_EQ(*pVer, packet_1_->GetProtocolVersion());
    ASSERT_EQ(scatter_array[1].iov_len, kDoIp_InvProtocolVersion_length);
    const auto pInvVer = static_cast<DoIpPacket::ProtocolVersion*>(scatter_array[1].iov_base);
    ASSERT_NE(pInvVer, nullptr);
    EXPECT_EQ(*pInvVer, packet_1_->GetInverseProtocolVersion());
    ASSERT_EQ(scatter_array[2].iov_len, kDoIp_PayloadType_length);
    const auto pPayloadType = static_cast<DoIpPacket::PayloadType*>(scatter_array[2].iov_base);
    ASSERT_NE(pPayloadType, nullptr);
    EXPECT_EQ(*pPayloadType, packet_1_->payload_type_);
    ASSERT_EQ(scatter_array[3].iov_len, kDoIp_PayloadLength_length);
    const auto pPayloadLength = static_cast<DoIpPacket::PayloadLength*>(scatter_array[3].iov_base);
    ASSERT_NE(pPayloadLength, nullptr);
    EXPECT_EQ(*pPayloadLength, packet_1_->payload_length_);
    ASSERT_EQ(scatter_array[4].iov_len, packet_1_->payload_length_);
    EXPECT_EQ(scatter_array[4].iov_base, nullptr);
}

TEST_P(DoIpPacketTest, ConstructNACK_INCORRECT_PATTERN_FORMAT)
{
    DoIpPacket nack{packet_1_->ConstructNack(kIncorrectPatternFormat)};
    EXPECT_EQ(nack.payload_type_, 0u);
    EXPECT_EQ(nack.payload_length_, 1u);
    EXPECT_NE(nullptr, nack.payload_.data());
    EXPECT_EQ(*nack.payload_.data(), kIncorrectPatternFormat);
}

TEST_P(DoIpPacketTest, ConstructNACK_OUT_OF_MEMORY)
{
    DoIpPacket nack{packet_1_->ConstructNack(kOutOfMemory)};
    EXPECT_EQ(nack.payload_type_, 0u);
    EXPECT_EQ(nack.payload_length_, 1u);
    EXPECT_NE(nullptr, nack.payload_.data());
    EXPECT_EQ(*nack.payload_.data(), kOutOfMemory);
}

TEST_P(DoIpPacketTest, Hton_null)
{
    EXPECT_NO_THROW(packet_1_->Hton());
    EXPECT_EQ(reference_packet_->GetProtocolVersion(), packet_1_->GetProtocolVersion());
    EXPECT_EQ(reference_packet_->GetInverseProtocolVersion(), packet_1_->GetInverseProtocolVersion());
    EXPECT_EQ(reference_packet_->payload_type_, packet_1_->payload_type_);
    EXPECT_EQ(reference_packet_->payload_length_, packet_1_->payload_length_);
    EXPECT_EQ(reference_packet_->payload_.data(), packet_1_->payload_.data());
    EXPECT_EQ(nullptr, packet_1_->payload_.data());
}

INSTANTIATE_TEST_CASE_P(DoIpPacketByteOrder,
    DoIpPacketTest,
    ::testing::Values(DoIpPacket::kHost, DoIpPacket::kNetwork));

TEST(DoIpPacket, Hton_pattern)
{
    DoIpPacket packet1{DoIpPacket::kHost, kLogicalAddress};
    DoIpPacket reference_packet{DoIpPacket::kHost, kLogicalAddress};

    packet1.SetProtocolVersion(0xDE);
    packet1.payload_type_ = 0xBE;
    packet1.SetPayloadLength(0x1F);

    reference_packet.SetProtocolVersion(packet1.GetProtocolVersion());
    reference_packet.payload_type_ = packet1.payload_type_;
    reference_packet.payload_length_ = packet1.payload_length_;
    reference_packet.payload_.insert(
        reference_packet.payload_.begin(), packet1.payload_.begin(), packet1.payload_.end());

    EXPECT_EQ(packet1.GetProtocolVersion(), reference_packet.GetProtocolVersion());
    EXPECT_EQ(packet1.GetInverseProtocolVersion(), reference_packet.GetInverseProtocolVersion());
    EXPECT_EQ(packet1.payload_type_, reference_packet.payload_type_);
    EXPECT_EQ(packet1.payload_length_, reference_packet.payload_length_);
    EXPECT_EQ(packet1.payload_, reference_packet.payload_);

    EXPECT_NO_THROW(packet1.Hton());
    EXPECT_EQ(packet1.GetProtocolVersion(), reference_packet.GetProtocolVersion());
    EXPECT_EQ(packet1.GetInverseProtocolVersion(), reference_packet.GetInverseProtocolVersion());
    EXPECT_NE(packet1.payload_type_, reference_packet.payload_type_);
    EXPECT_EQ(packet1.payload_type_, htons(reference_packet.payload_type_));
    EXPECT_NE(packet1.payload_length_, reference_packet.payload_length_);
    EXPECT_EQ(packet1.payload_length_, htonl(reference_packet.payload_length_));
    EXPECT_EQ(packet1.payload_, reference_packet.payload_);

    // Nothing may change after a second invocation
    EXPECT_NO_THROW(packet1.Hton());
    EXPECT_EQ(packet1.GetProtocolVersion(), reference_packet.GetProtocolVersion());
    EXPECT_EQ(packet1.GetInverseProtocolVersion(), reference_packet.GetInverseProtocolVersion());
    EXPECT_NE(packet1.payload_type_, reference_packet.payload_type_);
    EXPECT_EQ(packet1.payload_type_, htons(reference_packet.payload_type_));
    EXPECT_NE(packet1.payload_length_, reference_packet.payload_length_);
    EXPECT_EQ(packet1.payload_length_, htonl(reference_packet.payload_length_));
    EXPECT_EQ(packet1.payload_, reference_packet.payload_);

    EXPECT_NO_THROW(packet1.Ntoh());
    EXPECT_EQ(packet1.GetProtocolVersion(), reference_packet.GetProtocolVersion());
    EXPECT_EQ(packet1.GetInverseProtocolVersion(), reference_packet.GetInverseProtocolVersion());
    EXPECT_EQ(packet1.payload_type_, reference_packet.payload_type_);
    EXPECT_EQ(packet1.payload_length_, reference_packet.payload_length_);
    EXPECT_EQ(packet1.payload_, reference_packet.payload_);

    // Nothing may change after a second invocation
    EXPECT_NO_THROW(packet1.Ntoh());
    EXPECT_EQ(packet1.GetProtocolVersion(), reference_packet.GetProtocolVersion());
    EXPECT_EQ(packet1.GetInverseProtocolVersion(), reference_packet.GetInverseProtocolVersion());
    EXPECT_EQ(packet1.payload_type_, reference_packet.payload_type_);
    EXPECT_EQ(packet1.payload_length_, reference_packet.payload_length_);
    EXPECT_EQ(packet1.payload_, reference_packet.payload_);

    // Test conversion in the other direction
    EXPECT_NO_THROW(packet1.Hton());
    EXPECT_EQ(packet1.GetProtocolVersion(), reference_packet.GetProtocolVersion());
    EXPECT_EQ(packet1.GetInverseProtocolVersion(), reference_packet.GetInverseProtocolVersion());
    EXPECT_NE(packet1.payload_type_, reference_packet.payload_type_);
    EXPECT_EQ(packet1.payload_type_, htons(reference_packet.payload_type_));
    EXPECT_NE(packet1.payload_length_, reference_packet.payload_length_);
    EXPECT_EQ(packet1.payload_length_, htonl(reference_packet.payload_length_));
    EXPECT_EQ(packet1.payload_, reference_packet.payload_);

    EXPECT_NO_THROW(packet1.Ntoh());
    EXPECT_EQ(packet1.GetProtocolVersion(), reference_packet.GetProtocolVersion());
    EXPECT_EQ(packet1.GetInverseProtocolVersion(), reference_packet.GetInverseProtocolVersion());
    EXPECT_EQ(packet1.payload_type_, reference_packet.payload_type_);
    EXPECT_EQ(packet1.payload_length_, reference_packet.payload_length_);
    EXPECT_EQ(packet1.payload_, reference_packet.payload_);
}
