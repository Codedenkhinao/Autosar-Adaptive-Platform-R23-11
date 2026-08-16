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

@REM Create a base podman base image from yocto footfs.at.bz2 file

ECHO Starting podman image
ECHO -------------------------------------------------------------------------------
ECHO - podman image name     : %IMAGE_NAME%
ECHO - podman image tag      : %IMAGE_TAG%
ECHO - podman container name : %CONTAINER_NAME%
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

FOR %%m in (%APD_MACHINE%) DO (
    ECHO = Stoping podman container %%m if any.
    podman stop %%m
    
    ECHO = Starting podman container %%m.
    podman start %%m
    SET ERR_LVL=%ERRORLEVEL%

    IF [!ERR_LVL!] NEQ [0] (
        ECHO podman container %%m start FAILED !
        GOTO ENDING
    )
    ECHO   - podman container %%m start SUCCESS !
    ECHO -------------------------------------------------------------------------------

    ECHO = Compressing %%m sysroot from %BUILDER%.
    REM User tar.xz to compress files even smaller.
    podman exec %BUILDER% /bin/bash -c "cd %APD_OUT_DIR%/%%m; rm -rf sysroot.tar.xz; tar -c -I 'xz -9 -T0' -f %CONTAINER_NAME%.%BUILD_TYPE%.sysroot.tar.xz sysroot/"
    SET ERR_LVL=%ERRORLEVEL%

    IF [!ERR_LVL!] NEQ [0] (
        ECHO Compressing %%m sysroot from %BUILDER% FAILED !
        GOTO ENDING
    )
    ECHO   - Compressing %%m sysroot from %BUILDER% SUCCESS !
    ECHO -------------------------------------------------------------------------------

    ECHO = Copying %%m sysroot from host to %%m container.
    START podman cp %BUILDER%:%APD_OUT_DIR%/%%m/%CONTAINER_NAME%.%BUILD_TYPE%.sysroot.tar.xz %%m:/ > nul
    TIMEOUT /T 5 /NOBREAK 
    IF [!ERR_LVL!] NEQ [0] (
        ECHO Copying %%m sysroot from host to %%m container FAILED !
        GOTO ENDING
    )
    ECHO   - Copying %%m sysroot from host to %%m container SUCCESS !
    ECHO -------------------------------------------------------------------------------

    ECHO = Extracting %%m sysroot to %%m.
    podman exec %%m /bin/bash -c "cd /; tar -xf %CONTAINER_NAME%.%BUILD_TYPE%.sysroot.tar.xz; rm %CONTAINER_NAME%.%BUILD_TYPE%.sysroot.tar.xz"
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
    REM User tar.xz to compress files even smaller.
    podman exec %BUILDER% /bin/bash -c "cd %APD_OUT_DIR%/%%m; rm -rf %CONTAINER_NAME%.%BUILD_TYPE%.sysroot.tar.xz; tar -c -I 'xz -9 -T0' -f %CONTAINER_NAME%.%BUILD_TYPE%.sysroot.tar.xz sysroot/"
    SET ERR_LVL=%ERRORLEVEL%

    IF [!ERR_LVL!] NEQ [0] (
        ECHO Compressing %%m sysroot from %BUILDER% FAILED !
        GOTO ENDING
    )
    ECHO   - Compressing %%m sysroot from %BUILDER% SUCCESS !
    ECHO -------------------------------------------------------------------------------

    ECHO = Copying %%m sysroot from %BUILDER% container to host.
    
    podman cp %BUILDER%:%APD_OUT_DIR%/%%m/%CONTAINER_NAME%.%BUILD_TYPE%.sysroot.tar.xz .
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
    COPY "%script_dir%\%CONTAINER_NAME%.%BUILD_TYPE%.sysroot.tar.xz" "%AAPF_FC_VIR_DIR%\%%m"
    DEL sysroot.tar.xz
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