#!/bin/bash

# Dynamically get the number of cores to avoid system overload
NUMBER_OF_CORE=$(nproc --all)
script_dir=$(dirname $(readlink -f $0))
BUILD_START=$(date +"%Y-%m-%d %H:%M:%S")

echo "================================================================================"
echo "= Build Adaptive Application Ubuntu | $(basename $0)" 
echo "--------------------------------------------------------------------------------"

show_help() {
    echo "--------------------------------------------------------------------------------"
    echo "NAME"
    echo "    build_aa.sh"
    echo "SYNOPSIS"
    echo "	  build_aa.sh [OPTION]... <build environment> -<build machine> -<target application> -<build type>"
    echo "DESCRIPTION"
    echo "	  Build AA with various options described as below:"
    echo "	  build environment"
    echo "	  order 1   options: name                                              contents"
    echo "	                     arm                                                    arm"
    echo "	                     vir                                                virtual"
    echo "	                     (default)                    error and display option list"
    echo "	  build machine"
    echo "	  order 2   options: name                                              contents"
    echo "	                     -ma1                                                   ma1"
    echo "	                     -ma2                                                   ma2"
    echo "	                     -allma                                        all machines"
    echo "	                     (default)                                     all machines"
    echo "	  target application"
    echo "	  order 3   options: name                                              contents"
    echo "	                     -target application          only build target application"
    echo "	                     -allapp                             all applications build"
    echo "	                     (default)                           all applications build"
    echo "	  build type"
    echo "	  order *   options: name                                              contents"
    echo "	                     -Release                                           release"
    echo "	                     -RelWithDebInfo             release with debug information"
    echo "	                     -MinSizeRel                          release with min size"
    echo "	                     -Debug                                               debug"
    echo "	                     (default)                                            debug"
    echo "EXAMPLE"
    echo "	  build_aa.sh vir                                     #virtual container, all machines, all applications, debug build"
    echo "	  build_aa.sh vir -ma1 -ota_client                    #virtual container, ma1, ota_client app, debug build"
    echo "	  build_aa.sh vir -Release                            #vir container, all machines, all applications, release build"
    echo "	  build_aa.sh arm -ma1 -Release                       #arm container, ma1, all applications, release build"
    echo "	  build_aa.sh host -ma1 -Release                      #host, ma1, all applications, release build"
    echo "	  build_aa.sh                                         #error and display list"
    echo "--------------------------------------------------------------------------------"
    exit 0
}

# Define the allowed values in an array
BUILD_ENVS=("arm" "vir") 
MAS=("-ma1" "-ma2" "-allma")
BUILD_TYPES=("-Release" "-RelWithDebInfo" "-MinSizeRel" "-Debug")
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

# Check if there is at least one argument provided
if [ $# -lt 1 ]; then
    echo "Usage: $0 need atlease one argument ..."
    show_help
    exit 1  # Exit with an error code
fi


# Check if the first argument ($1) is in the array
if [[ " ${BUILD_ENVS[*]} " == *" $1 "* ]]; then
    BUILD_ENV="$1"
    shift
else
    echo "Invalid input: $1 is not in the array."
    exit 1  # Exit with an error code
fi

if [ $BUILD_ENV = "host" ] ; then BUILD_NAME="build_host" APDEMO_PATH=$(dirname $script_dir)
elif [ $BUILD_ENV = "vir" ] ; then BUILD_NAME="build_vir" APDEMO_PATH="/home/dev"
elif [ $BUILD_ENV = "arm" ] ; then BUILD_NAME="build_arm" APDEMO_PATH="/home/dev"
fi

# Set default values for optional arguments if not provided
MACHINE="allma"
TARGET_APP="allapp"
BUILD_TYPE="Debug"

# Check if optional_arg is in the MAS, BUILD_TYPES, or MA1/MA2_APPS arrays
for i in $*; do
    if [[ " ${MAS[*]} " == *" $i "* ]]; then
        MACHINE=${i#-}
    elif [[ " ${BUILD_TYPES[*]} " == *" $i "* ]]; then
        BUILD_TYPE=${i#-}
    elif [[ " ${MA1_APPS[*]} " == *" $i "* ]] || [[ " ${MA2_APPS[*]} " == *" $i "* ]]; then
        if [ $MACHINE = "allma" ]; then
            echo "Build target app can't build for both ma1 and ma2 same time, please choose one only!"
            exit 0
        elif [ ! -d "../applications/$MACHINE/$BUILD_NAME/apl_artifacts-prefix" ]; then
            echo "Need to build allapp for $MACHINE first before build target app" 
            exit
        fi
        TARGET_APP=${i#-}
    else
        echo "unknown option '$i'"
        show_help
    fi
done

echo "-- Parameters"
echo "-- * BUILD_ENV   = $BUILD_ENV"
echo "-- * MACHINE     = $MACHINE"
echo "-- * TARGET_APP  = $TARGET_APP"
echo "-- * BUILD_TYPE  = $BUILD_TYPE"
echo "-- * APDEMO_PATH = $APDEMO_PATH"


# Build AA from CMakeList of each machine 
if [[ $BUILD_ENV == "host" ]]; then
    echo "Build host is not supported"
    exit 1
else 
    if [[ $MACHINE == "allma" ]] ; then 
        MACHINE_LIST=("ma1" "ma2")
    else
        MACHINE_LIST=($MACHINE)
    fi
    [ $BUILD_ENV = "vir" ] && DOCKER_CONTAINER_NAME="sdk_ap_ubuntu" || DOCKER_CONTAINER_NAME="sdk_arm"
    for machine in ${MACHINE_LIST[*]} ; do
        echo echo "**************Build ${machine} ARXML for docker container ${DOCKER_CONTAINER_NAME}**************"
        docker exec $DOCKER_CONTAINER_NAME /bin/bash -c "source /home/ap_machine/build/$machine/sysroot/set-ap-env.sh"
        docker exec $DOCKER_CONTAINER_NAME /bin/bash -c "cd $APDEMO_PATH/applications/$machine; \
											mkdir $BUILD_NAME; cd $BUILD_NAME; \
											cmake -DCMAKE_INSTALL_PREFIX=/home/ap_machine/build/$machine/sysroot -DGEN_DEST=$APDEMO_PATH/generated/$machine -DTARGET_BUILD=\"$TARGET_APP\" -DCMAKE_BUILD_TYPE=$BUILD_TYPE ..;\
											cmake --build . -- -j $NUMBER_OF_CORE"
    done
fi
											
BUILD_END=$(date +"%Y-%m-%d %H:%M:%S")
echo "================================================================================"
echo "Build start: ${BUILD_START}"
echo "Build end:   ${BUILD_END}"

echo -e "\033[35m### $(basename $0) finished ###\033[m"
exit 0
