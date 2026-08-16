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

/**
 * @brief   Definition of UDS service IDs
 * @note    Project: Adaptive Platform Test Applications
 * @ingroup DiagnosticTester
 */

#ifndef LIB_LIBDMCOMMON_INCLUDE_DCM_CONNECTION_UDS_SERVICES_H_
#define LIB_LIBDMCOMMON_INCLUDE_DCM_CONNECTION_UDS_SERVICES_H_

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DIAGNOSTICS
{

/** Enumeration of known UDS service IDs */
enum UdsServices : uint8_t
{
    kUdsService_0x00 = 0x00,
    kUdsService_0x01 = 0x01,
    kUdsService_0x02 = 0x02,
    kUdsService_0x03 = 0x03,
    kUdsService_0x04 = 0x04,
    kUdsService_0x05 = 0x05,
    kUdsService_0x06 = 0x06,
    kUdsService_0x07 = 0x07,
    kUdsService_0x08 = 0x08,
    kUdsService_0x09 = 0x09,
    kUdsService_0x0a = 0x0a,
    kUdsService_0x0b = 0x0b,
    kUdsService_0x0c = 0x0c,
    kUdsService_0x0d = 0x0d,
    kUdsService_0x0e = 0x0e,
    kUdsService_0x0f = 0x0f,

    kDiagnosticSessionControl = 0x10,
    kECUReset = 0x11,

    kUdsService_0x12 = 0x12,
    kUdsService_0x13 = 0x13,

    kClearDiagnosticInformation = 0x14,

    kUdsService_0x15 = 0x15,
    kUdsService_0x16 = 0x16,
    kUdsService_0x17 = 0x17,
    kUdsService_0x18 = 0x18,

    kReadDTCInformation = 0x19,

    kUdsService_0x1a = 0x1a,
    kUdsService_0x1b = 0x1b,
    kUdsService_0x1c = 0x1c,
    kUdsService_0x1d = 0x1d,
    kUdsService_0x1e = 0x1e,
    kUdsService_0x1f = 0x1f,
    kUdsService_0x20 = 0x20,
    kUdsService_0x21 = 0x21,

    kReadDataByIdentifier = 0x22,
    kReadMemoryByAddress = 0x23,
    kReadScalingDataByIdentifier = 0x24,

    kUdsService_0x25 = 0x25,
    kUdsService_0x26 = 0x26,

    kSecurityAccess = 0x27,
    kCommunicationControl = 0x28,

    kUdsService_0x29 = 0x29,

    kReadDataByPeriodicIdentifier = 0x2A,

    kUdsService_0x2b = 0x2b,

    kDynamicallyDefineDataIdentifier = 0x2C,

    kUdsService_0x2d = 0x2d,

    kWriteDataByIdentifier = 0x2E,
    kInputOutputControlByIdentifier = 0x2F,

    kUdsService_0x30 = 0x30,

    kRoutineService = 0x31,

    kUdsService_0x32 = 0x32,
    kUdsService_0x33 = 0x33,

    kRequestDownload = 0x34,
    kRequestUpload = 0x35,
    kTransferData = 0x36,
    kRequestTransferExit = 0x37,
    kRequestFileTransfer = 0x38,

    kUdsService_0x39 = 0x39,
    kUdsService_0x3a = 0x3a,
    kUdsService_0x3b = 0x3b,
    kUdsService_0x3c = 0x3c,

    kWriteMemoryByAddress = 0x3D,
    kTesterPresent = 0x3E,

    kUdsService_0x3f = 0x3f,

    kUdsService_0x40 = 0x40,
    kUdsService_0x41 = 0x41,
    kUdsService_0x42 = 0x42,
    kUdsService_0x43 = 0x43,
    kUdsService_0x44 = 0x44,
    kUdsService_0x45 = 0x45,
    kUdsService_0x46 = 0x46,
    kUdsService_0x47 = 0x47,
    kUdsService_0x48 = 0x48,
    kUdsService_0x49 = 0x49,
    kUdsService_0x4a = 0x4a,
    kUdsService_0x4b = 0x4b,
    kUdsService_0x4c = 0x4c,
    kUdsService_0x4d = 0x4d,
    kUdsService_0x4e = 0x4e,
    kUdsService_0x4f = 0x4f,
    kUdsService_0x50 = 0x50,
    kUdsService_0x51 = 0x51,
    kUdsService_0x52 = 0x52,
    kUdsService_0x53 = 0x53,
    kUdsService_0x54 = 0x54,
    kUdsService_0x55 = 0x55,
    kUdsService_0x56 = 0x56,
    kUdsService_0x57 = 0x57,
    kUdsService_0x58 = 0x58,
    kUdsService_0x59 = 0x59,
    kUdsService_0x5a = 0x5a,
    kUdsService_0x5b = 0x5b,
    kUdsService_0x5c = 0x5c,
    kUdsService_0x5d = 0x5d,
    kUdsService_0x5e = 0x5e,
    kUdsService_0x5f = 0x5f,
    kUdsService_0x60 = 0x60,
    kUdsService_0x61 = 0x61,
    kUdsService_0x62 = 0x62,
    kUdsService_0x63 = 0x63,
    kUdsService_0x64 = 0x64,
    kUdsService_0x65 = 0x65,
    kUdsService_0x66 = 0x66,
    kUdsService_0x67 = 0x67,
    kUdsService_0x68 = 0x68,
    kUdsService_0x69 = 0x69,
    kUdsService_0x6a = 0x6a,
    kUdsService_0x6b = 0x6b,
    kUdsService_0x6c = 0x6c,
    kUdsService_0x6d = 0x6d,
    kUdsService_0x6e = 0x6e,
    kUdsService_0x6f = 0x6f,
    kUdsService_0x70 = 0x70,
    kUdsService_0x71 = 0x71,
    kUdsService_0x72 = 0x72,
    kUdsService_0x73 = 0x73,
    kUdsService_0x74 = 0x74,
    kUdsService_0x75 = 0x75,
    kUdsService_0x76 = 0x76,
    kUdsService_0x77 = 0x77,
    kUdsService_0x78 = 0x78,
    kUdsService_0x79 = 0x79,
    kUdsService_0x7a = 0x7a,
    kUdsService_0x7b = 0x7b,
    kUdsService_0x7c = 0x7c,
    kUdsService_0x7d = 0x7d,
    kUdsService_0x7e = 0x7e,
    kUdsService_0x7f = 0x7f,
    kUdsService_0x80 = 0x80,
    kUdsService_0x81 = 0x81,
    kUdsService_0x82 = 0x82,

    kAccessTimingParameter = 0x83,
    kSecuredDataTransmission = 0x84,
    kControlDTCSetting = 0x85,
    kResponseOnEvent = 0x86,
    kLinkControl = 0x87,

    kUdsService_0x88 = 0x88,
    kUdsService_0x89 = 0x89,
    kUdsService_0x8a = 0x8a,
    kUdsService_0x8b = 0x8b,
    kUdsService_0x8c = 0x8c,
    kUdsService_0x8d = 0x8d,
    kUdsService_0x8e = 0x8e,
    kUdsService_0x8f = 0x8f,
    kUdsService_0x90 = 0x90,
    kUdsService_0x91 = 0x91,
    kUdsService_0x92 = 0x92,
    kUdsService_0x93 = 0x93,
    kUdsService_0x94 = 0x94,
    kUdsService_0x95 = 0x95,
    kUdsService_0x96 = 0x96,
    kUdsService_0x97 = 0x97,
    kUdsService_0x98 = 0x98,
    kUdsService_0x99 = 0x99,
    kUdsService_0x9a = 0x9a,
    kUdsService_0x9b = 0x9b,
    kUdsService_0x9c = 0x9c,
    kUdsService_0x9d = 0x9d,
    kUdsService_0x9e = 0x9e,
    kUdsService_0x9f = 0x9f,
    kUdsService_0xa0 = 0xa0,
    kUdsService_0xa1 = 0xa1,
    kUdsService_0xa2 = 0xa2,
    kUdsService_0xa3 = 0xa3,
    kUdsService_0xa4 = 0xa4,
    kUdsService_0xa5 = 0xa5,
    kUdsService_0xa6 = 0xa6,
    kUdsService_0xa7 = 0xa7,
    kUdsService_0xa8 = 0xa8,
    kUdsService_0xa9 = 0xa9,
    kUdsService_0xaa = 0xaa,
    kUdsService_0xab = 0xab,
    kUdsService_0xac = 0xac,
    kUdsService_0xad = 0xad,
    kUdsService_0xae = 0xae,
    kUdsService_0xaf = 0xaf,
    kUdsService_0xb0 = 0xb0,
    kUdsService_0xb1 = 0xb1,
    kUdsService_0xb2 = 0xb2,
    kUdsService_0xb3 = 0xb3,
    kUdsService_0xb4 = 0xb4,
    kUdsService_0xb5 = 0xb5,
    kUdsService_0xb6 = 0xb6,
    kUdsService_0xb7 = 0xb7,
    kUdsService_0xb8 = 0xb8,
    kUdsService_0xb9 = 0xb9,
    kUdsService_0xba = 0xba,
    kUdsService_0xbb = 0xbb,
    kUdsService_0xbc = 0xbc,
    kUdsService_0xbd = 0xbd,
    kUdsService_0xbe = 0xbe,
    kUdsService_0xbf = 0xbf,
    kUdsService_0xc0 = 0xc0,
    kUdsService_0xc1 = 0xc1,
    kUdsService_0xc2 = 0xc2,
    kUdsService_0xc3 = 0xc3,
    kUdsService_0xc4 = 0xc4,
    kUdsService_0xc5 = 0xc5,
    kUdsService_0xc6 = 0xc6,
    kUdsService_0xc7 = 0xc7,
    kUdsService_0xc8 = 0xc8,
    kUdsService_0xc9 = 0xc9,
    kUdsService_0xca = 0xca,
    kUdsService_0xcb = 0xcb,
    kUdsService_0xcc = 0xcc,
    kUdsService_0xcd = 0xcd,
    kUdsService_0xce = 0xce,
    kUdsService_0xcf = 0xcf,
    kUdsService_0xd0 = 0xd0,
    kUdsService_0xd1 = 0xd1,
    kUdsService_0xd2 = 0xd2,
    kUdsService_0xd3 = 0xd3,
    kUdsService_0xd4 = 0xd4,
    kUdsService_0xd5 = 0xd5,
    kUdsService_0xd6 = 0xd6,
    kUdsService_0xd7 = 0xd7,
    kUdsService_0xd8 = 0xd8,
    kUdsService_0xd9 = 0xd9,
    kUdsService_0xda = 0xda,
    kUdsService_0xdb = 0xdb,
    kUdsService_0xdc = 0xdc,
    kUdsService_0xdd = 0xdd,
    kUdsService_0xde = 0xde,
    kUdsService_0xdf = 0xdf,
    kUdsService_0xe0 = 0xe0,
    kUdsService_0xe1 = 0xe1,
    kUdsService_0xe2 = 0xe2,
    kUdsService_0xe3 = 0xe3,
    kUdsService_0xe4 = 0xe4,
    kUdsService_0xe5 = 0xe5,
    kUdsService_0xe6 = 0xe6,
    kUdsService_0xe7 = 0xe7,
    kUdsService_0xe8 = 0xe8,
    kUdsService_0xe9 = 0xe9,
    kUdsService_0xea = 0xea,
    kUdsService_0xeb = 0xeb,
    kUdsService_0xec = 0xec,
    kUdsService_0xed = 0xed,
    kUdsService_0xee = 0xee,
    kUdsService_0xef = 0xef,
    kUdsService_0xf0 = 0xf0,
    kUdsService_0xf1 = 0xf1,
    kUdsService_0xf2 = 0xf2,
    kUdsService_0xf3 = 0xf3,
    kUdsService_0xf4 = 0xf4,
    kUdsService_0xf5 = 0xf5,
    kUdsService_0xf6 = 0xf6,
    kUdsService_0xf7 = 0xf7,
    kUdsService_0xf8 = 0xf8,
    kUdsService_0xf9 = 0xf9,
    kUdsService_0xfa = 0xfa,
    kUdsService_0xfb = 0xfb,
    kUdsService_0xfc = 0xfc,
    kUdsService_0xfd = 0xfd,
    kUdsService_0xfe = 0xfe,

    kNotSupportedService = 0xFF
};

} /* namespace DIAGNOSTICS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */

#endif /* LIB_LIBDMCOMMON_INCLUDE_DCM_CONNECTION_UDS_SERVICES_H_ */
