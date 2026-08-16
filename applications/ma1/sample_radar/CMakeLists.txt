cmake_minimum_required(VERSION 3.15)
project(sample_radar VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(AUTOSAR/apd)

# Functional Cluster (APIs)
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
find_package(ara-com REQUIRED)
find_package(ara-core REQUIRED)
find_package(ara-log REQUIRED)
find_package(ara-exec-execution-client REQUIRED)

add_definitions(-DHAS_VSOMEIP_BINDING)

set(APP_NAME sample_radar)
set(PROC_NAME sample_radar)
set(GEN_DEST ${GEN_DEST}/${PROC_NAME})

file(GLOB_RECURSE NET_BINDING_SRC_FILES "${GEN_DEST}/net-bindings/*.cpp")

set(MAIN_src
    ${PROJECT_SOURCE_DIR}/src/main_radar.cpp)

set(PROJECT_SOURCES
	${PROJECT_SOURCE_DIR}/src/radar_activity.cpp
	${NET_BINDING_SRC_FILES}
)

add_executable(${APP_NAME}
	${MAIN_src}
	${PROJECT_SOURCES}
)

target_include_directories(${APP_NAME} PRIVATE
	${PROJECT_SOURCE_DIR}/include/
	${GEN_DEST}/includes/
	${GEN_DEST}/net-bindings/vsomeip/
  	${VSOMEIP_INCLUDE_DIRS}
)

target_link_libraries(${APP_NAME}
	ara_com 
	e2exf 
	e2e 
	ara_vsomeipbinding 
	ara::log 
	ara::exec_execution_client 
	ara::core
)

apd_install_app_executable(${APP_NAME} ${APP_NAME})

set(EM_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_EM_MANIFEST.json)
apd_install_app_execution_manifest(${CMAKE_PROJECT_NAME} ${EM_MANIFEST_FILENAME})

set(LT_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_LT_MANIFEST.json)
apd_install_app_log_trace_manifest(${CMAKE_PROJECT_NAME} ${LT_MANIFEST_FILENAME})

set(CM_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_CM_MANIFEST.json)
apd_install_app_com_manifest(${CMAKE_PROJECT_NAME} ${CM_MANIFEST_FILENAME})

set(SI_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_SI_MANIFEST.json)
apd_install_app_service_instance_manifest(${CMAKE_PROJECT_NAME} ${SI_MANIFEST_FILENAME})

set(S2S_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_S2S_MANIFEST.json)
apd_install_app_service_to_signal_manifest(${CMAKE_PROJECT_NAME} ${S2S_MANIFEST_FILENAME})

# E2E protection configs
apd_install_app_file(${CMAKE_PROJECT_NAME} etc ${PROJECT_SOURCE_DIR}/etc/e2e_dataid_mapping.json)
apd_install_app_file(${CMAKE_PROJECT_NAME} etc ${PROJECT_SOURCE_DIR}/etc/e2e_statemachines.json)

