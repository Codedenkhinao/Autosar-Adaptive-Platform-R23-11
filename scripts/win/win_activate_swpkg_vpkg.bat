@ECHO OFF
SETLOCAL ENABLEDELAYEDEXPANSION

ECHO  ===============================================================================
ECHO  ##########  RUNNING win_activate_swpkg_vpkg.bat  #########################
ECHO  -------------------------------------------------------------------------------



SET BUILD_START=%date%_%time%
ECHO  = Activate Software package and Vehicle package.

::Find the dev folder address
SET "script_dir=%~dp0"
FOR %%F in ("%script_dir%..\..\") DO SET "DEV_PATH=%%~fF"

ECHO DEV_PATH: %DEV_PATH%

::Check machine and shift argument
SET "MACHINE="
IF [%1] == [ma1] (
    SET MACHINE=ma1
    shift
    GOTO :After_processing_arguments
)
IF [%1] == [ma2] (
    SET MACHINE=ma2
    shift
    GOTO :After_processing_arguments
)
IF [%1] == [-h] (
    GOTO :SHOW_HELP
) ELSE (
    GOTO :check_args
)

::Find Machine
:After_processing_arguments
ECHO Machine: %MACHINE%

:: Process multiple software package listed
:loop
IF "%~1"=="" GOTO :loop_end
SET SWPKG_LIST=!SWPKG_LIST!%1,
shift
GOTO loop

:loop_end
SET SWPKG_LIST=!SWPKG_LIST:~0,-1!
ECHO Software Packages: !SWPKG_LIST!

docker ps -q -f name=%MACHINE% | findstr . > nul
IF %errorlevel% == "1" (
    ECHO Container %MACHINE% does not exist.
    GOTO :SHOW_HELP
) ELSE (
    ECHO Container %MACHINE% exist.
)

::Empty the folder in the container
docker exec -it %MACHINE% /bin/sh -c "test -d /sysroot/opt/ota_client/var && rm -rf "/sysroot/opt/ota_client/var/*" || mkdir sysroot/opt/ota_client/var/"


::Find Software Package
SET "SWPKG_DIR=%DEV_PATH%ota\output\swpkg\"
FOR /r "%SWPKG_DIR%" %%i in (*) DO (
    FOR %%A IN (!SWPKG_LIST!) DO (
        ECHO %%i | findstr /i "%%A" >nul
        IF !errorlevel! == 0 (
            ECHO File .zip: %%i
            docker cp "%%i" %MACHINE%:/sysroot/opt/ota_client/var/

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

::Find Vehicle package
SET "VPKG_DIR=%DEV_PATH%ota\output\vpkg\"
SET "VPKG_INPUT="
FOR %%f in ("%VPKG_DIR%*.arvp") DO SET "VPKG_INPUT=!VPKG_INPUT! %%f"

IF "%VPKG_INPUT%"=="" (
	ECHO ErrorLevel: %errorlevel%
    ECHO ERROR: Vehicle Package not found.
    GOTO :SHOW_HELP
) ELSE (
    ECHO SUCCESS: Vehicle Package found.
)


docker cp %VPKG_INPUT% %MACHINE%:/sysroot/opt/ota_client/var/

IF "%errorlevel%"=="0" (
    ECHO SUCCESS: Vehicle package installed.
) ELSE (
    ECHO ErrorLevel: %errorlevel%
    ECHO ERROR: Vehicle package installation failed.
    GOTO :SHOW_HELP
)

IF "%errorlevel%"=="0" (
    ECHO SUCCESS: Software package and vehicle package installed.
    GOTO :ENDING
) ELSE (
    ECHO ErrorLevel: %errorlevel%
    ECHO ERROR: Software package and vehicle package installation failed.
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

:check_args
ECHO ARGUMENT ERROR: Insufficient arguments passed.
GOTO SHOW_HELP


:SHOW_HELP
ECHO ============================================================================================================
ECHO NAME: win_activate_swpkg_vpkg.bat
ECHO ============================================================================================================
ECHO DESCRIPTION: Copies the software package and vehicle package to the ota_client directory and installs them.
ECHO ============================================================================================================
ECHO REQUIRED ARGUMENTS:
ECHO    Target Machine              [OPTIONS: ma1, ma2]
ECHO    Application/Package Name    [OPTIONS: hello_app]
ECHO ============================================================================================================
ECHO USAGE SAMPLE:
ECHO    .\win_activate_swpkg_vpkg.bat ma1 hello_app
ECHO    .\win_activate_swpkg_vpkg.bat -h
ECHO ============================================================================================================
EXIT /b