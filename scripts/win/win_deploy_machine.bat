@ECHO OFF
SETLOCAL ENABLEDELAYEDEXPANSION
ECHO ===============================================================================
ECHO # %0
ECHO -------------------------------------------------------------------------------

CALL win_arg_parse.bat %*
SET ERR_LVL=%ERRORLEVEL%
IF [%ERR_LVL%] GTR [0] (
    GOTO END
)

SET script_dir=%~dp0
FOR %%F in ("%script_dir%..\..\..\") DO SET AP_PLATFORM_PATH=%%~fF
SET APD_OUT_DIR=/home/ap_machine/build/%BUILD_TYPE%
SET BUILDER=%CONTAINER_NAME%
SET CONTAINER_NAME=%APD_MACHINE%

@REM Create a base docker base image from yocto footfs.at.bz2 file

ECHO Starting docker image
ECHO -------------------------------------------------------------------------------
ECHO - docker image name     : %IMAGE_NAME%
ECHO - docker image tag      : %IMAGE_TAG%
ECHO - docker container name : %CONTAINER_NAME%
ECHO - BUILD_TYPE            : %BUILD_TYPE%
ECHO -------------------------------------------------------------------------------
ECHO - apd r23-11 source dir : %AP_PLATFORM_PATH%dev
ECHO -------------------------------------------------------------------------------

IF [!TARGET_ENV!] == [rtu] (
    GOTO :FOR_RTU
)
@REM Handle -ma allma option
SET APD_MACHINE=%CONTAINER_NAME%
IF [%CONTAINER_NAME%] == [allma] (
    SET APD_MACHINE=ma1 ma2
)

ECHO = Creating docker network
SET NETWORK_NAME=maaz_network
docker network inspect %NETWORK_NAME% > nul 2>&1
IF [%ERRORLEVEL%] == [0] (
    ECHO Network %NETWORK_NAME% exists.
) ELSE (
    ECHO Network %NETWORK_NAME% does not exist.
    docker network create --subnet=192.168.1.0/24 --gateway=192.168.1.1 %NETWORK_NAME%
)
SET IP_ADDRESS=192.168.1.10

FOR %%m in (%APD_MACHINE%) DO (
    ECHO = Stoping docker container %%m if any.
    docker stop %%m

    ECHO = Existing docker container %%m if any.
    docker rm %%m
    
    IF [%%m] == [ma2] (
        SET IP_ADDRESS=192.168.1.20
    )

    ECHO = Creating docker container %%m.
    docker create -ti^
        --privileged^
        --name %%m^
        --network %NETWORK_NAME%^
        --ip !IP_ADDRESS!^
        --entrypoint /bin/bash^
        %IMAGE_NAME%:%IMAGE_TAG%
    SET ERR_LVL=%ERRORLEVEL%
    IF [!ERR_LVL!] NEQ [0] (
        ECHO Docker container %%m create FAILED !
        GOTO ENDING
    )
    ECHO   - Docker container %%m create SUCCESS !
    ECHO -------------------------------------------------------------------------------
    ECHO = Starting docker container %%m.
    docker start %%m
    SET ERR_LVL=%ERRORLEVEL%

    IF [!ERR_LVL!] NEQ [0] (
        ECHO Docker container %%m start FAILED !
        GOTO ENDING
    )
    ECHO   - Docker container %%m start SUCCESS !
    ECHO -------------------------------------------------------------------------------

    ECHO = Compressing %%m sysroot from %BUILDER%.
    docker exec %BUILDER% /bin/bash -c "cd %APD_OUT_DIR%/%%m; rm -rf sysroot.tar.gz; tar -czf sysroot.tar.gz sysroot/"
    SET ERR_LVL=%ERRORLEVEL%

    IF [!ERR_LVL!] NEQ [0] (
        ECHO Compressing %%m sysroot from %BUILDER% FAILED !
        GOTO ENDING
    )
    ECHO   - Compressing %%m sysroot from %BUILDER% SUCCESS !
    ECHO -------------------------------------------------------------------------------

    ECHO = Copying %%m sysroot from %BUILDER% container to host.
    docker cp %BUILDER%:%APD_OUT_DIR%/%%m/sysroot.tar.gz .

    SET ERR_LVL=%ERRORLEVEL%
    IF [!ERR_LVL!] NEQ [0] (
        ECHO Copying %%m sysroot from %BUILDER% container to host FAILED !
        GOTO ENDING
    )
    ECHO   - Copying %%m sysroot from %BUILDER% container to host SUCCESS !
    ECHO -------------------------------------------------------------------------------
    ECHO = Copying %%m sysroot from host to %%m container.
    docker cp ./sysroot.tar.gz %%m:/
    SET ERR_LVL=%ERRORLEVEL%

    IF [!ERR_LVL!] NEQ [0] (
        ECHO Copying %%m sysroot from host to %%m container FAILED !
        GOTO ENDING
    )
    ECHO   - Copying %%m sysroot from host to %%m container SUCCESS !
    ECHO -------------------------------------------------------------------------------

    DEL sysroot.tar.gz

    ECHO = Extracting %%m sysroot to %%m.
    docker exec %%m /bin/bash -c "cd /; tar -xf sysroot.tar.gz; rm sysroot.tar.gz"
    SET ERR_LVL=%ERRORLEVEL%
    IF [!ERR_LVL!] NEQ [0] (
        ECHO Extracting %%m sysroot to %%m FAILED !
        GOTO ENDING
    )
    ECHO   - Extracting %%m sysroot to %%m SUCCESS !
    ECHO -------------------------------------------------------------------------------
)
GOTO :ENDING

:FOR_RTU
ECHO = For deploying ara libs to rtu
SET AAPF_FC_VIR_DIR=%AP_PLATFORM_PATH%\maaz_ap\aapf_fc\vir
IF exist "%AAPF_FC_VIR_DIR%" (
    DEL /q "%AAPF_FC_VIR_DIR%\*.*"
    FOR /d %%i in ("%AAPF_FC_VIR_DIR%\*") DO (
        RMDIR /s /q "%%i"
    )
)

FOR %%m in (%APD_MACHINE%) DO (
    ECHO = Compressing %%m sysroot from %BUILDER%.
    docker exec %BUILDER% /bin/bash -c "cd %APD_OUT_DIR%/%%m; rm -rf sysroot.tar.gz; tar -czf sysroot.tar.gz sysroot/"
    SET ERR_LVL=%ERRORLEVEL%

    IF [!ERR_LVL!] NEQ [0] (
        ECHO Compressing %%m sysroot from %BUILDER% FAILED !
        GOTO ENDING
    )
    ECHO   - Compressing %%m sysroot from %BUILDER% SUCCESS !
    ECHO -------------------------------------------------------------------------------

    ECHO = Copying %%m sysroot from %BUILDER% container to host.
    
    docker cp %BUILDER%:%APD_OUT_DIR%/%%m/sysroot.tar.gz .
    SET ERR_LVL=%ERRORLEVEL%

    IF [!ERR_LVL!] NEQ [0] (
        ECHO Copying %%m sysroot from %BUILDER% container to host FAILED !
        GOTO ENDING
    )
    ECHO   - Copying %%m sysroot from %BUILDER% container to host SUCCESS !
    ECHO -------------------------------------------------------------------------------

    ECHO = Copying %%m sysroot from host to aapf_fc\vir\%%m.
    SET AAPF_FC_VIR_DIR=%AP_PLATFORM_PATH%\maaz_ap\aapf_fc\vir\%%m
    MKDIR "!AAPF_FC_VIR_DIR!"
    COPY "%script_dir%\sysroot.tar.gz" "%AAPF_FC_VIR_DIR%\%%m"
    DEL sysroot.tar.gz
    SET ERR_LVL=%ERRORLEVEL%

    IF [!ERR_LVL!] NEQ [0] (
        ECHO Copying %%m sysroot from host to aapf_fc\vir\%%m. FAILED !
        GOTO ENDING
    )
    ECHO   - Copying %%m sysroot from host to aapf_fc\vir\%%m. SUCCESS !
    ECHO -------------------------------------------------------------------------------
)

GOTO :ENDING

:ENDING
EXIT /B %ERR_LVL%