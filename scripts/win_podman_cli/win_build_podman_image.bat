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

ECHO Building podman image
ECHO -------------------------------------------------------------------------------
ECHO - podman image name     : %IMAGE_NAME%
ECHO - podman image tag      : %IMAGE_TAG%
ECHO - podman container name : %CONTAINER_NAME%
ECHO -------------------------------------------------------------------------------
ECHO - apd r23-11 source dir : %APD_DIR%
ECHO -------------------------------------------------------------------------------

CD ../
ECHO = Building podman image %IMAGE_NAME%:%IMAGE_TAG%.
IF [%IMAGE_NAME%] == [apdr23_ubuntu] (
    podman build --file docker/Dockerfile_apdr23_builder_ubuntu -t %IMAGE_NAME%:%IMAGE_TAG%  --format docker .
    SET ERR_LVL=%ERRORLEVEL%
)
IF [%IMAGE_NAME%] == [apdr23_yocto] (
    podman build --file docker/Dockerfile_apdr23_builder_yocto -t %IMAGE_NAME%:%IMAGE_TAG%  --format docker .
    SET ERR_LVL=%ERRORLEVEL%
)

IF [%ERR_LVL%] NEQ [0] (
    ECHO Podman image %IMAGE_NAME%:%IMAGE_TAG% build FAILED !
    GOTO ENDING
)
ECHO   - Podman image %IMAGE_NAME%:%IMAGE_TAG% build SUCCESS !
ECHO -------------------------------------------------------------------------------

@REM Creating default dopodmancker container apdr23_builder
ECHO = Stoping podman container %CONTAINER_NAME% if any.
podman stop %CONTAINER_NAME%

ECHO = Existing podman container %CONTAINER_NAME% if any.
podman rm %CONTAINER_NAME%

ECHO = Creating dopodmancker container %CONTAINER_NAME%.
podman create -it^
    --privileged^
    --name %CONTAINER_NAME%^
    -v "%APD_DIR%\:/home/MAAZ_AP/"^
    -p 1100:1100^
    --entrypoint /bin/bash^
    %IMAGE_NAME%:%IMAGE_TAG%
SET ERR_LVL=%ERRORLEVEL%

IF [%ERR_LVL%] NEQ [0] (
    ECHO Podman container %CONTAINER_NAME% create FAILED !
    GOTO ENDING
)
ECHO   - Podman container CONTAINER_NAME create SUCCESS !
ECHO -------------------------------------------------------------------------------

ECHO = Starting podman container %CONTAINER_NAME%.
podman start %CONTAINER_NAME%
SET ERR_LVL=%ERRORLEVEL%

IF [%ERR_LVL%] NEQ [0] (
    ECHO Podman container %CONTAINER_NAME% start FAILED !
    GOTO ENDING
)
ECHO   - Podman container CONTAINER_NAME start SUCCESS !
ECHO -------------------------------------------------------------------------------
GOTO ENDING

:ENDING
EXIT /B %ERR_LVL%