cmake_minimum_required(VERSION 3.15)
project(sample_adi_osi_adapter VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(AUTOSAR/apd)

find_package(open_simulation_interface 3.4.0 REQUIRED)

# Functional Cluster (APIs)
find_package(Threads REQUIRED)
find_package(ara-com REQUIRED)
find_package(ara-core REQUIRED)
find_package(ara-log REQUIRED)
find_package(ara-exec-execution-client REQUIRED)

add_definitions(-DHAS_VSOMEIP_BINDING)

set(APP_NAME sample_adi_osi_adapter)
set(PROC_NAME sample_adi_osi_adapter)
set(GEN_DEST ${GEN_DEST}/${PROC_NAME})

file(GLOB_RECURSE NET_BINDING_SRC_FILES "${GEN_DEST}/net-bindings/*.cpp")

set(APPLICATION_src
    ${PROJECT_SOURCE_DIR}/src/osiMappers/CameraFeatureDataMapper.cpp
    ${PROJECT_SOURCE_DIR}/src/osiMappers/DetectedEntityHeaderMapper.cpp
    ${PROJECT_SOURCE_DIR}/src/osiMappers/DetectedItemHeaderMapper.cpp
    ${PROJECT_SOURCE_DIR}/src/osiMappers/DetectedLaneBoundaryMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/DetectedLaneMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/DetectedLaneMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/DetectedMovingObjectMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/DetectedRoadMarkingMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/DetectedStationaryObjectMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/DetectedTrafficLightMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/DetectedTrafficSignMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/FeatureDataMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/GeneralHeaderMapper.cpp
    ${PROJECT_SOURCE_DIR}/src/osiMappers/LaneBoundaryMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/LaneMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/LogicalDetectionDataMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/MovingObjectMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/RoadMarkingMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/SensorDataMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/StaticObjectsMapping.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/StationaryObjectMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/TrafficLightMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/TrafficSignMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/osiMappers/UltrasonicLogicalDetectionDataMapper.cpp 
    ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/roadObjects.cpp
    ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/staticObjects.cpp
    ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/potentiallyMovingObjects.cpp
    ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/cameraDetections.cpp
    ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/cameraFeatures.cpp
    ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/ultrasonicDetections.cpp
    ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/ultrasonicFeatures.cpp
    ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/staticObjects.cpp
    ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/lidarDetections.cpp
    ${PROJECT_SOURCE_DIR}/src/serviceInterfaces/radarDetections.cpp
    ${PROJECT_SOURCE_DIR}/src/main.cpp 
    ${PROJECT_SOURCE_DIR}/src/AdiOsiAdapter.cpp 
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

target_link_libraries(${APP_NAME}
    ${CMAKE_THREAD_LIBS_INIT} 
    ${ARA_LIBRARIES} 
    ara_vsomeipbinding
    ara_com 
    e2exf 
    e2e 
    ara::log 
    ara::exec_execution_client 
    ara::core 
    open_simulation_interface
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