@ECHO OFF
setlocal enabledelayedexpansion

ECHO  ===============================================================================
ECHO  ##########  RUNNING win_build_adaptive_application_ota.bat  ##########################
ECHO  -------------------------------------------------------------------------------

SET BUILD_START=%date%_%time%
ECHO  = Building Adaptive Application OTA

SET "script_dir=%~dp0"
FOR %%F in ("%script_dir%../..") DO SET "DEV_PATH=%%~fF"
SET MACHINE=ma1
IF [%1] == [-h] (
    GOTO :SHOW_HELP
)
IF [%1] == [ma1] (
    SET MACHINE=ma1
)
IF [%1] == [ma2] (
    SET MACHINE=ma2
)

SET TARGET_APP=%2

SET "ARAGEN_DIR=%DEV_PATH%\ara-api\apd\ara-gen"
SET "ARAGEN_EXEC=%ARAGEN_DIR%\aragen"

SET "ARXML_DIR=%DEV_PATH%\arxmls\model"

SET "CMN_ARXMLS="
SET "INTERFACE_ARXMLS="
SET "MA1_ARXMLS="
SET "MA2_ARXMLS="
FOR /r "%ARXML_DIR%\cmn" %%i in (*.arxml) DO (
    SET CMN_ARXMLS=!CMN_ARXMLS! %%i
)
FOR /r "%ARXML_DIR%\interfaces" %%i in (*.arxml) DO (
    SET INTERFACE_ARXMLS=!INTERFACE_ARXMLS! %%i
)
FOR /r "%ARXML_DIR%\ma1" %%i in (*.arxml) DO (
    SET MA1_ARXMLS=!MA1_ARXMLS! %%i
)
FOR /r "%ARXML_DIR%\ma2" %%i in (*.arxml) DO (
    SET MA2_ARXMLS=!MA2_ARXMLS! %%i
)

IF "%MACHINE%"=="ma1" (
    SET ARXML_SRCS=%CMN_ARXMLS% %INTERFACE_ARXMLS% %MA1_ARXMLS%

    :: Process target application
    IF "%TARGET_APP%"=="allapp" (
        SET APP_LIST=hello_app goodbye_app
    ) ELSE (
        SET APP_LIST=%TARGET_APP%
    )

)
IF "%MACHINE%"=="ma2" (
    SET ARXML_SRCS=%CMN_ARXMLS% %INTERFACE_ARXMLS% %MA2_ARXMLS%

    :: Process target application
    IF "%TARGET_APP%"=="allapp" (
        SET APP_LIST=ota_app lucky_app
    ) ELSE (
        SET APP_LIST=%TARGET_APP%
    )
)



@REM ECHO +DEV_PATH: %DEV_PATH%
@REM ECHO +ARAGEN_DIR: %ARAGEN_DIR%
@REM ECHO +ARAGEN_EXEC: %ARAGEN_EXEC%
@REM ECHO +ARXML_DIR: %ARXML_DIR%
@REM ECHO +CMN_ARXMLS: %CMN_ARXMLS%
@REM ECHO ----------
@REM ECHO +INTERFACE_ARXMLS: %INTERFACE_ARXMLS%
@REM ECHO ----------
@REM ECHO +MA1_ARXMLS: %MA1_ARXMLS%
@REM ECHO ----------
@REM ECHO +MA2_ARXMLS: %MA2_ARXMLS%
@REM ECHO ----------
@REM ECHO +ARXML_SRCS: %ARXML_SRCS%
@REM ECHO ----------

@REM :: Generate AP from CMakeList of each machine 
@REM FOR %%a in (%APP_LIST%) DO (
@REM     ECHO ---------- Generating app: %%a ----------
@REM     python "%ARAGEN_EXEC%" -o "%DEV_PATH%\generated\%MACHINE%\%%a" -v -m=%MACHINE% -p=%%a -g=ALL,RECURSIVE -d %ARXML_SRCS%
@REM )

@REM IF %ERRORLEVEL% EQU 0 (ECHO =======SUCCESS: Generation success.=======)
@REM IF %ERRORLEVEL% NEQ 0 (ECHO =======ERROR: Generation failed.=======)


::  Build AA from CMakeList of each machine 
SET MAAZ_AP=/home/MAAZ_AP
SET APD_OUT_DIR=/home/ap_machine/build/%MACHINE%
SET DOCKER_CONTAINER_NAME=apdr23_builder
SET BUILD_NAME=build_vir
SET BUILD_TYPE=-Debug

docker exec %DOCKER_CONTAINER_NAME% /bin/bash -c "source /home/ap_machine/build/%MACHINE%/sysroot/set-ap-env.sh"

:: Changes directory, makes a directory and changes directory into the newly made one
:: Runs the Cmake
:: Builds in the current directory

ECHO Running the build process
docker exec %DOCKER_CONTAINER_NAME% /bin/bash -c "cd %MAAZ_AP%/ota/input/%MACHINE%; mkdir %BUILD_NAME%; cd %BUILD_NAME%; cmake -DCMAKE_INSTALL_PREFIX=%MAAZ_AP%/ota/input/aa -DCMAKE_PREFIX_PATH=%APD_OUT_DIR%/sysroot -DGEN_DEST=%MAAZ_AP%/generated/%MACHINE% -DTARGET_BUILD=\"%TARGET_APP%\" -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ..; cmake --build . -- -j $(nproc)"

IF [%ERRORLEVEL%] == [0] (
    ECHO =======SUCCESS: Software application for %TARGET_APP% built.=======
) ELSE (
    ECHO =======ERROR: Software application generation failed.=======
)

:ENDING
SET BUILD_END=%date%_%time%
ECHO  -------------------------------------------------------------------------------
ECHO  Build START : %BUILD_START%
ECHO  Build END   : %BUILD_END%
ECHO  -------------------------------------------------------------------------------
SET ERR_LVL=0
EXIT /B %ERR_LVL%

EXIT /b

:SHOW_HELP
ECHO ============================================================================================================
ECHO NAME: win_build_adaptive_application_ota.bat
ECHO ============================================================================================================
ECHO DESCRIPTION: Generates the AA and builds a new application for OTA
ECHO ============================================================================================================
ECHO REQUIRED ARGUMENTS:
ECHO    Target Machine                         [OPTIONS: "ma1, ma2"]
ECHO    Target Application                     [OPTIONS: "hello_app (for ma1), ota_app (for ma2)"]
ECHO ============================================================================================================
ECHO USAGE SAMPLE:
ECHO    .\win_build_adaptive_application_ota.bat ma1 hello_app
ECHO    .\win_build_adaptive_application_ota.bat ma2 ota_app
ECHO ============================================================================================================
EXIT /b