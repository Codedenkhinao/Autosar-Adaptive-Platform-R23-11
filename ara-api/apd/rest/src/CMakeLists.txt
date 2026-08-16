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

set(LIBRARY_NAME apd_rest)

set(APDREST_SRCS
	header.cpp
	server_factory.cpp
	endpoint.cpp
	allocator.cpp
	server.cpp
	config.cpp
	client.cpp
	client_types.cpp
	uri.cpp
	httpclient.cpp
	httpserver.cpp
	uuid.cpp
	routing/pattern.cpp
	routing/matches.cpp
	routing/route.cpp
	routing/router.cpp
	ogm/object.cpp
	ogm/copy.cpp
	serialize/serialize.cpp
)

add_library(${LIBRARY_NAME} ${APDREST_SRCS})
set_property(TARGET ${LIBRARY_NAME} PROPERTY POSITION_INDEPENDENT_CODE ON)

target_link_libraries(${LIBRARY_NAME}
	PUBLIC
		ara::log
		Poco::Foundation
		Poco::Net
		# One class uses GTest's FRIEND_TEST()
		GTest::GTest
)
# Due to CMake issue #19387, no target is created by the PkgConfig module for header-only libraries such as RapidJSON
# when installing into the default system paths, as is done in typical Yocto builds.
# As a workaround, omit "linking" in that case (which still works, because the headers are then found anyway).
if(TARGET PkgConfig::RapidJSON)
        target_link_libraries(${LIBRARY_NAME} PUBLIC PkgConfig::RapidJSON)
endif()

install(
	TARGETS ${LIBRARY_NAME}
	EXPORT ${PROJECT_NAME}-targets
	ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
	COMPONENT dev
)

include(FindPkgConfig)
if(PKG_CONFIG_FOUND)
	set(LIBRARIES "-l${LIBRARY_NAME}")
	configure_file(${PROJECT_SOURCE_DIR}/files/pkgconfig/${PROJECT_NAME}.pc.in ${PROJECT_NAME}.pc @ONLY)
	install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.pc DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
endif()
