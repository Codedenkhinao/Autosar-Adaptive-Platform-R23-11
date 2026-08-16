@ECHO OFF
SETLOCAL ENABLEDELAYEDEXPANSION

ECHO -------------------------------------------------------------------------------
ECHO Help
ECHO -------------------------------------------------------------------------------
ECHO Script options for DOCKER:
ECHO -din - Docker image name
ECHO        Usage  : -din image-name
ECHO        Options: apdr23_ubuntu (default) --or-- apdr23_yocto
ECHO -dit - Docker image tag
ECHO        Usage  : -dit image-tag
ECHO        Options: latest (default) --or-- your_custom_tag
ECHO -dcn - Docker container name
ECHO        Usage  : -dcn container-name
ECHO        Options: apdr23_builder (default) --or-- your_container_name
ECHO -dnn - Docker network name
ECHO        Usage  : -dnn custom network name
ECHO        Options: blank (default) --or-- maaz_network
ECHO -dca - Docker container address
ECHO        Usage  : -dca ip address in ipv4 format
ECHO        Options: blank (default) --or -- 192.168.1.10 (for ma1) --or-- 
ECHO                 192.168.1.20 (for ma2) --or-- 192.168.1.5 (for debug)
ECHO example:
ECHO     build_docker_yocto.bat -din apdr23_yocto -dit latest -dcn apdr23_builder
ECHO -------------------------------------------------------------------------------
ECHO Script options for APD:
ECHO -ma  - Target machine to build
ECHO        Usage  : -ma machine-name
ECHO        Options: ma1 (default) --or-- ma2 --or-- apdr23_builder --or-- allma --or-- custom_machine_setup
ECHO -bt  - Target build type of APD
ECHO        Usage  : -bt build-type
ECHO        Options: Debug (default) --or-- Release --or-- MinSizeRel --or-- RelWithDebInfo
ECHO -ta  - Target adaptive application to build.
ECHO        Usage  : -ta app-name
ECHO        Options: allapp (default) --or-- ota_client --or-- your_app_name
ECHO -te  - Target environment
ECHO        Usage  : -te target_environment
ECHO        Options: dev (default) --or-- rtu
ECHO -------------------------------------------------------------------------------
EXIT /B 1