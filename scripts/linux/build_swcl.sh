#!/bin/bash
NUMBER_OF_CORE=8
script_dir=$(dirname $(readlink -f $0))

BUILD_START=$(date +"%Y-%m-%d %H:%M:%S")

show_help() {
    echo " -----------------------------------------------"
    echo "NAME"
    echo "		build_swcl.sh"
    echo "SYNOPSIS"
    echo "		build_swcl.sh [OPTION]... <build environment> -<build machine> -<target application> -<build type>"
    echo "DESCRIPTION"
    echo "		Build SWCL with various options described as below:"
    echo "		build environment"
    echo "		order 1   options: name                                              contents"
    echo "		                   arm                                                    arm"
    echo "		                   vir                                                virtual"
    echo "		                   (default)                    error and display option list"
    echo "		build machine"
    echo "		order 2   options: name                                              contents"
    echo "		                   -ma1                                                   ma1"
    echo "		                   -ma2                                                   ma2"
    echo "		                   -allma                                        all machines"
    echo "		                   (default)                                     all machines"
    echo "		target application"
    echo "		order 3   options: name                                              contents"
    echo "		                   -target application          only build target application"
    echo "		                   -allapp                             all applications build"
    echo "		                   (default)                           all applications build"
    echo "		build type"
    echo "		order *   options: name                                              contents"
    echo "		                   -Release                                           release"
    echo "		                   -RelWithDebInfo             release with debug information"
    echo "		                   -MinSizeRel                          release with min size"
    echo "		                   -Debug                                               debug"
    echo "		                   (default)                                            debug"
    echo "EXAMPLE"
    echo "		build_swcl.sh vir -ma1                                #virtual container, ma1, all applications, debug build"
    echo "		build_swcl.sh vir -ma1 -hello_app                     #virtual container, ma1, hello_app app, debug build"
    echo "		build_swcl.sh arm -ma1 -Release                       #arm container, ma1, all applications, release build"
    echo "		build_swcl.sh                                         #error and display list"
    echo " -----------------------------------------------"
    exit 0
}

# Define the allowed values in an array
BUILD_ENVS=("arm" "vir") 
MAS=("-ma1" "-ma2" "-allma")
BUILD_TYPES=("-Release" "-RelWithDebInfo" "-MinSizeRel" "-Debug")
MA1_APPS=(
        "-hello_app"
        "-proxy_app"
        "-skeleton_app"
    )
MA2_APPS=(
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

# Check MAAZ_AP folder path from $1
APDEMO_PATH="/home/dev"
if [ $BUILD_ENV = "vir" ] ; then BUILD_NAME="build_vir" SWCL_NAME="swcl_vir" 
elif [ $BUILD_ENV = "arm" ] ; then BUILD_NAME="build_arm" SWCL_NAME="swcl_arm" 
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
        fi
        TARGET_APP=${i#-}
    else
        echo "unknown option '$i'"
        show_help
    fi
done

echo $BUILD_ENV
echo $MACHINE
echo $TARGET_APP
echo $BUILD_TYPE
echo $APDEMO_PATH


# Build SWCL from CMakeList of each machine 
if [[ $MACHINE == "allma" ]] ; then 
    MACHINE_LIST=("ma1" "ma2")
else
    MACHINE_LIST=($MACHINE)
fi
[ $BUILD_ENV = "vir" ] && DOCKER_CONTAINER_NAME="sdk_ap_ubuntu" || DOCKER_CONTAINER_NAME="sdk_arm"
for machine in ${MACHINE_LIST[*]} ; do
    echo echo "**************Build ${machine} ARXML for docker container ${DOCKER_CONTAINER_NAME}**************"
    docker exec $DOCKER_CONTAINER_NAME /bin/bash -c "source /home/ap_machine/build/$machine/sysroot/set-ap-env.sh"
    docker exec $DOCKER_CONTAINER_NAME /bin/bash -c "cd $APDEMO_PATH/swcl/$machine; \
                                        mkdir $BUILD_NAME; cd $BUILD_NAME; \
                                        cmake -DCMAKE_INSTALL_PREFIX=$APDEMO_PATH/swcl/$machine/$SWCL_NAME -DCMAKE_PREFIX_PATH=/home/ap_machine/build/$machine/sysroot -DGEN_DEST=$APDEMO_PATH/generated/$machine -DTARGET_BUILD=\"$TARGET_APP\" -DCMAKE_BUILD_TYPE=$BUILD_TYPE ..; \
                                        cmake --build . -- -j $NUMBER_OF_CORE"
done

BUILD_END=$(date +"%Y-%m-%d %H:%M:%S")
echo "================================================================================"
echo "Build start: ${BUILD_START}"
echo "Build end:   ${BUILD_END}"

echo -e "\033[35m### $(basename $0) finished ###\033[m"
exit