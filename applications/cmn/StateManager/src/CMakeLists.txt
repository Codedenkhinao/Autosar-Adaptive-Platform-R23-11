
set(APP_NAME StateManager)
set(APP_EXECUTABLE ${APP_NAME})
set(PROC_NAME state_manager)
set(GEN_DEST ${GEN_DEST}/${PROC_NAME})

file(GLOB_RECURSE NET_BINDING_SRC_FILES "${GEN_DEST}/net-bindings/*.cpp")

set(MAIN_src
    ${PROJECT_SOURCE_DIR}/src/main.cpp)

set(PROJECT_SOURCES
    ${PROJECT_SOURCE_DIR}/src/apd/strategies/apd_request_strategy.cpp
    ${PROJECT_SOURCE_DIR}/src/apd/strategies/apd_request_result_strategy.cpp
    ${PROJECT_SOURCE_DIR}/src/apd/strategies/apd_shutdown_strategy.cpp
    ${PROJECT_SOURCE_DIR}/src/apd/strategies/apd_startup_strategy.cpp
    ${PROJECT_SOURCE_DIR}/src/apd/strategies/apd_undefined_fg_state_strategy.cpp
    ${PROJECT_SOURCE_DIR}/src/apd/strategies/apd_update_decision_strategy.cpp
    ${PROJECT_SOURCE_DIR}/src/config/calibration_data.cpp
    ${PROJECT_SOURCE_DIR}/src/em_facade.cpp
    ${PROJECT_SOURCE_DIR}/src/error_handler.cpp
    ${PROJECT_SOURCE_DIR}/src/life_cycle.cpp
    ${PROJECT_SOURCE_DIR}/src/config/machine_manifest.cpp
    ${PROJECT_SOURCE_DIR}/src/state_manager.cpp
    ${PROJECT_SOURCE_DIR}/src/state_request_buffer.cpp
    ${PROJECT_SOURCE_DIR}/src/state_request_processor.cpp
    ${PROJECT_SOURCE_DIR}/src/update_handler.cpp
    ${PROJECT_SOURCE_DIR}/src/service_interfaces/conversion_utils.cpp
    ${PROJECT_SOURCE_DIR}/src/service_interfaces/diagnostic_routines.cpp
    ${PROJECT_SOURCE_DIR}/src/service_interfaces/trigger_in_out.cpp
    ${PROJECT_SOURCE_DIR}/src/service_interfaces/trigger_in.cpp
    ${PROJECT_SOURCE_DIR}/src/service_interfaces/trigger_out.cpp
    ${PROJECT_SOURCE_DIR}/src/service_interfaces/update_request.cpp
    ${PROJECT_SOURCE_DIR}/src/smtool_interaction/smtool_cmd_handler.cpp
    ${PROJECT_SOURCE_DIR}/src/smtool_interaction/smtool_server.cpp
    ${PROJECT_SOURCE_DIR}/src/config/state_machine_parser.cpp
    ${PROJECT_SOURCE_DIR}/src/state_machine_handler.cpp

  ${NET_BINDING_SRC_FILES}
)

add_executable(${APP_EXECUTABLE}
	${PROJECT_SOURCES}
	${MAIN_src}
)

target_include_directories(${APP_NAME}
	PRIVATE ${PROJECT_SOURCE_DIR}/include/
	PRIVATE ${GEN_DEST}/includes/
	PRIVATE ${GEN_DEST}/net-bindings/vsomeip/
  PRIVATE ${VSOMEIP_INCLUDE_DIRS}
)

target_link_libraries (${APP_EXECUTABLE} ${CMAKE_THREAD_LIBS_INIT}
        ara::exec_execution_client ara_com e2exf e2e ara_vsomeipbinding ara::log
        apd::manifestreader
        ara_com
        # ara::phm_client
        ara::exec_state_client
        ara::core
        ara::log
        )

apd_install_app_executable(${APP_NAME} ${APP_EXECUTABLE})

set(CM_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_CM_MANIFEST.json)
apd_install_app_com_manifest(${CMAKE_PROJECT_NAME} ${CM_MANIFEST_FILENAME})

set(EM_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_EM_MANIFEST.json)
apd_install_app_execution_manifest(${CMAKE_PROJECT_NAME} ${EM_MANIFEST_FILENAME})

set(LT_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_LT_MANIFEST.json)
apd_install_app_log_trace_manifest(${CMAKE_PROJECT_NAME} ${LT_MANIFEST_FILENAME})

set(PER_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_PER_MANIFEST.json)
apd_install_app_persistency_manifest(${CMAKE_PROJECT_NAME} ${PER_MANIFEST_FILENAME})

set(SI_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_SI_MANIFEST.json)
apd_install_app_service_instance_manifest(${CMAKE_PROJECT_NAME} ${SI_MANIFEST_FILENAME})

install(FILES ${PROJECT_SOURCE_DIR}/calibration/calibration_data.json PERMISSIONS OWNER_READ GROUP_READ WORLD_READ DESTINATION etc/system)