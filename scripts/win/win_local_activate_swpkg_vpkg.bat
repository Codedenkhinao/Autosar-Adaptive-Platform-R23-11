@ECHO OFF
SETLOCAL ENABLEDELAYEDEXPANSION

ECHO  ===============================================================================
ECHO  ##########  RUNNING win_local_activate_swpkg_vpkg.bat  #########################
ECHO  -------------------------------------------------------------------------------



SET BUILD_START=%date%_%time%
ECHO  = Activate Software package and Vehicle package.

::Find the dev folder address
SET "script_dir=%~dp0"
FOR %%F in ("%script_dir%..\..\") DO SET "DEV_PATH=%%~fF"
SET RESET_OPT=%1
shift
ECHO RESET_OPT: %RESET_OPT%
ECHO DEV_PATH: %DEV_PATH%
ECHO: %1

::Check machine
SET "MACHINE_LIST="
IF [%1] == [ma1] (
    SET MACHINE_LIST=ma1
    shift
    GOTO :After_processing_arguments
)
IF [%1] == [ma2] (
    SET MACHINE_LIST=ma2
    shift
    GOTO :After_processing_arguments
)
IF [%1] == [allma] (
    SET MACHINE_LIST=ma1 ma2
    shift
    GOTO :After_processing_arguments
)
IF [%1] == [-h] (
    GOTO :SHOW_HELP
) ELSE (
    GOTO :CHECK_ARGS
)

::Find Machine
:After_processing_arguments
ECHO MACHINE_LIST: !MACHINE_LIST!
SET PKG_ACTION=%1
shift

FOR %%M IN (!MACHINE_LIST!) DO (
    ECHO %%M
    docker ps -q -f name=%%M | findstr . > nul
    IF %errorlevel% == "1" (
        ECHO Container %%M does not exist.
        GOTO :SHOW_HELP
    ) ELSE (
        ECHO Container %%M exist.
    )

    :: OTA with Reset
    IF [!RESET_OPT!] == [R] (
        SET INPUT_DIR=%DEV_PATH%ota\local_pkgs_reset_win\%%M_packages\%PKG_ACTION%
        ECHO Input directory: !INPUT_DIR! set
    )
    :: OTA without Reset
    IF [!RESET_OPT!] == [NR] (
        SET INPUT_DIR=%DEV_PATH%ota\local_pkgs_no_reset_win\%%M_packages\%PKG_ACTION%
        ECHO Input directory: !INPUT_DIR! set
    )
    :: OTA for MultipleApps:OneSWCL
    IF [!RESET_OPT!] == [S] (
        SET INPUT_DIR=%DEV_PATH%ota\multiapp_swcl_win\%%M\%PKG_ACTION%
        ECHO Input directory: !INPUT_DIR! set
    )
    :: OTA for MultipleApps:OneVPKG(multiple machines)
    :: allma option should only be paired with this reset option
    IF [!RESET_OPT!] == [M] (
        SET INPUT_DIR=%DEV_PATH%ota\multiapp_vpkg_win\%PKG_ACTION%
        ECHO Input directory: !INPUT_DIR! set
    )
    IF [!RESET_OPT!] == [""] (
        @ECHO Invalid reset option entered.
        EXIT /b 1
    )
)


:: Process multiple software package listed
:loop
IF "%~1"=="" GOTO :loop_end
SET SWPKG_LIST=!SWPKG_LIST!%1,
shift
GOTO loop

:loop_end
SET SWPKG_LIST=!SWPKG_LIST:~0,-1!
ECHO Software Packages: !SWPKG_LIST!


SET TARGET_MACHINE=ma1
docker exec -it %TARGET_MACHINE% /bin/sh -c "test -d /sysroot/opt/ota_client/var && rm -rf "/sysroot/opt/ota_client/var/*" || mkdir sysroot/opt/ota_client/var/"

::Find Software Package
SET "SWPKG_DIR=%INPUT_DIR%"
FOR /r "%SWPKG_DIR%" %%i in (*) DO (
    FOR %%A IN (!SWPKG_LIST!) DO (
        ECHO File: %%i
        ECHO Software: %%A
        ECHO %%i | findstr /i "%%A" >nul
        IF !errorlevel! == 0 (
            ECHO File .zip: %%i
            docker cp "%%i" %TARGET_MACHINE%:/sysroot/opt/ota_client/var/

            IF "%errorlevel%"=="0" (
                ECHO SUCCESS: Software package installed.
            ) ELSE (
                ECHO ErrorLevel: %errorlevel%
                ECHO ERROR: Software package installation failed.
                GOTO :SHOW_HELP
            )
        )
    )
)

SET "VHPKG_INPUT="
FOR %%i in (%INPUT_DIR%\*.arvp) do (
    SET VHPKG_INPUT=%%i
)
IF [!VHPKG_INPUT!] == [] (
    ECHO ERROR: %APP_NAME% Vehicle Package not found.
    EXIT /b 1
)
ECHO SUCCESS: %APP_NAME% Vehicle Package found.

docker cp %VHPKG_INPUT% %TARGET_MACHINE%:/sysroot/opt/ota_client/var/
IF "%errorlevel%"=="0" (
    ECHO SUCCESS: Vehicle package installed.
    GOTO :ENDING
) ELSE (
    ECHO ErrorLevel: %errorlevel%
    ECHO ERROR: Vehicle package installation failed.
    EXIT /b 1
)

:ENDING
SET BUILD_END=%date%_%time%
ECHO  -------------------------------------------------------------------------------
ECHO  Build START : %BUILD_START%
ECHO  Build END   : %BUILD_END%
ECHO  -------------------------------------------------------------------------------
SET ERR_LVL=0
EXIT /B %ERR_LVL%

:CHECK_ARGS
ECHO ARGUMENT ERROR: Insufficient arguments passed.
GOTO :SHOW_HELP


:SHOW_HELP
ECHO ============================================================================================================
ECHO NAME: win_local_activate_swpkg_vpkg.bat
ECHO ============================================================================================================
ECHO DESCRIPTION: Copies the software package and vehicle package to the ota_client directory and installs them.
ECHO ============================================================================================================
ECHO REQUIRED ARGUMENTS:
ECHO    Reset Option                [OPTIONS: R, NR]
ECHO    Target Machine              [OPTIONS: ma1, ma2]
ECHO    Package Action              [OPTIONS: Install Update, Remove]
ECHO    Application/Package Name    [OPTIONS: hello_app (for ma1), ota_app (for ma2)]
ECHO ============================================================================================================
ECHO USAGE SAMPLE:
ECHO    .\win_local_activate_swpkg_vpkg.bat R ma1 Install hello_app
ECHO    .\win_local_activate_swpkg_vpkg.bat NR ma1 Update hello_app
ECHO    .\win_local_activate_swpkg_vpkg.bat R ma1 Remove hello_app
ECHO    .\win_local_activate_swpkg_vpkg.bat R ma2 Install ota_app
ECHO    .\win_local_activate_swpkg_vpkg.bat NR ma2 Update ota_app
ECHO    .\win_local_activate_swpkg_vpkg.bat R ma2 Remove ota_app
ECHO    .\win_local_activate_swpkg_vpkg.bat -h
ECHO ============================================================================================================
EXIT /b