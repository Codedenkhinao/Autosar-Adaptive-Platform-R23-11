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

#include "parsing/vehicle_package_container.h"
#include <boost/iostreams/filtering_streambuf.hpp>
#include <boost/iostreams/copy.hpp>
#include <boost/iostreams/filter/gzip.hpp>
#include <fstream>
#include <zlib.h>
#include "error_domain_vucm.h"
namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

static void AlignBytes(std::uint32_t& length)
{
    uint8_t noOfAlignmentBytes = 0;
    uint8_t remaining_bytes = length % 4;
    if (remaining_bytes > 0) {
        noOfAlignmentBytes = 4 - remaining_bytes;
    }
    length += noOfAlignmentBytes;
}
static ara::core::Vector<uint8_t> ExtractBytes(const ara::core::Vector<uint8_t>& inputData,
    std::uint32_t& offSet,
    const std::uint32_t noOfBytes)
{
    ara::core::Vector<uint8_t> data;
    data.reserve(noOfBytes);
    std::copy_n(inputData.begin() + offSet, noOfBytes, back_inserter(data));
    offSet += noOfBytes;
    return data;
}
static ara::core::String ExtractData(const ara::core::Vector<uint8_t>& inputData,
    std::uint32_t& offSet,
    const std::uint32_t noOfBytes)
{
    ara::core::String data;
    data.reserve(noOfBytes);
    std::copy_n(inputData.begin() + offSet, noOfBytes, back_inserter(data));
    offSet += noOfBytes;
    return data;
}
template <typename T>
static std::uint32_t ExtractBlockSize(const ara::core::Vector<uint8_t>& inputData, std::uint32_t& offSet)
{
    static_assert(std::is_integral<T>::value && std::is_unsigned<T>::value, "DataType should be unsigned");
    T result;
    std::memcpy(&result, inputData.data() + offSet, sizeof(T));
    offSet += sizeof(T);
    return result;
}
ara::core::Result<void> VehiclePackageContainer::ValidateHeader(const ara::core::String& packageName,
    const VPMInternalInfo& info)
{
    offSet_ = 0;
    compressedData_.clear();

    std::ifstream file(packageName.c_str(), std::fstream::in | std::fstream::binary);
    ara::core::Vector<std::uint8_t> data(std::istreambuf_iterator<char>(file), {});

    // Extract and validateMagic String
    ara::core::String magicStr = ExtractData(data, offSet_, kLenMagicStr_);
    if (kMagicString_.compare(magicStr) != 0) {
        log_.LogDebug() << logPrefix_ << magicStr << "Magic String is not matched";
        return ara::core::Result<void>::FromError(VUcmErrc::kUnsupportedPackageFormat);
    }
    uint8_t majorVersion = ExtractBlockSize<uint8_t>(data, offSet_);
    uint8_t minorVersion = ExtractBlockSize<uint8_t>(data, offSet_);
    uint16_t noOfCerts = ExtractBlockSize<uint16_t>(data, offSet_);
    if (info.version_.vmajor_ < majorVersion) {
        return ara::core::Result<void>::FromError(VUcmErrc::kIncompatiblePackageVersion);
    } else if ((info.version_.vmajor_ == majorVersion) && (info.version_.vminor_ < minorVersion)) {
        return ara::core::Result<void>::FromError(VUcmErrc::kIncompatiblePackageVersion);
    }
    ara::core::Vector<ara::core::String> certificates;
    certificates.reserve(noOfCerts);
    for (uint16_t cnt = 0; cnt < noOfCerts; cnt++) {
        uint32_t certSize = ExtractBlockSize<uint32_t>(data, offSet_);
        AlignBytes(certSize);
        // Extract the chain of certificates and store in vector
        ara::core::String certificate = ExtractData(data, offSet_, certSize);
        certificates.push_back(certificate);
    }

    uint32_t uncompressSize = ExtractBlockSize<uint32_t>(data, offSet_);
    static_cast<void>(uncompressSize);

    uint32_t compressSize = ExtractBlockSize<uint32_t>(data, offSet_);

    // Get deflate data
    AlignBytes(compressSize);
    compressedData_ = ExtractBytes(data, offSet_, compressSize);

    ara::ucm::libs::Filesystem fs_;
    ara::ucm::libs::Crypto cryp_{fs_};

    // Verify the certificates chain with Root CA.
    if (!cryp_.VerifyCertChain(certificates)) {
        return ara::core::Result<void>::FromError(VUcmErrc::kAuthenticationFailed);
    }

    // Extract the vehiclepackage data without authentication tag and its length
    ara::core::Vector<std::uint8_t> data_without_auth{data.begin(), data.begin() + offSet_};

    std::uint32_t authTagLen = ExtractBlockSize<uint32_t>(data, offSet_);
    AlignBytes(authTagLen);
    authTag_ = ExtractData(data, offSet_, authTagLen);

    // Validate the vehicle package data
    if (cryp_.CheckSignature(certificates.back(), authTag_, data_without_auth) == false) {
        log_.LogError() << "VehiclePackage authentication failed";
        return ara::core::Result<void>::FromError(VUcmErrc::kAuthenticationFailed);
    } else {
        log_.LogInfo() << "VehiclePackage authentication Success";
    }
    return {};
}
bool VehiclePackageContainer::DecompressVehiclePackage(const ara::core::String& outputFileName)
{
    using namespace boost::iostreams;
    filtering_streambuf<input> in;
    boost::iostreams::zlib_params p;
    p.window_bits = 16 + MAX_WBITS;

    ara::core::Vector<char> tmpData(compressedData_.begin(), compressedData_.end());

    in.push(zlib_decompressor(p));
    in.push(array_source(tmpData.data(), tmpData.size()));

    std::ofstream ofs(outputFileName.c_str(), std::ios::binary);

    try {
        copy(in, ofs);
    } catch (const zlib_error& e) {
        log_.LogError() << "Decompression Failed" << e.what();
        return false;
    }

    return true;
}
}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
