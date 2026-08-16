cmake_minimum_required(VERSION 3.15)
project(sample_smart_camera_sensor VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(AUTOSAR/apd)

# Functional Cluster (APIs)
find_package(Threads REQUIRED)
find_package(ara-com REQUIRED)
find_package(ara-core REQUIRED)
find_package(ara-log REQUIRED)
find_package(ara-exec-execution-client REQUIRED)

add_definitions(-DHAS_VSOMEIP_BINDING)

set(APP_NAME sample_smart_camera_sensor)
set(PROC_NAME sample_smart_camera_sensor)
set(GEN_DEST ${GEN_DEST}/${PROC_NAME})

file(GLOB_RECURSE NET_BINDING_SRC_FILES "${GEN_DEST}/net-bindings/*.cpp")


set(APPLICATION_src
  ${PROJECT_SOURCE_DIR}/src/SmartCamera.cpp
  ${PROJECT_SOURCE_DIR}/src/main.cpp
  ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/roadObjectsService.cpp
  ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/staticObjectsService.cpp
  ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/potentiallyMovingObjectsService.cpp
  ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/cameraDetectionsService.cpp
  ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/ultrasonicDetectionsService.cpp
  ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/cameraFeaturesService.cpp
  ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/ultrasonicFeaturesService.cpp
  ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/lidarDetectionsService.cpp
  ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/radarDetectionsService.cpp
  ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/dummyDataGenerator.cpp
  ${NET_BINDING_SRC_FILES}
)

add_executable(${APP_NAME} 
    ${APPLICATION_src}
)

target_include_directories(${APP_NAME} PRIVATE
    ${PROJECT_SOURCE_DIR}/include
    ${GEN_DEST}/includes/
	${GEN_DEST}/net-bindings/vsomeip/
  	${VSOMEIP_INCLUDE_DIRS}
)

target_link_libraries(${CMAKE_PROJECT_NAME} 
    ${CMAKE_THREAD_LIBS_INIT} 
    ${ARA_LIBRARIES} 
    ara_vsomeipbinding
    ara_com 
    e2exf 
    e2e 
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

# E2E protection configs
apd_install_app_file(${CMAKE_PROJECT_NAME} etc ${PROJECT_SOURCE_DIR}/etc/e2e_dataid_mapping.json)
apd_install_app_file(${CMAKE_PROJECT_NAME} etc ${PROJECT_SOURCE_DIR}/etc/e2e_statemachines.json)