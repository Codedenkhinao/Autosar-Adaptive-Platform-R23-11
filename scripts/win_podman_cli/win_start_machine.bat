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

SET AP_ROOT=/sysroot
SET CONTAINER_NAME=%APD_MACHINE%

@REM Create a base podman base image from yocto footfs.at.bz2 file

ECHO Starting podman image
ECHO -------------------------------------------------------------------------------
ECHO - podman container name : %CONTAINER_NAME%
ECHO -------------------------------------------------------------------------------

ECHO = Start %CONTAINER_NAME% container.
podman start %CONTAINER_NAME%
podman exec -ti %CONTAINER_NAME% /bin/bash -c "source /sysroot/set-ap-env_for_win.sh; service ssh restart"
podman exec -ti %CONTAINER_NAME% /bin/bash -c "%AP_ROOT%/sbin/execution-manager ARA_ROOT=%AP_ROOT%/"

IF [%ERR_LVL%] NEQ [0] (
    ECHO podman container %CONTAINER_NAME% create FAILED !
    GOTO ENDING
)
ECHO   - podman container CONTAINER_NAME create SUCCESS !
ECHO -------------------------------------------------------------------------------
GOTO ENDING

:ENDING
EXIT /B %ERR_LVL%