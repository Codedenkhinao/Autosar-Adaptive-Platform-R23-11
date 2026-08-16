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

cmake_minimum_required (VERSION 2.8.1)

######## Project settings ########
PROJECT(system_test)

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

if(DEFINED YOCTO_BUILD)
  find_package(PkgConfig)
  pkg_check_modules(DLT automotive-dlt REQUIRED)
  pkg_check_modules(GMOCK gmock gmock_main REQUIRED)
  find_package(GTest REQUIRED)
else()
  add_subdirectory(external)
endif()

if(NOT GTEST_BOTH_LIBRARIES)
  set(GTEST_BOTH_LIBRARIES GMock::Main)
endif()

if(NOT DLT_LIBRARIES)
  set(DLT_LIBRARIES Dlt::Dlt)
endif()

####### set( CMAKE_VERBOSE_MAKEFILE on )

SET( CMAKE_C_FLAGS  "${CMAKE_C_FLAGS} -g -O0" )
SET( CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} -std=c++14 -g -O0 -DWITH_PRINTS" )


######## Build and include settings ########

option (COMMON_TESTS "With Common tests" ON)
option (DIAG_TESTS "With DIAG tests" ON)
option (DDS_TESTS "With DDS tests" ON)
option (CM_TESTS "With CM tests" ON)
option (EMO_TESTS "With EMO tests" ON)

# Add files for connectivity checker.
if(COMMON_TESTS)
                SET( COMMON_TESTS_SOURCES "./src/framework/diag/do_ip_client.cpp"
                                         "./src/framework/diag/do_ip_packet.cpp"
                                         "./src/framework/diag/diagnostic_tester.cpp"
                                         "./src/framework/diag/uds_message.cpp"
                                         "./src/testcases/common_tests.cpp" )
                SET( COMMON_TESTS_INCLUDES "./inc/diag/" )

else(COMMON_TESTS)
                SET( COMMON_TESTS_SOURCES "" )
                SET( COMMON_TESTS_INCLUDES "" )
endif(COMMON_TESTS)

# Add files for DIAG_Tests test.
if(DIAG_TESTS)
                SET ( DIAG_TESTS_SOURCES "./src/framework/diag/do_ip_client.cpp"
					"./src/framework/diag/do_ip_packet.cpp"
					"./src/framework/diag/diagnostic_tester.cpp"
					"./src/framework/diag/uds_message.cpp"
					"./src/testcases/diag_tests.cpp" )
                SET ( DIAG_TESTS_INCLUDES "./inc/diag/" )
else(DIAG_TESTS)
                SET ( DIAG_TESTS_SOURCES "" )
                SET ( DIAG_TESTS_INCLUDES "" )
endif(DIAG_TESTS)

if(DDS_TESTS)
                SET ( DDS_TESTS_SOURCES "./src/framework/dds/dds_tcp_client.cpp"
					"./src/framework/dds/dds_tcp_stream.cpp"
					"./src/framework/dds/dds1_test_app.cpp"
					"./src/framework/dds/dds2_test_app.cpp"
					"./src/framework/dds/dds3_test_app.cpp"
                                        "./src/framework/diag/do_ip_client.cpp"
					"./src/framework/diag/do_ip_packet.cpp"
					"./src/framework/diag/diagnostic_tester.cpp"
					"./src/framework/diag/uds_message.cpp"
					"./src/testcases/dds_tests.cpp" )
                SET ( DDS_TESTS_INCLUDES "./inc/dds/"
                                         "./inc/diag/" )
    
else(DDS_TESTS)
                SET ( DDS_TESTS_SOURCES "" )
                SET ( DDS_TESTS_INCLUDES "" )
endif(DDS_TESTS)
# Add files for CM_Tests test.
if(CM_TESTS)
                SET( CM_TESTS_SOURCES "./src/framework/diag/do_ip_client.cpp"
                                         "./src/framework/diag/do_ip_packet.cpp"
                                         "./src/framework/diag/diagnostic_tester.cpp"
                                         "./src/framework/diag/uds_message.cpp"
                                         "./src/testcases/cm_tests.cpp" )
                SET( CM_TESTS_INCLUDES "./inc/cm/"
                                        "./inc/diag/" )

else(CM_TESTS)
                SET ( CM_TESTS_SOURCES "" )
                SET ( CM_TESTS_INCLUDES "" )
endif(CM_TESTS)

# Add files for EMO_Tests test.
if(EMO_TESTS)
                SET ( EMO_TESTS_SOURCES "./src/framework/diag/do_ip_client.cpp"
					"./src/framework/diag/do_ip_packet.cpp"
					"./src/framework/diag/diagnostic_tester.cpp"
					"./src/framework/diag/uds_message.cpp"
          "./src/framework/dlt/dlt_message_wrapper.cpp"
          "./src/framework/dlt/dlt_tester.cpp"
          "./src/framework/dlt/dlt_tester_utils.cpp"
					"./src/testcases/emo_tests.cpp" )
                SET ( EMO_TESTS_INCLUDES "./inc/diag/"
          "./inc/dlt/" )
else(EMO_TESTS)
                SET ( EMO_TESTS_SOURCES "" )
                SET ( EMO_TESTS_INCLUDES "" )
endif(EMO_TESTS)

include_directories(
    ./inc/
    $
    ${COMMON_TESTS_INCLUDES}
    ${DIAG_TESTS_INCLUDES}
    ${DDS_TESTS_INCLUDES}
    ${CM_TESTS_INCLUDES}
    ${EMO_TESTS_INCLUDES}
)

link_directories(
)

add_executable(
    system_test
    ${COMMON_TESTS_SOURCES}
    ${DIAG_TESTS_SOURCES}
    ${DDS_TESTS_SOURCES}
    ${CM_TESTS_SOURCES}
    ${EMO_TESTS_SOURCES}
)

TARGET_LINK_LIBRARIES(
    system_test
    ${GTEST_BOTH_LIBRARIES}
    ${DLT_LIBRARIES}
    Threads::Threads
    rt
)
