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

#ifndef ARA_PER_KVSPARSER_READACCESSOR_WRAPPER_H_
#define ARA_PER_KVSPARSER_READACCESSOR_WRAPPER_H_

#include <cassert>
#include <fstream>

#include "ara/per/read_accessor.h"
#include "ara/per/unique_handle.h"

namespace ara
{
namespace per
{
namespace kvsparser
{

/// @brief A wrapper around the Stream concept of RapidJSON for reading from json files.
class ReadAccessorWrapper
{
public:
    using Ch = std::ofstream::char_type;

    explicit ReadAccessorWrapper(UniqueHandle<ReadAccessor>&& read_accessor)
        : readAccessor_(std::move(read_accessor))
    { }

    Ch Peek() const
    {
        auto result = readAccessor_->PeekChar();
        if (result.HasValue()) {
            return static_cast<Ch>(result.Value());
        } else {
            return '\0';
        }
    }

    Ch Take()
    {
        auto result = readAccessor_->GetChar();
        if (result.HasValue()) {
            return static_cast<Ch>(result.Value());
        } else {
            return '\0';
        }
    }

    std::size_t Tell() const
    {
        return readAccessor_->GetPosition();
    }

    // As we implement the stream concept from RapidJson, we must provide a dummy implementation
    // See http://rapidjson.org/md_doc_stream.html#CustomStream

    void Flush()
    {
        assert(false);
    }

    void Put(Ch)
    {
        assert(false);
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

    ReadAccessorWrapper(const ReadAccessorWrapper&) = delete;
    ReadAccessorWrapper& operator=(const ReadAccessorWrapper&) = delete;

private:
    mutable UniqueHandle<ReadAccessor> readAccessor_;
};

}  // namespace kvsparser
}  // namespace per
}  // namespace ara

#endif  // ARA_PER_KVSPARSER_READACCESSOR_WRAPPER_H_
