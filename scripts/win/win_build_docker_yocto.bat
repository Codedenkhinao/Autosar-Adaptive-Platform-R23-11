@ECHO OFF
SETLOCAL ENABLEDELAYEDEXPANSION

ECHO ===============================================================================
ECHO ##########  RUNNING win_build_docker_yocto.bat  ###############################
ECHO -------------------------------------------------------------------------------

@REM ===============================================================================
@REM Start of Argument parser
@REM -------------------------------------------------------------------------------
@REM Please make this part identical to all win_*.bat file since batch files can't inherit other batch files.
@REM Do this to avoid breakage. Unless you convert this to ps script!

IF [%1] == [-h] (
    GOTO HELP
)
IF [%1] == [--help] (
    GOTO HELP
)
IF [%1] == [/?] (
    GOTO HELP
)

@REM Default values.
SET IMAGE_NAME=apdr23_yocto
SET IMAGE_TAG=latest
SET CONTAINER_NAME=apdr23_builder
SET APD_MACHINE=ma1
SET BUILD_TYPE=Debug
SET TARGET_APP=allapp

@REM Variable setting flags.
SET ARG_FLAG=FALSE
SET ARG_DIN=FALSE
SET ARG_DIT=FALSE
SET ARG_DCN=FALSE
SET ARG_MAT=FALSE
SET ARG_BLDT=FALSE
SET ARG_TAPP=FASLE

@REM Loop and check each argument.
FOR %%x in (%*) DO (
    @REM Check for arguments.
    IF [%%x] == [-din] (
        SET ARG_DIN=TRUE
    )
    IF [%%x] == [-dit] (
        SET ARG_DIT=TRUE
    )
    IF [%%x] == [-dcn] (
        SET ARG_DCN=TRUE
    )
    IF [%%x] == [-ma] (
        SET ARG_MAT=TRUE
    )
    IF [%%x] == [-bt] (
        SET ARG_BLDT=TRUE
    )
    IF [%%x] == [-ta] (
        SET ARG_TAPP=TRUE
    )

    @REM Set the the variable according to flags.
    IF [!ARG_FLAG!] == [TRUE] (
        IF [!ARG_DIN!] == [TRUE] (
            SET IMAGE_NAME=%%x
            SET ARG_FLAG=FALSE
            SET ARG_DIN=FALSE
        )
        IF [!ARG_DIT!] == [TRUE] (
            SET IMAGE_TAG=%%x
            SET ARG_FLAG=FALSE
            SET ARG_DIT=FALSE
        )
        IF [!ARG_DCN!] == [TRUE] (
            SET CONTAINER_NAME=%%x
            SET ARG_FLAG=FALSE
            SET ARG_DCN=FALSE   
        )
        IF [!ARG_MAT!] == [TRUE] (
            SET APD_MACHINE=%%x
            SET ARG_FLAG=FALSE
            SET ARG_MAT=FALSE   
        )
        IF [!ARG_BLDT!] == [TRUE] (
            SET BUILD_TYPE=%%x
            SET ARG_FLAG=FALSE
            SET ARG_BLDT=FALSE   
        )
        IF [!ARG_TAPP!] == [TRUE] (
            SET TARGET_APP=%%x
            SET ARG_FLAG=FALSE
            SET ARG_TAPP=FALSE   
        )
    )

    @REM For setting ARG_FLAG to true.
    @REM That means the next argument is a value.
    IF [!ARG_DIN!] == [TRUE] (
        SET ARG_FLAG=TRUE
    )
    IF [!ARG_DIT!] == [TRUE] (
        SET ARG_FLAG=TRUE
    )
    IF [!ARG_DCN!] == [TRUE] (
        SET ARG_FLAG=TRUE
    )
    IF [!ARG_MAT!] == [TRUE] (
        SET ARG_FLAG=TRUE
    )
    IF [!ARG_BLDT!] == [TRUE] (
        SET ARG_FLAG=TRUE
    )
    IF [!ARG_TAPP!] == [TRUE] (
        SET ARG_FLAG=TRUE
    )
)

@REM -------------------------------------------------------------------------------
@REM End of Argument parser
@REM ===============================================================================

SET APD_DIR=%CD%\..\..\

@REM Create a base docker base image from yocto footfs.at.bz2 file

ECHO Building docker image
ECHO -------------------------------------------------------------------------------
ECHO - docker image name     : %IMAGE_NAME%
ECHO - docker image tag      : %IMAGE_TAG%
ECHO - docker container name : %CONTAINER_NAME%
ECHO -------------------------------------------------------------------------------
ECHO - apd r23-11 source dir : %APD_DIR%
ECHO -------------------------------------------------------------------------------

CD ../
ECHO = Building docker image %IMAGE_NAME%:%IMAGE_TAG%.
docker build --file docker/Dockerfile_apdr23_builder -t %IMAGE_NAME%:%IMAGE_TAG% .

SET ERR_LVL=%ERRORLEVEL%

IF [%ERR_LVL%] NEQ [0] (
    ECHO Docker image %IMAGE_NAME%:%IMAGE_TAG% build FAILED !
    GOTO ENDING
)
ECHO   - Docker image %IMAGE_NAME%:%IMAGE_TAG% build SUCCESS !
ECHO -------------------------------------------------------------------------------

ECHO = Stoping docker container %CONTAINER_NAME% if any.
docker stop %CONTAINER_NAME%

ECHO = Existing docker container %CONTAINER_NAME% if any.
docker rm %CONTAINER_NAME%

ECHO = Creating docker container %CONTAINER_NAME%.
docker create -it^
    --privileged^
    --name %CONTAINER_NAME%^
    -v %APD_DIR%\:/home/MAAZ_AP/^
    --entrypoint /bin/bash^
    %IMAGE_NAME%:%IMAGE_TAG%
SET ERR_LVL=%ERRORLEVEL%

IF [%ERR_LVL%] NEQ [0] (
    ECHO Docker container %CONTAINER_NAME% create FAILED !
    GOTO ENDING
)
ECHO   - Docker container CONTAINER_NAME create SUCCESS !
ECHO -------------------------------------------------------------------------------

ECHO = Creating docker container %CONTAINER_NAME%.
docker start %CONTAINER_NAME%
SET ERR_LVL=%ERRORLEVEL%

IF [%ERR_LVL%] NEQ [0] (
    ECHO Docker container %CONTAINER_NAME% start FAILED !
    GOTO ENDING
)
ECHO   - Docker container CONTAINER_NAME start SUCCESS !
ECHO -------------------------------------------------------------------------------
GOTO ENDING

:HELP
CALL Help.bat
ECHO -------------------------------------------------------------------------------
SET ERR_LVL=1

:ENDING
EXIT /B %ERR_LVL%