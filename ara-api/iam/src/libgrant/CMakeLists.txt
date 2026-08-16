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

set(LIBRARY_NAME "iam_grant")

add_library(${LIBRARY_NAME} STATIC 
    ${CMAKE_CURRENT_LIST_DIR}/grant.cpp
    ${CMAKE_CURRENT_LIST_DIR}/grant_process.cpp
    ${CMAKE_CURRENT_LIST_DIR}/grant_demo_fc.cpp
    ${CMAKE_CURRENT_LIST_DIR}/grant_json_schema.cpp
    ${CMAKE_CURRENT_LIST_DIR}/grant_parser.cpp
)

add_library(ara::${LIBRARY_NAME} ALIAS ${LIBRARY_NAME})

target_link_libraries(${LIBRARY_NAME}
    PUBLIC
        ara::core-types
        apd::manifestreader
        Boost::boost
        ${Poco_LIBRARIES}
    PRIVATE
        ${ADAPTIVEPLATFORM_LIBRARIES}
)

set (LIB_PUBLIC_HEADER_FILES
    ${PROJECT_SOURCE_DIR}/include/protected/ara/iam/ifc/grant/grant_constants.h
    ${PROJECT_SOURCE_DIR}/include/protected/ara/iam/ifc/grant/grant_process.h
    ${PROJECT_SOURCE_DIR}/include/protected/ara/iam/ifc/grant/grant_demo_fc.h
    ${PROJECT_SOURCE_DIR}/include/protected/ara/iam/ifc/grant/grant.h
    ${PROJECT_SOURCE_DIR}/include/protected/ara/iam/ifc/grant/grant_json_schema.h
    ${PROJECT_SOURCE_DIR}/include/protected/ara/iam/ifc/grant/grant_parser.h
    ${PROJECT_SOURCE_DIR}/include/protected/ara/iam/ifc/grant/grant_serialization_error_domain.h
)

# The files in the private folder are needed in order to provide some methods for creating
# test data for unit testing. The methods are used for other libraries for testing purposes
# as well. The however the private header files are not included in the installation.

target_include_directories(${LIBRARY_NAME}
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/protected>
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/private>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${ADAPTIVEPLATFORM_LIBRARIES}
)

set_target_properties(${LIBRARY_NAME} PROPERTIES
    OUTPUT_NAME "ara_${LIBRARY_NAME}"
    PUBLIC_HEADER "${LIB_PUBLIC_HEADER_FILES}"
    POSITION_INDEPENDENT_CODE ON
    EXPORT_NAME ${LIBRARY_NAME}
)

if(ARA_ENABLE_TESTS)
    set(TEST_TARGET_SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR})
    add_subdirectory(test)
endif()

install(
    TARGETS ${LIBRARY_NAME}
    EXPORT ${PROJECT_NAME}-targets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} 
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ara/iam/ifc/grant
)
