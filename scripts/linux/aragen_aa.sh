#!/bin/bash
BUILD_START=$(date +"%Y-%m-%d %H:%M:%S")
script_dir=$(dirname $(readlink -f $0))

echo "================================================================================"
echo "= Create SDK AP Ubuntu | $(basename $0)" 
echo "--------------------------------------------------------------------------------"

show_help() {
    echo "--------------------------------------------------------------------------------"
    echo "NAME"
    echo "    aragen_aa.sh"
    echo "SYNOPSIS"
    echo "    aragen_aa.sh [OPTION]... -<aragen machine> -<target application>"
    echo "DESCRIPTION"
    echo "	  Generate AA with various options described as below:"
    echo "	  aragen machine"
    echo "	  order 1   options: name                                              contents"
    echo "	                     ma1                                                    ma1"
    echo "	                     ma2                                                    ma2"
    echo "	                     allma                                         all machines"
    echo "	                     (default)                                     all machines"
    echo "	  target application"
    echo "	  order 2   options: name                                              contents"
    echo "	                     target application           only build target application"
    echo "	                     allapp                              all applications build"
    echo "	                     (default)                           all applications build"
    echo "EXAMPLE"
    echo "	  aragen_aa.sh                                  #all machines, all applications"
    echo "	  aragen_aa.sh -ma1 -ota_client                 #ma1, ota_client app"
    echo "	  aragen_aa.sh -ma1                             #ma1, all applications"
    echo "	  aragen_aa.sh -h                               #show help"
    echo "--------------------------------------------------------------------------------"
    exit 0
}

APDEMO_PATH=$(dirname $script_dir)/..
ARAGEN_DIR="${APDEMO_PATH}/ara-api/apd/ara-gen/"
ARAGEN_EXEC="${ARAGEN_DIR}/aragen"
ARXML_DIR="${APDEMO_PATH}/arxmls/model"
CMN_ARXMLS=`find ${ARXML_DIR}/cmn -name *.arxml`
INTERFACE_ARXMLS=`find ${ARXML_DIR}/interfaces -name *.arxml`
MA1_ARXMLS=`find ${ARXML_DIR}/ma1 -name *.arxml`
MA2_ARXMLS=`find ${ARXML_DIR}/ma2 -name *.arxml`


echo "APDEMO_PATH      = $APDEMO_PATH"
echo "ARAGEN_EXEC      = $ARAGEN_EXEC"
echo "ARXML_DIR        = $ARXML_DIR"
echo "CMN_ARXMLS       = $CMN_ARXMLS"
echo "INTERFACE_ARXMLS = $INTERFACE_ARXMLS"
echo "MA1_ARXMLS       = $MA1_ARXMLS"
echo "MA2_ARXMLS       = $MA2_ARXMLS"


# Define the allowed values in an array
MAS=("-ma1" "-ma2" "-allma")
MA1_APPS=(
        "-sample_vda"
        "-sample_vsm"
        "-sample_ota_client"
        "-sample_ts_provider"
        "-sample_per"
        "-sample_supervised_app"
        "-sample_adas"
        "-sample_adi_osi_adapter"
        "-sample_osi_adi_adapter"
        "-sample_smart_camera_sensor"
    )
MA2_APPS=(
        "-sample_ts_consumer"
    )

echo "ma1 apps: ${MA1_APPS[*]}" 
echo "ma2 apps: ${MA2_APPS[*]}" 

# Set default values for optional arguments if not provided
MACHINE="allma"
TARGET_APP="allapp"

# Check if optional_arg is in the MAS, or MA1/MA2_APPS arrays
for i in $*; do
    if [[ " ${MAS[*]} " == *" $i "* ]]; then
        MACHINE=${i#-}
    elif [[ " ${MA1_APPS[*]} " == *" $i "* ]] || [[ " ${MA2_APPS[*]} " == *" $i "* ]]; then
        if [ $MACHINE = "allma" ]; then
            echo "Build target app can't build for both ma1 and ma2 same time, please choose one only!"
            exit 0
        fi
        TARGET_APP=$i
    else
        echo "unknown option '$i'"
        show_help
    fi
done

echo "-- Parameters"
echo "-- * BUILD_ENV  = $BUILD_ENV"
echo "-- * MACHINE    = $MACHINE"
echo "-- * TARGET_APP = $TARGET_APP"

# Generate AA for each machine 
MACHINE_LIST=($MACHINE)
if [[ $MACHINE == "allma" ]] ; then 
    MACHINE_LIST=("ma1" "ma2")
fi

for machine in ${MACHINE_LIST[*]} ; do
    echo "Current machine: $machine"

    ARXML_SRCS=()
    if [[ $machine == "ma1" ]]; then
        ARXML_SRCS="$CMN_ARXMLS $INTERFACE_ARXMLS $MA1_ARXMLS"
    elif [[ $machine == "ma2" ]]; then
        ARXML_SRCS="$CMN_ARXMLS $INTERFACE_ARXMLS $MA2_ARXMLS"
    fi

    # echo "Deleting old generated files"
    # find $APDEMO_PATH/generated/$machine -mindepth 2 -delete

    echo "Generating machine artifacts"
    python3 $ARAGEN_EXEC -o $APDEMO_PATH/generated/$machine/artifacts -v -m=$machine -d $ARXML_SRCS

    echo "Target app: ${TARGET_APP}"

    APP_LIST=$TARGET_APP
    if [[ $TARGET_APP == "allapp" ]] ; then 
        if [[ $machine == "ma1" ]]; then
            APP_LIST="${MA1_APPS[*]}"
        elif [[ $machine == "ma2" ]]; then
            APP_LIST="${MA2_APPS[*]}"
        fi
    fi

    echo "App list: ${APP_LIST[*]}"

    for app in ${APP_LIST[*]} ; do
        current_app=${app:1}
        echo "Generating app: $current_app"
        python3 $ARAGEN_EXEC -o $APDEMO_PATH/generated/$machine/$current_app -v -p=$current_app -g=ALL,RECURSIVE -m=$machine -d $ARXML_SRCS
    done
done

BUILD_END=$(date +"%Y-%m-%d %H:%M:%S")
echo "================================================================================"
echo "Build start: ${BUILD_START}"
echo "Build end:   ${BUILD_END}"

echo -e "\033[35m### $(basename $0) finished ###\033[m"
exit