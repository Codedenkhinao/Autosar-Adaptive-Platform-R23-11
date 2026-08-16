@ECHO OFF
SETLOCAL ENABLEDELAYEDEXPANSION

::Find the dev folder address
SET "script_dir=%~dp0"
FOR %%F in ("%script_dir%..\..\") DO SET "DEV_PATH=%%~fF"

REM List of directories to be emptied
SET DIR_LIST="%DEV_PATH%ota\input\aa" "%DEV_PATH%ota\input\ma1\build_vir" "%DEV_PATH%ota\input\ma2\build_vir" "%DEV_PATH%ota\input\vpkg\packages" "%DEV_PATH%ota\output\swpkg" "%DEV_PATH%ota\output\vpkg"

REM Iterate through each directory in DIR_LIST
FOR %%D IN (%DIR_LIST%) DO (
    REM Check if the directory exists
    IF EXIST "%%~D" (
        REM Delete all files in the directory
        FOR %%f IN ("%%~D\*") DO (
            DEL /F /Q "%%f"
        )

        REM Delete all subdirectories
        FOR /D %%d IN ("%%~D\*") DO (
            RMDIR /S /Q "%%d"
        )

        ECHO Emptied directory: %%~D
    ) ELSE (
        ECHO Directory "%%~D" does not exist.
    )
)

ENDLOCAL
GOTO :EOF