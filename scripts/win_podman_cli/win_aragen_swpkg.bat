@ECHO  OFF
SETLOCAL ENABLEDELAYEDEXPANSION

ECHO  ===============================================================================
ECHO  ##########  RUNNING win_aragen_swpkg.bat  #########################
ECHO  -------------------------------------------------------------------------------

SET BUILD_START=%date%_%time%
ECHO  = Generating Software package.

::Find the dev folder address
SET "script_dir=%~dp0"
FOR %%F in ("%script_dir%..\..\") DO SET "DEV_PATH=%%~fF"

::Set address for generation
SET "ARAGEN_DIR=%DEV_PATH%ara-api\apd\ara-gen\"
SET "ARAGEN_EXEC=%ARAGEN_DIR%aragen"

SET "OUTPUT_SWPKG=%DEV_PATH%ota\output\swpkg\"


ECHO script_dir: %script_dir%
ECHO DEV_PATH: %DEV_PATH%
ECHO ARAGEN_DIR: %ARAGEN_DIR%
ECHO ARAGEN_EXEC: %ARAGEN_EXEC%
ECHO OUTPUT_SWPKG: %OUTPUT_SWPKG%

SET "INPUT_DIR=%DEV_PATH%ota\input\swpkg\"
ECHO INPUT_DIR: %INPUT_DIR%


IF "%1"=="" GOTO :check_args
IF "%1"=="-h" GOTO :SHOW_HELP


IF [%1] == [-pkg_ver] (
    SET PKG_VER=%2
    ECHO Package Version: !PKG_VER!
    shift
    shift
) ELSE (
    GOTO :check_args
)
IF [%1]==[-pkg_action] (
    SET PKG_ACTION=%2
    ECHO Package Action: !PKG_ACTION!
    shift
    shift
) ELSE (
    GOTO :check_args
)
IF [%1]==[-fg] (
    SET FUNC_GRP=%2
    ECHO Function Group: !FUNC_GRP!
    shift
    shift
)


IF "%PKG_VER%"=="" GOTO :SHOW_HELP
IF "%PKG_ACTION%"=="" GOTO :SHOW_HELP

SET "TPL_SWPKG="
for /r "%INPUT_DIR%" %%i in (TEMPLATE_SWPKG_MANIFEST.json) DO SET "TPL_SWPKG=%%i"
IF "%TPL_SWPKG%"=="" (
    ECHO ERROR: Software Package manifest not found
    EXIT /b 1
)
ECHO TPL_SWPKG: %TPL_SWPKG%

SET "TPL_SWCL="
for /r "%INPUT_DIR%" %%i in (TEMPLATE_SWCL_MANIFEST.json) DO SET "TPL_SWCL=%%i"
IF "%TPL_SWCL%"=="" (
    ECHO ERROR: Software Cluster manifest not found
    EXIT /b 1
)
ECHO TPL_SWCL: %TPL_SWCL%

SET "VENDOR_CER="
for /r "%INPUT_DIR%" %%i in (vendor_crt.pem) DO SET "VENDOR_CER=%%i"
IF "%VENDOR_CER%"=="" (
    ECHO ERROR: Vendor certificate not found
    EXIT /b 1
)
ECHO VENDOR_CER: %VENDOR_CER%

SET "VENDOR_KEY="
for /r "%INPUT_DIR%" %%i in (vendor_key.pem) DO SET "VENDOR_KEY=%%i"
IF "%VENDOR_KEY%"=="" (
    ECHO ERROR: Vendor key not found
    EXIT /b 1
)
ECHO VENDOR_KEY: %VENDOR_KEY%

SET "PACKAGER_CER="
for /r "%INPUT_DIR%" %%i in (packager_crt.pem) DO SET "PACKAGER_CER=%%i"
IF "%PACKAGER_CER%"=="" (
    ECHO ERROR: Packager certificate not found
    EXIT /b 1
)
ECHO PACKAGER_CER: %PACKAGER_CER%

SET "PACKAGER_KEY="
for /r "%INPUT_DIR%" %%i in (packager_key.pem) DO SET "PACKAGER_KEY=%%i"
IF "%PACKAGER_KEY%"=="" (
    ECHO ERROR: Packager key not found
    EXIT /b 1
)
ECHO PACKAGER_KEY: %PACKAGER_KEY%


SET FUNC_GRP_ARG=%FUNC_GRP%
IF "%FUNC_GRP%"=="UpdatableApplicationFG" (
    ECHO Claimed function group is set, OTA without Reset packaged.
) ELSE (
    ECHO Claimed function group is not set, OTA with Reset packaged.
    SET FUNC_GRP_ARG=None
)


:: Process multiple software listed
:loop
IF "%~1"=="" GOTO :loop_end
SET SW_LIST=!SW_LIST!%1,
shift
GOTO loop

:loop_end
SET SW_LIST=!SW_LIST:~0,-1!
ECHO Applications: !SW_LIST!

:: Create the directory that will be passed on as argument to ARAGEN
SET COMBINED_NAME=%SW_LIST:,=%
ECHO Combined Directory Name: %COMBINED_NAME%
SET ARA_INPUT=%DEV_PATH%ota\input\swpkg\%COMBINED_NAME%
IF NOT exist "%ARA_INPUT%" (
    MKDIR "%ARA_INPUT%"
    ECHO Created: %ARA_INPUT%
)

:: Iterate over each application in SW_LIST
FOR %%A IN (!SW_LIST!) DO (
    ECHO Processing application: %%A
    :: Check if the entry matches any directory name in a certain directory
    FOR /D %%D IN ("%DEV_PATH%ota\input\aa\*") DO (
        ECHO Directory name is %%~nxD
        ECHO Software name is %%A
        IF /I "%%~nD"=="%%A" (
            ECHO Match found for %%A in directory %DEV_PATH%ota\input\aa\
            :: Copy the matched directory to the combined name directory
            xcopy /E /I /Y "%%D" "%ARA_INPUT%\%%~nxD\"
        )
    )
)

:: Empty folder
FOR %%A IN (!SW_LIST!) DO (
    REM Check if the OUTPUT_SWPKG directory exists
    IF EXIST "%OUTPUT_SWPKG%" (
        REM Iterate through each file in the OUTPUT_SWPKG directory
        FOR %%i IN ("%OUTPUT_SWPKG%\*") DO (
            REM Check if the file name contains the current item from SW_LIST
            ECHO %%~nxi | FIND /I "%%A" > NUL
            IF !ERRORLEVEL! EQU 0 (
                REM Delete the file if it matches
                DEL /F /Q "%%i"
                ECHO Deleted: %%i
            )
        )
    ) ELSE (
        REM Create the OUTPUT_SWPKG directory if it does not exist
        MKDIR "%OUTPUT_SWPKG%"
        ECHO Created directory: %OUTPUT_SWPKG%
    )
)

::Generate 
python %ARAGEN_EXEC% -o %OUTPUT_SWPKG% -v -g "SWPKG" -tpl_swpkg %TPL_SWPKG% -tpl_swcl %TPL_SWCL% -vendor_crt %VENDOR_CER% -vendor_key %VENDOR_KEY% -packager_crt %PACKAGER_CER% -packager_key %PACKAGER_KEY% -pkg_ver %PKG_VER% -pkg_action %PKG_ACTION% -fg %FUNC_GRP_ARG% %ARA_INPUT%\

SET "NEW_PKG_VER="
FOR /f "tokens=1-3 delims=." %%a in ("%PKG_VER%") DO (
    SET "NEW_PKG_VER=!NEW_PKG_VER!%%a_%%b_%%c"
)
IF exist "%COMBINED_NAME%_%NEW_PKG_VER%_%PKG_ACTION%" (
    RMDIR /s /q "%COMBINED_NAME%_%NEW_PKG_VER%_%PKG_ACTION%"
)
IF exist "%ARA_INPUT%" (
    RMDIR /s /q "%ARA_INPUT%"
)
IF "%errorlevel%"=="0" (
    ECHO SUCCESS: Software package generated.
    GOTO :ENDING
) ELSE (
    ECHO ErrorLevel: %errorlevel%
    ECHO ERROR: Software package generation failed.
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
GOTO :SHOW_HELP


:SHOW_HELP
ECHO ============================================================================================================
ECHO NAME: win_aragen_swpkg.bat
ECHO ============================================================================================================
ECHO DESCRIPTION: Creates the manifest for software cluster and software package and packages them to a zip file.
ECHO ============================================================================================================
ECHO REQUIRED ARGUMENTS:
ECHO    Package Version             <-pkg_ver>
ECHO    Package Action Type         <-pkg_action>      [OPTIONS: Install, Upgrade, Remove]
ECHO    Function Group              <-func_group>      [OPTIONS: UpdatableApplicationFG ]
ECHO    Application Name                               [OPTIONS: hello_app]
ECHO ============================================================================================================
ECHO USAGE SAMPLE:
ECHO    .\win_aragen_swpkg.bat -pkg_ver 1.0.0 -pkg_action Install -func_group UpdatableApplicationFG hello_app
ECHO ============================================================================================================
EXIT /b