@ECHO OFF
SETLOCAL ENABLEDELAYEDEXPANSION

ECHO ===============================================================================
ECHO # %0
ECHO -------------------------------------------------------------------------------

CALL win_arg_parse.bat %*
SET ERR_LVL=%ERRORLEVEL%
IF [%ERR_LVL%] GTR [0] (
    GOTO ENDING
)

SET APD_DIR=%CD%\..\..\

@REM Handling specific machine argument
IF [%APD_MACHINE%] == [] (
    SET CONTAINER_NAME=%CONTAINER_NAME%
) ELSE (
    SET CONTAINER_NAME=%APD_MACHINE%
)

@REM Create a base podman base image from yocto footfs.at.bz2 file

ECHO Creating podman container
ECHO -------------------------------------------------------------------------------
ECHO - podman image name     : %IMAGE_NAME%
ECHO - podman image tag      : %IMAGE_TAG%
ECHO - podman container name : %CONTAINER_NAME%
ECHO -------------------------------------------------------------------------------
ECHO - apd r23-11 source dir : %APD_DIR%
ECHO -------------------------------------------------------------------------------

ECHO = Creating podman network %DOCKER_NET_NAME%
podman network inspect %DOCKER_NET_NAME% > nul 2>&1
IF [%ERRORLEVEL%] EQU [0] (
    ECHO Network %DOCKER_NET_NAME% exists.
) ELSE (
    ECHO Network %DOCKER_NET_NAME% does not exist.
    podman network create --subnet=192.168.1.0/24 --gateway=192.168.1.1 %DOCKER_NET_NAME%
)

@REM Set default ip address to ma1
SET CONTAINER_ADD=192.168.1.10
SET APD_MACHINE=ma1
IF [%CONTAINER_NAME%] == [ma2] (
    SET CONTAINER_ADD=192.168.1.20
    SET APD_MACHINE=ma2
)
IF [%CONTAINER_NAME%] == [debug] (
    SET CONTAINER_ADD=192.168.1.5
)

@REM Handle -ma allma option
IF [%CONTAINER_NAME%] == [allma] (
    SET APD_MACHINE=ma1 ma2
)

@REM Stop the target container
ECHO = Stoping podman container %CONTAINER_NAME% if any.
podman stop %CONTAINER_NAME%

@REM Exit the target container
ECHO = Existing podman container %CONTAINER_NAME% if any.
podman rm %CONTAINER_NAME%

SET ERR_LVL=0
ECHO = Creating docpodmanker container %CONTAINER_NAME%.
@REM Handling debug contianer.
IF [%CONTAINER_NAME%] == [debug] (
    podman run -ti^
        --privileged^
        --name %CONTAINER_NAME%^
        -v "%APD_DIR%\:/home/MAAZ_AP/"^
        --network %DOCKER_NET_NAME%^
        --ip !CONTAINER_ADD!^
        --entrypoint /bin/bash^
        %IMAGE_NAME%:%IMAGE_TAG%
    SET ERR_LVL=%ERRORLEVEL%
) ELSE (
    @REM Handling apdr23_builder container.
    IF [%CONTAINER_NAME%] == [apdr23_builder] (
        podman create -it^
            --privileged^
            --name %CONTAINER_NAME%^
            -v "%APD_DIR%\:/home/MAAZ_AP/"^
            --entrypoint /bin/bash^
            %IMAGE_NAME%:%IMAGE_TAG%
        SET ERR_LVL=%ERRORLEVEL%
    @REM Handling normal containers.
    ) ELSE (
        FOR %%m in (%APD_MACHINE%) DO (
            @REM Stop the target container
            ECHO = Stoping podman container %%m if any.
            podman stop %%m
            @REM Exit the target container
            ECHO = Existing podman container %%m if any.
            podman rm %%m
            IF [%%m] == [ma2] (
                SET CONTAINER_ADD=192.168.1.20
            )
            podman create -ti^
                --privileged^
                --name %%m^
                --network %DOCKER_NET_NAME%^
                --ip !CONTAINER_ADD!^
                --entrypoint /bin/bash^
                %IMAGE_NAME%:%IMAGE_TAG%
            SET ERR_LVL=%ERRORLEVEL%
            IF [%ERR_LVL%] NEQ [0] (
                ECHO Podman container %%m create FAILED !
                GOTO ENDING
            )
            podman start %%m
            podman exec %%m /bin/bash -c "echo -e 'root\nroot' | passwd root; sed -i '/PermitRootLogin/s/.*/PermitRootLogin yes/' /etc/ssh/sshd_config; sed -i '/#PasswordAuthentication /s/.*/#PasswordAuthentication  no/' /etc/ssh/sshd_config; service ssh restart"
        )
    )
)

IF [%ERR_LVL%] NEQ [0] (
    ECHO podman container %CONTAINER_NAME% create FAILED !
    GOTO ENDING
)
ECHO   - podman container CONTAINER_NAME create SUCCESS !
ECHO -------------------------------------------------------------------------------
GOTO ENDING

:ENDING
EXIT /B %ERR_LVL%