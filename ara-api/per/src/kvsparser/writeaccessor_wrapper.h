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

#ifndef ARA_PER_KVSPARSER_WRITEACCESSOR_WRAPPER_H_
#define ARA_PER_KVSPARSER_WRITEACCESSOR_WRAPPER_H_

#include <cassert>
#include <fstream>

#include "ara/core/span.h"
#include "ara/per/read_write_accessor.h"
#include "ara/per/unique_handle.h"

namespace ara
{
namespace per
{
namespace kvsparser
{

/// @brief A wrapper around the Stream concept of RapidJSON for writing to json files.
class WriteAccessorWrapper
{
public:
    using Ch = std::ifstream::char_type;

    explicit WriteAccessorWrapper(UniqueHandle<ReadWriteAccessor>&& write_accessor)
        : writeAccessor_(std::move(write_accessor))
    { }

    void Put(Ch c)
    {
        ara::core::Byte b[1] = {static_cast<ara::core::Byte>(c)};
        writeAccessor_->WriteBinary(b);
    }

    void Flush()
    {
        writeAccessor_->flush();
    }

    // As we implement the stream concept from RapidJson, we must provide a dummy implementation
    // See http://rapidjson.org/md_doc_stream.html#CustomStream

    Ch Peek() const
    {
        assert(false);
        return '\0';
    }

    Ch* PutBegin()
    {
        assert(false);
        return 0;
    }

    std::size_t PutEnd(Ch*)
    {
        assert(false);
        return 0;
    }

    Ch Take()
    {
        assert(false);
        return '\0';
    }

    std::size_t Tell() const
    {
        assert(false);
        return 0;
    }

    WriteAccessorWrapper(const WriteAccessorWrapper&) = delete;
    WriteAccessorWrapper& operator=(const WriteAccessorWrapper&) = delete;

private:
    mutable UniqueHandle<ReadWriteAccessor> writeAccessor_;
};

}  // namespace kvsparser
}  // namespace per
}  // namespace ara

#endif  // ARA_PER_KVSPARSER_WRITEACCESSOR_WRAPPER_H_
