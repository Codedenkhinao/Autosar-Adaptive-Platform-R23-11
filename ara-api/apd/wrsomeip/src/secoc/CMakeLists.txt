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


set(LIB_NAME arasecoc)
find_package(ara-core-types REQUIRED)

message(STATUS "Compiler options: ${CMAKE_CXX_FLAGS}")

message(STATUS "Compiler options: ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR} ${INSTALL_DIR}/include")

set(SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/counter_based_freshness.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/error_code.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/pdu_context.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/channel_context.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/protocol_impl.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/runtime.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/secoc_wrapper.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/dummycrypto/dummysigner.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/dummycrypto/dummyverifier.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/dummycrypto/dummykey.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ConfigReader.cpp
)

add_library(${LIB_NAME} SHARED ${SOURCES})

target_include_directories(${LIB_NAME}
    PUBLIC
	$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/src/secoc/inc>		
	$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public>		
)

target_link_libraries(${LIB_NAME}
	${WRS_LIB_NET}
	${WRS_LIB_JSON}
	${WRS_LIB_PTHREAD}
	${WRS_LIB_RT}
	${WRS_LIB_E2E}
	${WRS_LIB_DLT}
	ara::core-types
)

set(PUBLIC_HEADERS
    ${CMAKE_CURRENT_SOURCE_DIR}/inc/secoc_wrapper.h
)

set_target_properties(${LIB_NAME} PROPERTIES PUBLIC_HEADER "${PUBLIC_HEADERS}")
set_target_properties(${LIB_NAME} PROPERTIES POSITION_INDEPENDENT_CODE ON)

set_target_properties(${LIB_NAME} PROPERTIES
	SOVERSION ${PROJECT_VERSION_MAJOR}
	VERSION ${PROJECT_VERSION}
	PUBLIC_HEADER "${HEADER_FILES}"
)

#install(TARGETS ${LIB_NAME}
#        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
#        PUBLIC_HEADER DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")

# -----------------------------
# Generate *-config.cmake file
include(CMakePackageConfigHelpers)

configure_package_config_file(
	${PROJECT_SOURCE_DIR}/files/cmake/apd-wrsomeip-config.cmake.in
	${CMAKE_CURRENT_BINARY_DIR}/apd-wrsomeip-config.cmake
	INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/apd-wrsomeip
	NO_SET_AND_CHECK_MACRO
)
# Generate *-config-version.cmake file
write_basic_package_version_file(
	${CMAKE_CURRENT_BINARY_DIR}/apd-wrsomeip-config-version.cmake
	COMPATIBILITY ExactVersion
)
# Install generated *-config.cmake and *-version.cmake files
install(
	FILES
		${CMAKE_CURRENT_BINARY_DIR}/apd-wrsomeip-config.cmake
		${CMAKE_CURRENT_BINARY_DIR}/apd-wrsomeip-config-version.cmake
	DESTINATION
		${CMAKE_INSTALL_LIBDIR}/cmake/apd-wrsomeip
)

# Install the target themselves
install(
	TARGETS ${LIB_NAME}
	EXPORT apd-wrsomeip-targets
	DESTINATION ${WRS_INSTALL_LIB_DIR}
	PUBLIC_HEADER DESTINATION ${WRS_INSTALL_INC_DIR}/${WRSOMEIP}
)

# Install exported targets, i.e. *-targets.cmake
install(
	EXPORT apd-wrsomeip-targets
	DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/apd-wrsomeip
	NAMESPACE apd::
)
