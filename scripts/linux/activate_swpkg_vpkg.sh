#!/bin/bash

BUILD_START=$(date +"%Y-%m-%d %H:%M:%S")

show_help()
{
    echo "============================================================================================================"
    echo "NAME: activate_swpkg_vpkg.sh"
    echo "============================================================================================================"
    echo "DESCRIPTION: Copies the software package and vehicle package to the sample_ota_client directory and installs them."
    echo "============================================================================================================"
    echo "REQUIRED ARGUMENTS:"
    echo "   Application/Package Name    [OPTIONS: hello_app]"
    echo "============================================================================================================"
    echo "USAGE SAMPLE:"
    echo "   activate_swpkg_vpkg.sh -ma1 hello_app"
    echo "   activate_swpkg_vpkg.sh -h"
    echo "============================================================================================================"
    return 0
}

# Declare the paths that will be used in the script
script_dir=$(dirname $(dirname $(readlink -f $0)))
DEV_PATH=$(dirname $script_dir)

# Processing arguments
if [[ "-ma1" == "$1" ]]; then
    MACHINE=${1#-}
    shift
elif [[ "-h" == *"$1"* ]]; then
    show_help
    exit 0
else
    echo -e "\033\031[mERROR: Target machine unknown.\033[m"
    show_help
    exit 1
fi

# Checkpoint: Target machine status
if docker ps -q -f name="$MACHINE" | grep -q .; then
    echo "Container $MACHINE exists."
else
    echo "Container $MACHINE does not exist."
    show_help
    exit 1
fi

SWPKG_PATH=${DEV_PATH}/ota/output/swpkg/*
VPKG_PATH=${DEV_PATH}/ota/output/vpkg/*


# Make the var directory inside sample_ota_client
docker exec ma1 /bin/bash -c '
    if [ -d "/sysroot/opt/sample_ota_client/var" ]; then
        rm -rf "/sysroot/opt/sample_ota_client/var/*"
    else
        mkdir sysroot/opt/sample_ota_client/var/
    fi
'

# Taking in arguments for software list
SWPKG_LIST=()
for i in $@; do
    echo "$i"
    SWPKG_LIST+=("${i}")
done
echo ${SWPKG_LIST[@]}

# Installation of software packages
for file in $SWPKG_PATH; do
    # Check if file is in the SWPKG_LIST array
    for pkg in "${SWPKG_LIST[@]}"; do
        if [[ "$file" == *"$pkg"* ]]; then
            echo "$file"
            docker cp "$file" ma1:/sysroot/opt/sample_ota_client/var/
        fi
    done
done

# Installation of vehicle package
for file in $VPKG_PATH; do
    echo "$file"
    docker cp "$file" "$MACHINE":/sysroot/opt/sample_ota_client/var/
done

# Proper exit messages based on script result
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Software package and vehicle package installed.\033[m"
    BUILD_END=$(date +"%Y-%m-%d %H:%M:%S")
    echo -e "\033[33mBUILD START: $BUILD_START\033[m"
    echo -e "\033[33mBUILD END: $BUILD_END\033[m"
    exit 0
else
    echo -e "\033[31mERROR: Software package and vehicle package installation failed.\033[m"
    show_help
    exit 1
fi