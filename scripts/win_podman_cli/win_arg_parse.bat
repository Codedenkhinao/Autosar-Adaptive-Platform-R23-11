@ECHO OFF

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
SET IMAGE_NAME=apdr23_ubuntu
SET IMAGE_TAG=latest
SET CONTAINER_NAME=apdr23_builder
SET APD_MACHINE=ma1
SET BUILD_TYPE=Debug
SET TARGET_APP=allapp
SET TARGET_ENV=dev
SET DOCKER_NET_NAME=maaz_network
SET CONTAINER_ADD=192.168.1.10

@REM Variable setting flags.
SET ARG_FLAG=FALSE
SET ARG_DIN=FALSE
SET ARG_DIT=FALSE
SET ARG_DCN=FALSE
SET ARG_MAT=FALSE
SET ARG_BLDT=FALSE
SET ARG_TAPP=FASLE
SET ARG_TENV=FASLE
SET ARG_NETN=FALSE
SET ARG_CAPP=FALSE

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
    IF [%%x] == [-te] (
        SET ARG_TENV=TRUE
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
        IF [!ARG_TENV!] == [TRUE] (
            SET TARGET_ENV=%%x
            SET ARG_FLAG=FALSE
            SET ARG_TENV=FALSE   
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
    IF [!ARG_TENV!] == [TRUE] (
        SET ARG_FLAG=TRUE
    )
)

EXIT /B 0

@REM -------------------------------------------------------------------------------
@REM End of Argument parser
@REM ===============================================================================

:HELP
CALL Help.bat
EXIT /B %ERRORLEVEL%