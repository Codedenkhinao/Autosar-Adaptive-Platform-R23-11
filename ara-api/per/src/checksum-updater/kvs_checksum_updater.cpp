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

/// @file
/// @brief Simple tool for recalculating the checksums of "kvs-type" json files

#include <iostream>

#include "ara/per/file_storage.h"
#include "ara/per/kvsparser/json_parser.h"

ara::core::String GetProgramName(ara::core::StringView s)
{
    ara::core::String program(s);
    auto pos = program.find_last_of("\\/");
    return pos == ara::core::String::npos ? program : program.substr(pos + 1);
}

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::cerr << "Opens the given json-file, recalculates and saves all checksums of the KVS objects" << std::endl;
        std::cerr << "Usage: " << GetProgramName(argv[0]) << " 'filename.json'" << std::endl;
        return -1;
    }

    // Read
    auto items = ara::per::kvsparser::parseKvsJson(argv[1], false);
    if (!items) {
        std::cerr << "Failed to load kvs items from:" << argv[1] << std::endl;
        return -1;
    }

    // Write back, the crcs will be updated.
    auto saved = ara::per::kvsparser::writeKvsJson(items.Value(), argv[1], true);
    if (!saved) {
        std::cerr << "Failed to write kvs data with updated checksums to:" << argv[1] << std::endl;
        return -1;
    }

    std::cout << "Successfully updated CRC for:" << argv[1] << std::endl;
    return 0;
}
