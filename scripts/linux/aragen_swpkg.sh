#!/bin/bash

show_help(){
    echo "============================================================================================================"
    echo "NAME: aragen_swpkg.sh"
    echo "============================================================================================================"
    echo "DESCRIPTION: Creates the manifest for software cluster and software package and packages them to a zip file."
    echo "============================================================================================================"
    echo "REQUIRED ARGUMENTS:"
    echo "   Package Version             <-pkg_ver>"
    echo "   Package Action Type         <-pkg_action>      [OPTIONS: Install, Upgrade, Remove]"
    echo "   Function Group              <-fg>              [OPTIONS: UpdatableApplicationFG or None]"
    echo "   Application Name                               [OPTIONS: hello_app, etc.]"
    echo "============================================================================================================"
    echo "USAGE SAMPLE:"
    echo "   aragen_swpkg.sh -pkg_ver 1.0.0 -pkg_action Install hello_app ----> OTA with Reset"
    echo "   aragen_swpkg.sh -pkg_ver 1.0.0 -pkg_action Install -fg UpdatableApplicationFG hello_app ----> OTA with Reset"
    echo "   aragen_swpkg.sh -pkg_ver 1.0.0 -pkg_action Install -fg UpdatableApplicationFG hello_app goodbye_app----> Multiple Applications in One SWCL"
    echo "============================================================================================================"
    return 0
}

BUILD_START=$(date +"%Y-%m-%d %H:%M:%S")
script_dir=$(dirname $(dirname $(readlink -f $0)))

# Declare the paths that will be used in the script
DEV_PATH=$(dirname $script_dir)
ARAGEN_DIR="${DEV_PATH}/ara-api/apd/ara-gen/"
ARAGEN_EXEC="${ARAGEN_DIR}/aragen"

# Output directory for generated software package
OUTPUT_SWPKG="${DEV_PATH}/ota/output/swpkg"

# Check if the directory exists
if [ ! -d "$OUTPUT_SWPKG" ]; then
    mkdir -p "$OUTPUT_SWPKG"
fi

# Input directory
INPUT_DIR="${DEV_PATH}/ota/input/swpkg/"

# Processing user arguments
# Default value for FUNC_GRP is none which sets in motion OTA with Reset
FUNC_GRP="" 

while [[ "$*" == "-"* ]]; do
    case "$1" in
        -pkg_ver)
            PKG_VER="$2"
            shift
            shift
            echo "Package Version: $PKG_VER"
            ;;
        -pkg_action)
            PKG_ACTION="$2"
            shift
            shift
            echo "Package Action: $PKG_ACTION"
            if [[ "$PKG_ACTION" != "Install" ]] && [[ "$PKG_ACTION" != "Update" ]] && [[ "$PKG_ACTION" != "Remove" ]]; then
                echo -e "\033[31mERROR: Invalid package action.\033[m"
            fi
            ;;
        -fg)
            FUNC_GRP="$2"
            shift
            shift
            echo "Function Group: $FUNC_GRP"
            ;;
        *)
            echo -e "\033[34mSPECIAL CASE: Arguments passed does not match. Press Ctrl C to exit infinite loop\033[m"
            ;;
    esac
done

APP_LIST=()
for i in $*; do
    APP_LIST+=($i)
    shift
done
echo "Applications: ${APP_LIST[@]}"

# Create the name of the directory to be passed as argument ARAGEN
IFS=''
DIR_NAME="${APP_LIST[*]}"
echo $DIR_NAME
mkdir -p ${DEV_PATH}/ota/input/swpkg/${DIR_NAME}

# Checkpoint: Package version and action as well as package name is passed
if [[ "$PKG_VER" == "" ]] || [[ "$PKG_ACTION" == "" ]]; then
    echo -e "\033[31mARGUMENT ERROR: Insufficient arguments passed.\033[m"
    show_help
    exit 1
fi

# Processing files to serve as aragen input
TPL_SWPKG=`find ${INPUT_DIR}/ -name TEMPLATE_SWPKG_MANIFEST.json`
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Software Package manifest found.\033[m"
else
    echo -e "\033[31mERROR: Software Package manifest not found\033[m"
    exit 1
fi

TPL_SWCL=`find ${INPUT_DIR}/ -name TEMPLATE_SWCL_MANIFEST.json`
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Software Cluster manifest found.\033[m"
else
    echo -e "\033[31mERROR: Software Cluster manifest not found\033[m"
    exit 1
fi

VENDOR_CER=`find ${INPUT_DIR}/ -name vendor_crt.pem`
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Vendor certificate found.\033[m"
else
    echo -e "\033[31mERROR: Vendor certificate not found\033[m"
    exit 1
fi

VENDOR_KEY=`find ${INPUT_DIR}/ -name vendor_key.pem`
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Vendor key found.\033[m"
else
    echo -e "\033[31mERROR: Vendor key not found\033[m"
    exit 1
fi

PACKAGER_CER=`find ${INPUT_DIR}/ -name packager_crt.pem`
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Packager certificate found.\033[m"
else
    echo -e "\033[31mERROR: Packager certificate not found\033[m"
    exit 1
fi

PACKAGER_KEY=`find ${INPUT_DIR}/ -name packager_key.pem`
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Packager key found.\033[m"
else
    echo -e "\033[31mERROR: Packager key not found\033[m"
    exit 1
fi

if [[ "$FUNC_GRP" == "UpdatableApplicationFG" ]]; then
    # OTA without needing to restart machine
    echo "Claimed function group is set, OTA without Reset packaged"
    FUNC_GRP_ARG="${FUNC_GRP}"
else
    # OTA with need to restart the machine
    echo "Claimed function group is not set, OTA with Reset packaged"
    FUNC_GRP_ARG="None"
fi

# Copy the necessary applications to ARAGEN input directory
for file_path in ${DEV_PATH}/ota/input/aa/*; do
    # Get the base name of the file

    file=$(basename "$file_path")
    for app in ${APP_LIST[@]}; do
        if [[ "$file" == "$app" ]]; then
            echo "${file} found"
            cp -r "$file_path" "${DEV_PATH}/ota/input/swpkg/${DIR_NAME}"
        fi
    done
done    

PKG_DIR=${DEV_PATH}/ota/input/swpkg/${DIR_NAME}/
echo "PKG_DIR: ${PKG_DIR}"

# Command to generate the software package
echo -e "\033[33mOPERATION: Generating software package\033[m"
python3 $ARAGEN_EXEC -o $OUTPUT_SWPKG -v -g "SWPKG" -tpl_swpkg $TPL_SWPKG \
                                                    -tpl_swcl $TPL_SWCL \
                                                    -vendor_crt $VENDOR_CER \
                                                    -vendor_key $VENDOR_KEY \
                                                    -packager_crt $PACKAGER_CER \
                                                    -packager_key $PACKAGER_KEY \
                                                    -pkg_ver $PKG_VER \
                                                    -pkg_action $PKG_ACTION \
                                                    -fg $FUNC_GRP_ARG \
                                                     $PKG_DIR

# Delete the existing unzipped files from the PWD and duplicate copy in ota/input
rm -rf ${PKG_DIR}
rm -rf ./${DIR_NAME}*

# Checkpoint: SWPKG Generation
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Software package generated.\033[m"
    BUILD_END=$(date +"%Y-%m-%d %H:%M:%S")
    echo -e "\033[33mBUILD START: $BUILD_START\033[m"
    echo -e "\033[33mBUILD END: $BUILD_END\033[m"
    exit 0
else
    echo -e "\033[31mERROR: Software package generation failed.\033[m"
    show_help
    exit 1
fi