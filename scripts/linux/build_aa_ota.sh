#!/bin/bash

# Dynamically get the number of cores to avoid system overload
NUMBER_OF_CORE=$(nproc --all)

script_dir=$(dirname $(dirname $(readlink -f $0)))

BUILD_START=$(date +"%Y-%m-%d %H:%M:%S")

show_help()
{
    echo "============================================================================================================"
    echo "NAME: build_aa_ota.sh"
    echo "============================================================================================================"
    echo "DESCRIPTION: Generates the AA and builds a new application for OTA"
    echo "============================================================================================================"
    echo "REQUIRED ARGUMENTS IN ORDER:"
    echo "   Build Environment                      [OPTIONS: "host" "arm" "vir"]"
    echo "   Target Machine                         [OPTIONS: "-ma1" "-ma2" "allma"]"
    echo "                                          default: allma"
    echo "   Build Types <optional>                 [OPTIONS: "-Release" "-RelWithDebInfo" "-MinSizeRel" "-Debug"]"
    echo "   Application/Package Name               [OPTIONS: "-hello_app" "-goodbye_app" "-ota_app" "-lucky_app"]"
    echo "                                          default: allapp"
    echo "============================================================================================================"
    echo "USAGE SAMPLE:"
    echo "   sudo bash build_aa_ota.sh vir -ma1 -hello_app"
    echo "============================================================================================================"
    return 0
}

# Directories being used

DEV_PATH_DIR=$(dirname $script_dir)
ARAGEN_DIR="${DEV_PATH_DIR}/ara-api/apd/ara-gen/"
ARAGEN_EXEC="${ARAGEN_DIR}/aragen"
ARXML_DIR="${DEV_PATH_DIR}/arxmls/model"
CMN_ARXMLS=`find ${ARXML_DIR}/cmn -name *.arxml`
INTERFACE_ARXMLS=`find ${ARXML_DIR}/interfaces -name *.arxml`
MA1_ARXMLS=`find ${ARXML_DIR}/ma1 -name *.arxml`
MA2_ARXMLS=`find ${ARXML_DIR}/ma2 -name *.arxml`

# Define the allowed values in an array
BUILD_ENVS=("host" "arm" "vir")
BUILD_TYPES=("-Release" "-RelWithDebInfo" "-MinSizeRel" "-Debug")

MAS=("-ma1" "-ma2" "-allma")
MA1_APPS=("-sample_radar")
MA2_APPS=("-sample_fusion")

if [[ "$1" == "-h" ]]; then
    show_help
    exit 0
fi

# Default target application and target machine
MACHINE="allma"
TARGET_APP="allapp"

# Processing input arguments
for i in $*; do
    if [[ " ${MAS[*]} " == *" $i "* ]]; then
        MACHINE=${i#-}
    
    elif [[ " ${MA1_APPS[*]} " == *" $i "* ]] || [[ " ${MA2_APPS[*]} " == *" $i "* ]]; then
        if [ $MACHINE = "allma" ]; then
            echo -e "\033[032mERROR: Build target app can't build for both ma1 and ma2 same time, please choose one only!\033[m"
            exit 1
        fi
        TARGET_APP=${i#-}
    
    elif [[ " ${BUILD_ENVS[*]} " == *" $i "* ]]; then
        BUILD_ENV="$i"
    
    elif [[ " ${BUILD_TYPES[*]} " == *" $i "* ]]; then
        BUILD_TYPE=${i#-}

    else
        echo -e "\033[31mERROR: Unknown option '$i' passed.\033[m"
        show_help
        exit 1
    fi
done

# Default build type if no build type was passed by user
if [[ "$BUILD_TYPE" == "" ]]; then
    BUILD_TYPE="Debug"
fi

# Check for unfilled arguments
if [[ "$BUILD_ENV" == "" ]] || [[ "$TARGET_APP" == "" ]] || [[ "$MACHINE" == "" ]]; then
    echo -e "\033[31mERROR: Insufficient arguments passed.\033[m"
    show_help
    exit 1
fi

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

    # Generates the code and configuration for the processes indicated
    if [[ $TARGET_APP == "allapp" && "$machine" == "ma1" ]] ; then 
        APP_LIST=("sample_fusion")
    elif [[ $TARGET_APP == "allapp" && "$machine" == "ma2" ]] ; then
        APP_LIST=("sample_fusion")
    else
        APP_LIST=($TARGET_APP)
    fi

    for app in ${APP_LIST[*]}; do
        echo "Generating app: $app"
        python3 $ARAGEN_EXEC -o $DEV_PATH_DIR/generated/$machine/$app -v -p=$app -g=ALL,RECURSIVE -m=$machine -d $ARXML_SRCS
    done
done

# Checkpoint: AA Generation
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Generation success.\033[m"
else
    echo -e "\033[31mERROR: Generation failed.\033[m"
    exit 1
fi

echo "DEBUGGING CHECKPOINT: $(dirname $script_dir)"
TEMP_ADD=$(dirname $script_dir)
# Sets the build name and path based on the build environment
if [ $BUILD_ENV = "host" ] ; then BUILD_NAME="build_host" DEV_PATH=$(dirname $script_dir)
elif [ $BUILD_ENV = "vir" ] ; then BUILD_NAME="build_vir" DEV_PATH="/home/dev"
elif [ $BUILD_ENV = "arm" ] ; then BUILD_NAME="build_arm" DEV_PATH="/home/dev"
fi


# Build AA from CMakeList of each machine 
if [[ $BUILD_ENV == "host" ]]; then
    if [ $MACHINE  = "allma" ]; then 
        echo -e "\033[31mERROR: Build host can't build for both ma1 and ma2 same time, please choose one only!\033[m" 
        exit 1
    fi
    source /sysroot/set-ap-env.sh
    echo "**************Build AA Aplication $MACHINE for host**************"
    cd $DEV_PATH/applications/$MACHINE
    echo $DEV_PATH/applications/$MACHINE
    mkdir $BUILD_NAME
    cd $BUILD_NAME
    cmake -DCMAKE_INSTALL_PREFIX=/sysroot -DGEN_DEST=$DEV_PATH/generated/$MACHINE -DTARGET_BUILD="$TARGET_APP" -DCMAKE_BUILD_TYPE=$BUILD_TYPE ..
    cmake --build . -- -j $NUMBER_OF_CORE
    cmake --install .
    
else 
    if [[ $MACHINE == "allma" ]] ; then 
        MACHINE_LIST=("ma1" "ma2")
    else
        MACHINE_LIST=($MACHINE)
    fi
    [ $BUILD_ENV = "vir" ] && DOCKER_CONTAINER_NAME="sdk_ap_ubuntu" || DOCKER_CONTAINER_NAME="sdk_arm"
    for machine in ${MACHINE_LIST[*]} ; do
        # echo "**************Build ${machine} ARXML for docker container ${DOCKER_CONTAINER_NAME}**************"
        # Runs the set-ap-env.sh inside the docker container
        echo "Running set-ap-env.sh"
        docker exec $DOCKER_CONTAINER_NAME /bin/bash -c "source /home/ap_machine/build/$machine/sysroot/set-ap-env.sh"

        # Changes directory, makes a directory and changes directory into the newly made one
        # Runs the Cmake in $DEV_PATH/applications/$machine
        # Builds in the current directory
        echo "Running the build process"
        docker exec $DOCKER_CONTAINER_NAME /bin/bash -c "cd $DEV_PATH/ota/input/$machine; \ 
                                            mkdir $BUILD_NAME; cd $BUILD_NAME; \
											cmake -DCMAKE_INSTALL_PREFIX=$DEV_PATH/ota/input/aa -DCMAKE_PREFIX_PATH=/home/ap_machine/build/$machine/sysroot -DGEN_DEST=$DEV_PATH/generated/$machine -DTARGET_BUILD=\"$TARGET_APP\" -DCMAKE_BUILD_TYPE=$BUILD_TYPE ..; \
                                            cmake --build . -- -j $NUMBER_OF_CORE"
    done
fi

# Checkpoint: AA Build process
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Build success.\033[m"
else
    echo -e "\033[31mERROR: Build failed.\033[m"
    exit 1
fi

# Proper exit messages based on script result
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Software application for $TARGET_APP built.\033[m"
    BUILD_END=$(date +"%Y-%m-%d %H:%M:%S")
    echo -e "\033[33mBUILD START: $BUILD_START\033[m"
    echo -e "\033[33mBUILD END: $BUILD_END\033[m"
    exit 0
else
    echo -e "\033[31mERROR: Software application generation failed.\033[m"
    show_help
    exit 1
fi
