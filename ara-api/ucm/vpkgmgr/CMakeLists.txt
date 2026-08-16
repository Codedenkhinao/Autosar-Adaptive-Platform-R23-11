#  --------------------------------------------------------------------------
#  |              _    _ _______     .----.      _____         _____        |
#  |         /\  | |  | |__   __|  .  ____ .    / ____|  /\   |  __ \       |
#  |        /  \ | |  | |  | |    .  / __ \ .  | (___   /  \  | |__) |      |
#  |       / /\ \| |  | |  | |   .  / / / / v   \___ \ / /\ \ |  _  /       |
#  |      / /__\ \ |__| |  | |   . / /_/ /  .   ____) / /__\ \| | \ \       |
#  |     /________\____/   |_|   ^ \____/  .   |_____/________\_|  \_\      |
#  |                              . _ _  .                                  |
#  --------------------------------------------------------------------------
#
#  All Rights Reserved.
#  Any use of this source code is subject to a license agreement with the
#  AUTOSAR development cooperation.
#  More information is available at www.autosar.org.
#
#  Disclaimer
#
#  This work (specification and/or software implementation) and the material
#  contained in it, as released by AUTOSAR, is for the purpose of information
#  only. AUTOSAR and the companies that have contributed to it shall not be
#  liable for any use of the work.
#
#  The material contained in this work is protected by copyright and other
#  types of intellectual property rights. The commercial exploitation of the
#  material contained in this work requires a license to such intellectual
#  property rights.
#
#  This work may be utilized or reproduced without any modification, in any
#  form or by any means, for informational purposes only. For any other
#  purpose, no part of the work may be utilized or reproduced, in any form
#  or by any means, without permission in writing from the publisher.
#
#  The work has been developed for automotive applications only. It has
#  neither been developed, nor tested for non-automotive applications.
#
#  The word AUTOSAR and the AUTOSAR logo are registered trademarks.
#  --------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.15)

project(vehicle_package_manager VERSION 1.0.0 LANGUAGES CXX)

include(AUTOSAR/apd)

# Hawkbit
find_package(PkgConfig REQUIRED)

# Import ARA
message(STATUS "Importing Dependencies")

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads)
find_package(Boost 1.60.0 REQUIRED COMPONENTS system filesystem thread iostreams)
find_package(Poco COMPONENTS Foundation Zip REQUIRED)

# ara::com API
find_package(ara-log REQUIRED)
find_package(ara-com REQUIRED)
find_package(ara-core REQUIRED)

# ara::exec API
find_package(ara-exec-execution-client REQUIRED)

# ara::per API
find_package(ara-per REQUIRED)

find_package(apd-manifestreader REQUIRED)

find_package(ara-ucm-libs REQUIRED)


include(GNUInstallDirs)

add_definitions(-DHAS_VSOMEIP_BINDING)

# block size for TransferStart method
add_definitions(-DUCM_DATA_BLOCK_SIZE=1024)

add_subdirectory(src)
