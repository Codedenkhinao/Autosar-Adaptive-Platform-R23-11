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
project(ara_tsync_daemon VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(AUTOSAR/apd)

set(THREADS_PREFER_PTHREAD_FLAG ON CACHE BOOL "Prefer -pthread flag for building with pthreads")
find_package(ara-tsync REQUIRED)
find_package(ara-core REQUIRED)
find_package(ara-exec-execution-client REQUIRED)
find_package(ara-log REQUIRED)
find_package(apd-manifestreader REQUIRED)
find_package(Threads REQUIRED)

set(APP_NAME "ara_tsync_daemon")
set(APP_EXECUTABLE ${APP_NAME})
set(PROC_NAME "ara_tsync_daemon")
set(GEN_DEST ${GEN_DEST}/${PROC_NAME})

# Define source files
set(EXECUTABLE_SOURCE
      src/tsync_daemon.cpp
      src/ptp.cpp
      src/clock.cpp
      src/raw_socket.cpp
      src/message.cpp
      src/sync_message.cpp
      src/follow_up_message.cpp
)

add_executable(${PROJECT_NAME} ${EXECUTABLE_SOURCE})

include_directories(${PROJECT_SOURCE_DIR}/include/private)

target_link_libraries(${PROJECT_NAME}
    ara::exec_execution_client
    ara::log
    ara::core
    Threads::Threads
    ara::tsync
    rt
	  apd::manifestreader
)

if(ARA_ENABLE_TESTS)
  enable_testing()
  find_package(GTest REQUIRED)
  find_library(GMOCK gmock)
  find_package(apd-testutils REQUIRED)
  add_subdirectory(test)
endif()

# Install Binary
apd_install_app_executable(${PROJECT_NAME} ${PROJECT_NAME})

# Install Execution Manifest
set(EM_CONFIG_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_EM_MANIFEST.json)
apd_install_app_execution_manifest(${CMAKE_PROJECT_NAME} ${EM_CONFIG_FILENAME})

set(LT_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_LT_MANIFEST.json)
apd_install_app_log_trace_manifest(${CMAKE_PROJECT_NAME} ${LT_MANIFEST_FILENAME})

set(TIMESYNC_CONSUMER_INTERFACE_FILENAME ${PROJECT_SOURCE_DIR}/TimeSyncConsumerInterface.json)
apd_install_app_file(${APP_NAME} etc ${TIMESYNC_CONSUMER_INTERFACE_FILENAME})

set(TIMESYNC_PROVIDER_INTERFACE_FILENAME ${PROJECT_SOURCE_DIR}/TimeSyncProviderInterface.json)
apd_install_app_file(${APP_NAME} etc ${TIMESYNC_PROVIDER_INTERFACE_FILENAME})
