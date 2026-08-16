#!/bin/bash

BUILD_START=$(date +"%Y-%m-%d %H:%M:%S")

# Declare the paths that will be used in the script
script_dir=$(dirname $(readlink -f $0))
DEV_PATH=$(dirname $script_dir)
MACHINES=("-ma1" "-ma2" "-allma")

RESET_OPT=$1
shift

MACHINE_LIST=()
# Processing arguments
if [[ " ${MACHINES[*]} " == *" $1 "* ]]; then
    if [[ "$1" == "-allma" ]]; then
        MACHINE_LIST=("ma1" "ma2")
    else
        MACHINE_LIST+=("${1#-}")
    fi
    shift
else
    echo -e "\033\031[mERROR: Target machine unknown.\033[m"
    exit 1
fi


# Checkpoint: Target machine status
for machine in ${MACHINE_LIST[*]}; do
    if docker ps -q -f name="$machine" | grep -q .; then
        echo "Container $machine exists."
    else
        echo "Container $machine does not exist."
        exit 1
    fi
done

PKG_ACTION="$1"
shift

for machine in ${MACHINE_LIST[*]}; do
    if [[ "$RESET_OPT" == "R" ]]; then
        # OTA with reset
        INPUT_DIR="../../ota/local_pkgs_reset/${machine}_packages/${PKG_ACTION}/"
        echo $INPUT_DIR
    elif [[ "$RESET_OPT" == "NR" ]]; then
        # OTA without reset
        INPUT_DIR="../../ota/local_pkgs_no_reset/${machine}_packages/${PKG_ACTION}/"
        echo $INPUT_DIR
    elif [[ "$RESET_OPT" == "M" ]]; then
        # Multiple package single vehicle package reset
        INPUT_DIR="../../ota/Multi_pkg_multi_ma/${PKG_ACTION}"
        echo $INPUT_DIR
    elif [[ "$RESET_OPT" == "S" ]]; then
        # Multiple package single SWCL and VPKG
        INPUT_DIR="../../ota/Multi_pkg_multi_ma/${machine}/${PKG_ACTION}"
        echo $INPUT_DIR
    else
        echo "Invalid reset option entered."
        exit 1
    fi
done


TARGET_MACHINE="ma1"
# Make the var directory inside sample_ota_client
docker exec "$TARGET_MACHINE" /bin/bash -c '
    if [ -d "/sysroot/opt/sample_ota_client/var" ]; then
        rm -rf "/sysroot/opt/sample_ota_client/var/*"
    else
        mkdir sysroot/opt/sample_ota_client/var/
    fi
'


# Checkpoint: Check if applications are in prepared package
for i in $*; do
    APP=`find ${INPUT_DIR}/ -name "${i}*"`
    echo "APP: ${APP}"
    if [[ "$?" == "0" ]]; then
        echo "Installing ${i}..."
        docker cp "$APP" $TARGET_MACHINE:/sysroot/opt/sample_ota_client/var/
    else
        echo "Package not found!"
        exit 1
    fi
done

# Copying/Installing the VPKG to machine
VPKG=`find ${INPUT_DIR}/ -name "ucm_vpm_simple.arvp"`
docker cp "$VPKG" $TARGET_MACHINE:/sysroot/opt/sample_ota_client/var/


# Checkpoint: Installation
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Package installed.\033[m"
else
    echo -e "\033[31mERROR: Package installation failed.\033[m"
    exit 1
fi

# Proper exit messages based on script result
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Software package and vehicle package installed.\033[m"
    BUILD_END=$(date +"%Y-%m-%d %H:%M:%S")
    echo -e "\033[33mBUILD START: $BUILD_START\033[m"
    echo -e "\033[33mBUILD END: $BUILD_END\033[m"
    exit 0
else
    echo -e "\033[31mERROR: Software package and vehicle package installation failed.\033[m"
    exit 1
fi