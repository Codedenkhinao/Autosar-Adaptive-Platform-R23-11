@ECHO OFF
SETLOCAL ENABLEDELAYEDEXPANSION

ECHO  ===============================================================================
ECHO  ##########  RUNNING win_aragen_vhpkg.bat  #########################
ECHO  -------------------------------------------------------------------------------

SET BUILD_START=%date%_%time%

ECHO  = Generating Vehicle package.

::Find the dev folder address
SET "script_dir=%~dp0"
FOR %%F in ("%script_dir%..\..\") DO SET "DEV_PATH=%%~fF"

::Set address FOR generation
SET "ARAGEN_DIR=%DEV_PATH%ara-api\apd\ara-gen\"
SET "ARAGEN_EXEC=%ARAGEN_DIR%aragen"

SET "SWPKG_PATH=%DEV_PATH%ota\output\swpkg\"
SET "INPUT_DIR=%DEV_PATH%ota\input\vpkg\"
SET "OUTUT_VPKG=%DEV_PATH%ota\output\vpkg\"
IF [%1] == [-h] (
    GOTO :SHOW_HELP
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

ECHO script_dir: %script_dir%
ECHO DEV_PATH: %DEV_PATH%
ECHO ARAGEN_DIR: %ARAGEN_DIR%
ECHO ARAGEN_EXEC: %ARAGEN_EXEC%
ECHO SWPKG_PATH: %SWPKG_PATH%
ECHO INPUT_DIR: %INPUT_DIR%
ECHO OUTUT_VPKG: %OUTUT_VPKG%

:: Empty folder
IF exist "%OUTUT_VPKG%" (
    RMDIR /s /q "%OUTUT_VPKG%"
)

mkdir "%OUTUT_VPKG%"

::Find *.pem
SET "OEMSUBCA_CER="
FOR %%i in (%INPUT_DIR%oemsubca_crt.pem) DO SET "OEMSUBCA_CER=%%i"
IF "%OEMSUBCA_CER%"=="" (
    ECHO ERROR: OEM Certificate not found
    EXIT /b 1
) ELSE (
    ECHO SUCCESS: OEM Certificate found
)
ECHO OEMSUBCA_CER: %OEMSUBCA_CER%

SET "INTEGRATOR_CER="
FOR %%i in (%INPUT_DIR%integrator_crt.pem) DO SET "INTEGRATOR_CER=%%i"
IF "%INTEGRATOR_CER%"=="" (
    ECHO ERROR: Integrator Certificate not found
    EXIT /b 1
) ELSE (
    ECHO SUCCESS: Integrator Certificate found
)
ECHO INTEGRATOR_CER: %INTEGRATOR_CER%

SET "INTEGRATOR_PRI="
FOR %%i in (%INPUT_DIR%integrator_key.pem) DO SET "INTEGRATOR_PRI=%%i"
IF "%INTEGRATOR_PRI%"=="" (
    ECHO ERROR: Private key not found
    EXIT /b 1
) ELSE (
    ECHO SUCCESS: Private key found
)
ECHO INTEGRATOR_PRI: %INTEGRATOR_PRI%


::Copying the output of software package generator to the input folder of vpkg
cd %INPUT_DIR%

IF exist "packages" (
    RMDIR /s /q "packages"
)
mkdir "packages"
cd packages
SET INPUT_DIR_ARA=%CD%
ECHO INPUT_DIR_ARA: %INPUT_DIR_ARA%

FOR /r "%SWPKG_PATH%" %%i in (*) DO (
    FOR %%A IN (!SWPKG_LIST!) DO (
        ECHO %%i | findstr /i "%%A" >nul
        IF !errorlevel! == 0 (
            ECHO File .zip: %%i
            xcopy "%%i" "%INPUT_DIR_ARA%" /Y

            IF "%errorlevel%"=="0" (
                ECHO SUCCESS: SWPKG found.
            ) ELSE (
                ECHO ErrorLevel: %errorlevel%
                ECHO ERROR: SWPKG not found.
                EXIT /b 1
            )
        )
    )
)


::Find *arxml
SET "ARXML_INPUT="
FOR %%f in ("%INPUT_DIR%*.arxml") DO SET ARXML_INPUT=!ARXML_INPUT! %%f

copy %ARXML_INPUT% %INPUT_DIR_ARA%

IF "%errorlevel%"=="0" (
    ECHO SUCCESS: ARXML found.
) ELSE (
    ECHO ErrorLevel: %errorlevel%
    ECHO ERROR: ARXML not found.
    EXIT /b 1
)

::Generate vehicle package
ECHO ---------OPERATION: Generating vehicle package--------
python %ARAGEN_EXEC% -o %OUTUT_VPKG% -v -g "VPKG" -oem_crt %OEMSUBCA_CER% -integrator_crt %INTEGRATOR_CER% -pk %INTEGRATOR_PRI%  %INPUT_DIR_ARA%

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

:SHOW_HELP
ECHO ============================================================================================================
ECHO NAME: win_aragen_vpkg.bat
ECHO ============================================================================================================
ECHO DESCRIPTION: Creates the manifest FOR software cluster and software package and packages them to a zip file.
ECHO ============================================================================================================
ECHO REQUIRED ARGUMENTS:
ECHO    Application Name              [OPTIONS: hello_app]
ECHO ============================================================================================================
ECHO USAGE SAMPLE:
ECHO    .\win_aragen_vpkg.bat hello_app
ECHO    .\win_aragen_vpkg.bat -h
ECHO ============================================================================================================
EXIT /b