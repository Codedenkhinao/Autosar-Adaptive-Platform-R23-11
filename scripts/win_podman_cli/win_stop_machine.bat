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

@REM Stoping a machine.

ECHO Stoping %CONTAINER_NAME% machine.
ECHO -------------------------------------------------------------------------------
ECHO - podman container name : %CONTAINER_NAME%
ECHO -------------------------------------------------------------------------------

ECHO = Stoping %CONTAINER_NAME% machine.
podman exec -ti %CONTAINER_NAME% /bin/bash -c "source /%AP_ROOT%/set-ap-env_for_win.sh; %AP_ROOT%/sbin/smtool setstate Shutdown"

IF [%ERR_LVL%] NEQ [0] (
    ECHO Stoping %CONTAINER_NAME% machine FAILED !
    GOTO ENDING
)
ECHO   - Stoping %CONTAINER_NAME% machine SUCCESS !
ECHO -------------------------------------------------------------------------------
GOTO ENDING

:ENDING
EXIT /B %ERR_LVL%