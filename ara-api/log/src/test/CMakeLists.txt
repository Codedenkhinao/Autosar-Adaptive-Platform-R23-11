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

# projects own public includes
include_directories(${PROJECT_SOURCE_DIR}/include/public)

# We need to gain access to libdlt's header files, but we don't actually want
# to link against libdlt (because we are mocking it).
# We might rely on our own mock implementations having precedence and therefore
# overriding libdlt's symbols, but for additional safety we better don't link
# against libdlt at all.
get_target_property(DltIncludePath PkgConfig::DLT INTERFACE_INCLUDE_DIRECTORIES)
include_directories(
    ${DltIncludePath}
    ${PROJECT_SOURCE_DIR}/include/private)

set(UT_OPTS -Wno-error -Wno-effc++ -Wno-unused-parameter)

add_executable(loggingUT
    test_logging_base.cpp
    test_logging.cpp
    mocklib/dltmock.cpp
)

add_executable(loggingInitUT
    test_logging_base.cpp
    test_logging_init.cpp
    mocklib/dltmock.cpp
)

add_executable(loggingUtilsUT
    test_logging_base.cpp
    test_logging_modes.cpp
    test_logmanager.cpp
    test_logstream.cpp
    test_logger.cpp
    mocklib/dltmock.cpp
)

target_link_libraries(loggingUT
    GTest::Main
    ${GMOCK}
    ara::core-types
    ara::log
)

target_link_libraries(loggingInitUT
    GTest::Main
    ${GMOCK}
    ara::core-types
    ara::log
)

target_link_libraries(loggingUtilsUT
    GTest::Main
    ${GMOCK}
    ara::core-types
    ara::log
)

if(ARA_RUN_TESTS)
    docker_exec_test(loggingUT ${CMAKE_CURRENT_BINARY_DIR})
    docker_exec_test(loggingInitUT ${CMAKE_CURRENT_BINARY_DIR})
    docker_exec_test(loggingUtilsUT ${CMAKE_CURRENT_BINARY_DIR})
endif()

install(TARGETS loggingUT DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR} OPTIONAL)
install(TARGETS loggingInitUT DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR} OPTIONAL)
install(TARGETS loggingUtilsUT DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR} OPTIONAL)
