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

/// @file Temporary file wrapper for testing

#ifndef ARA_IAM_INTERNAL_TEST_TEMPFILEWRAPPER_H_
#define ARA_IAM_INTERNAL_TEST_TEMPFILEWRAPPER_H_

#include <cstdlib>
#include <cstdio>
#include <iostream>
#include <fstream>

class TempFileWrapper
{
public:
    TempFileWrapper(const TempFileWrapper&) = delete;
    TempFileWrapper(TempFileWrapper&&) = delete;

    TempFileWrapper(const char* path = "/tmp/test.XXXXXX", const char* file_name = "test")
    {
        char* tmpl = strdup(path);
        temp_path = mkdtemp(tmpl);

        if (nullptr == temp_path) {
            free(tmpl);
            throw std::exception();
        }
        absolute_file_name = temp_path;
        absolute_file_name += "/";
        absolute_file_name += file_name;
    }

    void Write(const char* data)
    {
        std::ofstream stream;
        stream.open(absolute_file_name);
        stream << data;
        stream.close();
    }

    const char* c_str() const
    {
        return absolute_file_name.c_str();
    }

    ~TempFileWrapper()
    {
        unlink(absolute_file_name.c_str());
        rmdir(temp_path);
        free(temp_path);
        temp_path = nullptr;
    }

private:
    char* temp_path = nullptr;
    std::string absolute_file_name;
};
#endif  // ARA_IAM_INTERNAL_TEST_TEMPFILEWRAPPER_H_
