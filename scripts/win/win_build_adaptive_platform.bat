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

SET MAAZ_AP=/home/MAAZ_AP
SET APD_OUT_DIR=/home/ap_machine/build/%BUILD_TYPE%

IF [!APD_MACHINE!] == [allma] (
    SET APD_MACHINE=ma1 ma2
)

ECHO -------------------------------------------------------------------------------
ECHO Build Params
ECHO -------------------------------------------------------------------------------
ECHO - CONTAINER_NAME        : %CONTAINER_NAME%
ECHO - APD_MACHINE           : %APD_MACHINE%
ECHO - BUILD_TYPE            : %BUILD_TYPE%
ECHO -------------------------------------------------------------------------------
ECHO - apd source dir        : %MAAZ_AP%
ECHO - apd output dir        : %APD_OUT_DIR%
ECHO -------------------------------------------------------------------------------

SET BUILD_START=%date%_%time%

FOR %%m in (%APD_MACHINE%) DO (
    ECHO = Building APD machine %%m
    docker exec %CONTAINER_NAME% /bin/bash -c "mkdir -p %APD_OUT_DIR%/%%m"
    docker exec %CONTAINER_NAME% /bin/bash -c "cp -r %MAAZ_AP%/scripts/sysroot %APD_OUT_DIR%/%%m"
    docker exec %CONTAINER_NAME% /bin/bash -c "%APD_OUT_DIR%/%%m/sysroot/set-ap-env_for_win.sh; cd %MAAZ_AP%/ara-api/machines/%%m; mkdir %BUILD_TYPE%; cd %BUILD_TYPE%; cmake -DCMAKE_INSTALL_PREFIX=%APD_OUT_DIR%/%%m/sysroot -DGEN_DEST=%MAAZ_AP%/generated/%%m -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ..; cmake --build . -- -j $(nproc)"
    IF [!ERRORLEVEL!] NEQ [0] (
        ECHO BUILD ADAPTIVE PLATFORM MACHINE %%m FAILED !
        EXIT /B %ERRORLEVEL%
    )
)
ECHO FINISH BUILDING ADAPTIVE PLATFORM

:ENDING
SET BUILD_END=%date%_%time%
ECHO -------------------------------------------------------------------------------
ECHO Build START : %BUILD_START%
ECHO Build END   : %BUILD_END%
ECHO -------------------------------------------------------------------------------
SET ERR_LVL=0
GOTO END

:END
EXIT /B %ERR_LVL%