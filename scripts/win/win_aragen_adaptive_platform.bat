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

ECHO -------------------------------------------------------------------------------
ECHO Build Params
ECHO -------------------------------------------------------------------------------
ECHO - CONTAINER_NAME        : %CONTAINER_NAME%
ECHO - APD_MACHINE           : %APD_MACHINE%
ECHO -------------------------------------------------------------------------------

SET BUILD_START=%date%_%time%

ECHO = Running aragen AP.
SET script_dir=%~dp0
FOR %%F in ("%script_dir%..\..") DO SET DEV_PATH=%%~fF

SET GENERATE_DIR=%DEV_PATH%\generated
SET ARAGEN_DIR=%DEV_PATH%\ara-api\apd\ara-gen
SET ARAGEN_EXEC=%ARAGEN_DIR%\aragen
SET ARXML_DIR=%DEV_PATH%\arxmls\model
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
SET ARXML_SRCS_MA1=%CMN_ARXMLS% %INTERFACE_ARXMLS% %MA1_ARXMLS%
SET ARXML_SRCS_MA2=%CMN_ARXMLS% %INTERFACE_ARXMLS% %MA2_ARXMLS%


ECHO CMN_ARXMLS=%CMN_ARXMLS%
ECHO -----------
ECHO INTERFACE_ARXMLS=%INTERFACE_ARXMLS%
ECHO -----------
ECHO MA1_ARXMLS=%MA1_ARXMLS%
ECHO -----------
ECHO MA2_ARXMLS=%MA2_ARXMLS%
ECHO -----------
ECHO ARXML_SRCS_MA1=%ARXML_SRCS_MA1%
ECHO -----------
ECHO ARXML_SRCS_MA2=%ARXML_SRCS_MA2%
ECHO -----------

IF [!APD_MACHINE!] == [allma] (
    SET APD_MACHINE=ma1 ma2
)

FOR %%m in (%APD_MACHINE%) DO (
    ECHO ***************Delete old %%m ARXML***************
    ECHO Deleting Package Manager and Vehicle Package Manager
    FOR /d /r "%GENERATE_DIR%\%%m" %%d in (*) DO  (
        PUSHD "%%d"
        FOR /d /r %%f in (*) DO (
            DEL "%%f" /q
            RMDIR "%%f" /s /q
        )
        POPD
    )

    ECHO ***************Generate %%m ARXML***************
    IF [%%m] EQU [ma1] (
        ECHO Generating Package Manager
        python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\package_manager" -v -p=/maaz/Machines/%%m/Processes/package_manager -g=ALL,RECURSIVE -m=%%m -d %ARXML_SRCS_MA1%
        ECHO Generating Vehicle Package Manager
        python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\vehicle_package_manager" -v -p=/maaz/Machines/%%m/Processes/vehicle_package_manager -g=ALL,RECURSIVE -m=%%m -d %ARXML_SRCS_MA1%
        ECHO Generating State Manager
        python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\state_manager" -v -p=/maaz/Machines/%%m/Processes/state_manager -g=ALL,RECURSIVE -m=%%m -d %ARXML_SRCS_MA1%
        ECHO Generating SMTool
        python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\smtool" -v -p=/maaz/Machines/%%m/Processes/smtool -g=ALL,RECURSIVE -m=%%m -d %ARXML_SRCS_MA1%
        ECHO Generating routingmanagerd
        python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\routingmanagerd" -v -p=/maaz/Machines/%%m/Processes/routingmanagerd -g=ALL,RECURSIVE -m=%%m -d %ARXML_SRCS_MA1%
        ECHO Generating Time Sync
        python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\ara_tsync_daemon" -v -p=/maaz/Machines/%%m/Processes/ara_tsync_daemon -g=ALL,RECURSIVE -m=%%m -d %ARXML_SRCS_MA1%
        ECHO Generating PHM
        python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\ara_phm_daemon" -v -p=/maaz/Machines/%%m/Processes/ara_phm_daemon -g=ALL,RECURSIVE -m=%%m -d %ARXML_SRCS_MA1%
    )
    IF [%%m] EQU [ma2] (
        ECHO Generating Package Manager
        python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\package_manager" -v -p=/maaz/Machines/%%m/Processes/package_manager -g=ALL,RECURSIVE -m=%%m -d %ARXML_SRCS_MA2%
        ECHO Generating State Manager
        python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\state_manager" -v -p=/maaz/Machines/%%m/Processes/state_manager -g=ALL,RECURSIVE -m=%%m -d %ARXML_SRCS_MA2%
        ECHO Generating SMTool
        python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\smtool" -v -p=/maaz/Machines/%%m/Processes/smtool -g=ALL,RECURSIVE -m=%%m -d %ARXML_SRCS_MA2%
        ECHO Generating routingmanagerd
        python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\routingmanagerd" -v -p=/maaz/Machines/%%m/Processes/routingmanagerd -g=ALL,RECURSIVE -m=%%m -d %ARXML_SRCS_MA2%
        ECHO Generating Time Sync
        python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\ara_tsync_daemon" -v -p=/maaz/Machines/%%m/Processes/ara_tsync_daemon -g=ALL,RECURSIVE -m=%%m -d %ARXML_SRCS_MA2%
    )
    IF [!ERRORLEVEL!] NEQ [0] (
        ECHO Generated %%m ARXML FAILED !
        EXIT /B %ERRORLEVEL%
    )
    ECHO   - Generated %%m ARXML SUCCESSFUL !
    ECHO -------------------------------------------------------------
)

:CHECK_ERROR
IF [!ERRORLEVEL!] NEQ [0] (
    ECHO ErrorLevel: %ERRORLEVEL%
    ECHO ERROR: Generated Adaptive Platform failed.
    EXIT /B %ERRORLEVEL%
)
ECHO SUCCESS: Generated Adaptive Platform.
GOTO :ENDING

:ENDING
SET BUILD_END=%date%_%time%
ECHO -------------------------------------------------------------------------------
ECHO Run START : %BUILD_START%
ECHO Run END   : %BUILD_END%
ECHO -------------------------------------------------------------------------------
SET ERR_LVL=0
GOTO END

:END
EXIT /B %ERR_LVL%