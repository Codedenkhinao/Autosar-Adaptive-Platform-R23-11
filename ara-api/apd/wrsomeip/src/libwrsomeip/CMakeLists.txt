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

set(LIB_NAME ${WRSOMEIP})
set(SRC_FILES
	appSrvList.c
	localClientEndpoint.c
	localServerEndpoint.c
	serviceList.c
	serviceApplication.c
	serviceEntryType.c
	eventGroupEntryType.c
	someipMessage.c
	someipPayload.c
	someipSerial.c
	someipTimer.c
	tcpClientEndpoint.c
	tcpServerEndpoint.c
	udpClientEndpoint.c
	udpServerEndpoint.c
	someipConfiguration.c
	someipLogger.c
	someipUtil.c
	someipService.c
)

add_library(${LIB_NAME} SHARED ${SRC_FILES})

target_include_directories(${LIB_NAME}
	PUBLIC
		$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/public>
		$<INSTALL_INTERFACE:include>
		$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/src/secoc/inc>		
)

target_link_libraries(${LIB_NAME}
	${WRS_LIB_NET}
	${WRS_LIB_JSON}
	${WRS_LIB_PTHREAD}
	${WRS_LIB_RT}
	${WRS_LIB_E2E}
	${WRS_LIB_DLT}
	${WRS_LIB_SECOC}
)

# target_compile_definitions(${LIB_NAME}
# 	PUBLIC
# 		# This is the only logging setup that is currently working
# 		SOMEIP_LOCAL_LOGGING_ONLY
# )

set(HEADER_FILES
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/appSrvList.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/eventGroupEntryType.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/localClientEndpoint.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/localServerEndpoint.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/osal.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/routerManager.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/serviceApplication.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/serviceDiscovery.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/serviceEntryType.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/serviceList.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/someipConfiguration.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/someipMessage.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/someipPayload.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/someipSdTypes.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/someipSerial.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/someipTimer.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/someipTypes.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/tcpClientEndpoint.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/tcpServerEndpoint.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/udpClientEndpoint.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/udpServerEndpoint.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/wrsomeip.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/someipLogger.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/someipUtil.h
	${PROJECT_SOURCE_DIR}/include/public/wrsomeip/someipService.h
)

set_target_properties(${LIB_NAME} PROPERTIES
	SOVERSION ${PROJECT_VERSION_MAJOR}
	VERSION ${PROJECT_VERSION}
	PUBLIC_HEADER "${HEADER_FILES}"
)

add_library(apd::wrsomeip ALIAS ${LIB_NAME})

if(ARA_ENABLE_TESTS)
	add_subdirectory(test)
endif()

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
