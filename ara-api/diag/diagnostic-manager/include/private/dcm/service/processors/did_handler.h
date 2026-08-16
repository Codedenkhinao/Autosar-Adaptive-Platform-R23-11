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

#ifndef LIB_LIBDMCOMMON_INCLUDE_DCM_SERVICE_PROCESSORS_DID_HANDLER_H_
#define LIB_LIBDMCOMMON_INCLUDE_DCM_SERVICE_PROCESSORS_DID_HANDLER_H_

#include <memory>

#include "ara/diag/uds_transport/protocol_types.h"
#include "uds/session_type.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

enum DidStatus : uint8_t
{
    kEDidNoError = 0x00,
    kEDidNotFound = 0x01,
    kEDidOutOfRange = 0x02,
    kEDidWriteUnsuccessful = 0x03,
    kEDidDataInvalid = 0x04,
    kEDidHandlerNotAvailable = 0x05
};

/**
 * \brief class which provides handling of read/write of data identifiers.
 *
 * \uptrace{SWS_DM_00176} Shall be satisfied by external implementation.
 * \uptrace{SWS_DM_00189} Shall be satisfied by external implementation.
 */
class DidHandler
{
public:
    /**
     * \brief Shared pointer to a DidHandler object.
     */
    typedef std::shared_ptr<DidHandler> Ptr;

    /**
     * \brief Result of writeDataByIdentifier service.
     */
    typedef struct
    {
        DidStatus error_code; /**< \brief error code of WriteDidResult*/
    } WriteDidResult;

    /**
     * \brief Result of readDataByIdentifier service.
     */
    typedef struct
    {
        DidStatus error_code; /**< \brief error code */
        uds_transport::ByteVector data_rec; /**< \brief data of the ReadDidResult */
    } ReadDidResult;

    /**
     * \brief Constructor for DidHandler
     */
    explicit DidHandler(uint16_t data_id)
        : data_id_(data_id)
    { }

    virtual ~DidHandler() = default;

    /**
     * \brief Handler that gets called when reading a specific DID by diagnostic services.
     */
    virtual ReadDidResult HandleReadDid() = 0;

    /**
     * \brief Handler that gets called when writing to a specific DID by diagnostic services.
     */
    virtual WriteDidResult HandleWriteDid(const uds_transport::ByteVector& data_rec) = 0;

    /**
     * @brief Verify whether the given data record is valid for this handler.
     * @return
     */
    virtual WriteDidResult IsDataRecordValid(const uds_transport::ByteVector& data_record) const = 0;

    /**
     * \brief is the did supported to read in the current session?
     */
    virtual bool IsReadDidSupportedInSession(const ara::diag::uds::SessionType session) const = 0;

    /**
     * \brief is the did supported to write in the current session?
     */
    virtual bool IsWriteDidSupportedInSession(const ara::diag::uds::SessionType session) const = 0;

    /**
     * \brief returns the size of the stored DID in bytes.
     */
    virtual size_t GetDataSize() const = 0;

protected:
    /**
     * \brief Id of the DID that this handler is responsible for.
     */
    uint16_t data_id_;
};

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif /* LIB_LIBDMCOMMON_INCLUDE_DCM_SERVICE_PROCESSORS_DID_HANDLER_H_ */
