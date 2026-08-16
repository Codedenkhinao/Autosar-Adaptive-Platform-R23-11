#!/bin/bash

# Dynamically get the number of cores to avoid system overload
NUMBER_OF_CORE=$(nproc --all)

script_dir=$(dirname $(readlink -f $0))

BUILD_START=$(date +"%Y-%m-%d %H:%M:%S")

show_help() {
    echo " -----------------------------------------------"
    echo "NAME"
    echo "        build_ap.sh"
    echo "SYNOPSIS"
    echo "        build_ap.sh [OPTION]... <build environment> -<build machine> -<build type> -<log type>"
    echo "DESCRIPTION"
    echo "        Build AP with various options described as below:"
    echo "        build environment"
    echo "        order 1   options: name                                              contents"
    echo "                           host                                                  host"
    echo "                           arm                                                    arm"
    echo "                           vir                                                virtual"
    echo "                           (default)                    error and display option list"
    echo "        build machine"
    echo "        order 2   options: name                                              contents"
    echo "                           -ma1                                                   ma1"
    echo "                           -ma2                                                   ma2"
    echo "                           -allma                                        all machines"
    echo "                           (default)                                     all machines"
    echo "        build type"
    echo "        order *   options: name                                              contents"
    echo "                           -Release                                           release"
    echo "                           -RelWithDebInfo             release with debug information"
    echo "                           -MinSizeRel                          release with min size"
    echo "                           -Debug                                               debug"
    echo "                           (default)                                            debug"
    echo "        log type"
    echo "        order *   options: name                                              contents"
    echo "                           -logon                                              log on"
    echo "                           -logoff                                        all log off"
    echo "                           (default)                                            logon"
    echo "EXAMPLE"
    echo "        build_ap.sh vir                                     #virtual container, all machines, debug build, log on"
    echo "        build_ap.sh arm -ma1 -Release                       #arm, ma1, release build, log on"
    echo "        build_ap.sh arm -ma1 -Release -logoff               #arm, ma1, release build, log off"
    echo "        build_ap.sh                                         #error and display list"
    echo " -----------------------------------------------"
    exit 0
}

# Define the allowed values in an array
BUILD_ENVS=("host" "arm" "vir")
MAS=("-ma1" "-ma2" "-allma")
BUILD_TYPES=("-Release" "-RelWithDebInfo" "-MinSizeRel" "-Debug")
LOG_TYPES=("-logon" "-logoff")

# Check if there is at least one argument provided and exits if none is provided
if [ $# -lt 1 ]; then
    echo "Usage: $0 need atleast one argument ..."
    show_help
    exit 1
fi


# Check if the first argument ($1) is in the array
if [[ " ${BUILD_ENVS[*]} " == *" $1 "* ]]; then
    BUILD_ENV="$1"
    shift
else
    echo "Invalid input: $1 is not in the array."
    exit 1  # Exit with an error code
fi

# Sets the directory name and the path depending on the build directory passed as argument
if [ $BUILD_ENV = "host" ] ; then BUILD_NAME="build_host" APDEMO_PATH=$(dirname $script_dir)
elif [ $BUILD_ENV = "vir" ] ; then BUILD_NAME="build_vir" APDEMO_PATH="/home/dev"
elif [ $BUILD_ENV = "arm" ] ; then BUILD_NAME="build_arm" APDEMO_PATH="/home/dev"
fi

# Set default values for optional arguments if not provided
MACHINE="allma"
BUILD_TYPE="Debug"
DISABLE_LOG="Off"

# Check if optional_arg is in the MAS, BUILD_TYPES, or LOG_TYPES arrays
for i in $*; do
    if [[ " ${MAS[*]} " == *" $i "* ]]; then
        MACHINE=${i#-}
    elif [[ " ${BUILD_TYPES[*]} " == *" $i "* ]]; then
        BUILD_TYPE=${i#-}
    elif [[ " ${LOG_TYPES[*]} " == *" $i "* ]]; then
        LOG_TYPE=${i#-}
        [ $LOG_TYPE = "logon" ] && DISABLE_LOG="Off" || DISABLE_LOG="ON"
    else
        echo "unknown option '$i'"
        show_help
        exit 1
    fi
done

echo "BUILD_ENV = $BUILD_ENV"
echo "MACHINE = $MACHINE"
echo "BUILD_TYPE = $BUILD_TYPE"
echo "APDEMO_PATH = $APDEMO_PATH"
echo "DISABLE_LOG = $DISABLE_LOG"


# Build AP from CMakeList of each machine

if [[ $BUILD_ENV == "host" ]]; then
    if [ $MACHINE  = "allma" ]; then
        echo "Build host can't build for both ma1 and ma2 same time, please choose one only!"
        exit 0
    fi
    echo "**************Build AP $MACHINE for host**************"
    # Recursively copies the sysroot into the root directory
    cp -r $APDEMO_PATH/scripts/sysroot /

    # Change directory
    cd $APDEMO_PATH/ara-api/machines/$MACHINE

    # Inside the current directory make a subdirectory and cd to it
    mkdir $BUILD_NAME
    cd $BUILD_NAME

    # Runs the CMAKE file in $APDEMO_PATH/ara-api/machines/$MACHINE
    # -DCMAKE_INSTALL_PREFIX --> base directory where the built files will be installed
    # -DGEN_DEST -->  directory where generated files will be placed

    cmake -DCMAKE_INSTALL_PREFIX=/sysroot -DGEN_DEST=$APDEMO_PATH/generated/$MACHINE -DCMAKE_BUILD_TYPE=$BUILD_TYPE ..

    # Invokes the build process in the current directory
    cmake --build . -- -j $NUMBER_OF_CORE

    # Installs the built project into the current directory
    cmake --install .

else
    if [[ $MACHINE == "allma" ]] ; then
        MACHINE_LIST=("ma1" "ma2")
    else
        MACHINE_LIST=($MACHINE)
    fi
    [ $BUILD_ENV = "vir" ] && DOCKER_CONTAINER_NAME="sdk_ap_ubuntu" || DOCKER_CONTAINER_NAME="sdk_arm"
    for machine in ${MACHINE_LIST[*]} ; do
        # Builds the AP in the docker container
        echo "**************Build AP ${machine} for docker container ${DOCKER_CONTAINER_NAME}**************"

        # Makes a directory inside docker container
        # Recursively copies the files from one directory to another [unsure if source directory is local or virtual]
        docker exec $DOCKER_CONTAINER_NAME /bin/bash -c "mkdir -p /home/ap_machine/build/$machine; \
                                            cp -r $APDEMO_PATH/scripts/sysroot /home/ap_machine/build/$machine"
        # At this point: The only content of ap_machine/build/ma1/sysroot is the one copied from scripts/sysroot

        # Change directory to indicated local directory
        # Make a directory of the build name and go inside it
         # Runs the CMAKE file in $APDEMO_PATH/ara-api/machines/$MACHINE
        # -DCMAKE_INSTALL_PREFIX --> base directory where the built files will be installed
        # -DGEN_DEST -->  directory where generated files will be placed
        # Invokes the build process in the current directory
        docker exec $DOCKER_CONTAINER_NAME /bin/bash -c "cd $APDEMO_PATH/ara-api/machines/$machine; \
                                            mkdir $BUILD_NAME; cd $BUILD_NAME; \
                                             cmake -DCMAKE_INSTALL_PREFIX=/home/ap_machine/build/$machine/sysroot -DGEN_DEST=$APDEMO_PATH/generated/$machine -DCMAKE_BUILD_TYPE=$BUILD_TYPE ..;\
                                            cmake --build . -- -j $NUMBER_OF_CORE"
    done
fi

BUILD_END=$(date +"%Y-%m-%d %H:%M:%S")
echo "================================================================================"
echo "Build start: ${BUILD_START}"
echo "Build end:   ${BUILD_END}"

echo -e "\033[35m### $(basename $0) finished ###\033[m"
exit
