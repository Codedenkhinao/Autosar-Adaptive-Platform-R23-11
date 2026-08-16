
set(APP_NAME sample_vsm)
set(PROC_NAME sample_vsm)
set(GEN_DEST ${GEN_DEST}/${PROC_NAME})

file(GLOB_RECURSE NET_BINDING_SRC_FILES "${GEN_DEST}/net-bindings/*.cpp")

set(MAIN_src
    ${PROJECT_SOURCE_DIR}/src/main.cpp)

# add more .cpps here later
set(PROJECT_SOURCES
    ${PROJECT_SOURCE_DIR}/src/find_service.cpp
    ${PROJECT_SOURCE_DIR}/src/vsm_interface_swc.cpp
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

target_link_libraries (${APP_NAME} 
  ${CMAKE_THREAD_LIBS_INIT} 
  ara::exec_execution_client 
  ara_com 
  ara_vsomeipbinding 
  ara::log 
  Boost::filesystem 
  ara::core
  Boost::filesystem
  Boost::thread
  Boost::program_options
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

add_definitions(-DVSM_SAFETY_STATES_FILE="/opt/${APP_NAME}/etc/safety_states.json")
add_definitions(-DVSM_VEH_CHECK_RES_FILE="/opt/${APP_NAME}/etc/vehicle_check_resolution.json")

install(FILES ${PROJECT_SOURCE_DIR}/files/safety_states.json PERMISSIONS OWNER_READ GROUP_READ WORLD_READ DESTINATION opt/${APP_NAME}/etc)
install(FILES ${PROJECT_SOURCE_DIR}/files/vehicle_check_resolution.json PERMISSIONS OWNER_READ GROUP_READ WORLD_READ DESTINATION opt/${APP_NAME}/etc)
