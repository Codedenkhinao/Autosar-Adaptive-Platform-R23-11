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
SET ARAGEN_EXEC=%DEV_PATH%\ara-api\apd\ara-gen\aragen
SET ARXML_DIR=%DEV_PATH%\arxmls\model
SET "CMN_ARXMLS="
SET "INTERFACE_ARXMLS="
SET "MA1_ARXMLS="
SET "MA2_ARXMLS="


SET MA1_APPS=sample_vda sample_vsm sample_ota_client sample_ts_provider sample_per sample_supervised_app sample_adas sample_adi_osi_adapter sample_osi_adi_adapter sample_smart_camera_sensor
SET MA2_APPS=sample_ts_consumer
ECHO MA1 apps: 
FOR %%a in (%MA1_APPS%) DO (
	ECHO %%a
)
ECHO MA2 apps: 
FOR %%a in (%MA2_APPS%) DO (
	ECHO %%a
)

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
ECHO ARXML_SRCS_MA1=%ARXML_SRCS_MA1%
ECHO -----------
ECHO ARXML_SRCS_MA2=%ARXML_SRCS_MA2%
ECHO -----------


IF [!APD_MACHINE!] == [allma] (
    SET APD_MACHINE=ma1 ma2
)
FOR %%m in (%APD_MACHINE%) DO (
    ECHO **************Delete old %%m ARXML**************
    FOR /d /r "%GENERATE_DIR%\%%m" %%d in (*) DO (
        PUSHD "%%d"
        FOR /d /r %%f in (*) DO (
            DEL "%%f" /q
            RMDIR "%%f" /s /q
        )
        POPD
    )
    ECHO Generating machine artifacts
    IF [%%m] EQU [ma1] (
        python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\artifacts" -v -m=%%m -d %ARXML_SRCS_MA1%
        FOR %%a in (%MA1_APPS%) DO (
            ECHO Generating app: %%a
            python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\%%a" -v -p=%%a -g=ALL,RECURSIVE -m=%%m -d %ARXML_SRCS_MA1%
        )
    )
    IF [%%m] EQU [ma2] (
        python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\artifacts" -v -m=%%m -d %ARXML_SRCS_MA2%
        FOR %%a in (%MA2_APPS%) DO (
            ECHO Generating app: %%a
            python %ARAGEN_EXEC% -o "%GENERATE_DIR%\%%m\%%a" -v -p=%%a -g=ALL,RECURSIVE -m=%%m -d %ARXML_SRCS_MA2%
        )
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
    ECHO ERROR: Generated Adaptive Application failed.
    EXIT /B %ERRORLEVEL%
)
ECHO SUCCESS: Generated Adaptive Application.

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