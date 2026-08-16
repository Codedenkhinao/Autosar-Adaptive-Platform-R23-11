#!/bin/bash

# Takes the input at ota/input/ and creates vpkg in ota/output/vpkg

BUILD_START=$(date +"%Y-%m-%d %H:%M:%S")
script_dir=$(dirname $(dirname $(readlink -f $0)))

show_help(){
    echo "============================================================================================================"
    echo "NAME: aragen_vpkg.sh"
    echo "============================================================================================================"
    echo "DESCRIPTION: Creates the manifest for software cluster and software package and packages them to a zip file."
    echo "============================================================================================================"
    echo "REQUIRED ARGUMENTS:"
    echo "   Application Name              [OPTIONS: hello_app]"
    echo "============================================================================================================"
    echo "USAGE SAMPLE:"
    echo "   aragen_vpkg.sh hello_app"
    echo "   aragen_vpkg.sh -h <Shows help message>"
    echo "============================================================================================================"
    return 0
}
# Declare the paths that will be used in the script
DEV_PATH=$(dirname $script_dir)
ARAGEN_DIR="${DEV_PATH}/ara-api/apd/ara-gen/"
ARAGEN_EXEC="${ARAGEN_DIR}/aragen"

# SWPKG directory
SWPKG_PATH="${DEV_PATH}/ota/output/swpkg"

# Input directory
INPUT_DIR="${DEV_PATH}/ota/input/vpkg/"
OUTUT_VPKG="${DEV_PATH}/ota/output/vpkg/"

# Check if the directory exists
if [ -d "$OUTUT_VPKG" ]; then
    # If it exists, delete it
    rm -rf "$OUTUT_VPKG"
fi

# Create the directory again
mkdir -p "$OUTUT_VPKG"

SWPKG_LIST=()
for i in $*; do
    SWPKG_LIST+=($i)
done
echo "Software Packages: ${SWPKG_LIST[@]}"

OEMSUBCA_CER=`find ${INPUT_DIR}/ -name oemsubca_crt.pem`
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: OEM Certificate found.\033[m"
else
    echo -e "\033[31mERROR: OEM Certificate not found\033[m"
    exit 1
fi

INTEGRATOR_CER=`find ${INPUT_DIR}/ -name integrator_crt.pem`
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Integrator Certificate found.\033[m"
else
    echo -e "\033[31mERROR: Integrator Certificate not found\033[m"
    exit 1
fi

INTEGRATOR_PRI=`find ${INPUT_DIR}/ -name integrator_key.pem`
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Private key found.\033[m"
else
    echo -e "\033[31mERROR: Private key not found\033[m"
    exit 1
fi

INPUT_DIR_ARA=${DEV_PATH}/ota/input/vpkg/packages
# Make the directory that will hold the packages
if [ ! -d ${INPUT_DIR_ARA} ]; then
    mkdir ${INPUT_DIR_ARA}
else
    rm -rf ${INPUT_DIR_ARA}/*
fi
    
# Find listed software packages from ouput and copy to directory used for creating VPKG
for swpkg in ${SWPKG_LIST[@]}; do
    echo $swpkg
    PACKAGE=`find $SWPKG_PATH/ -name "${swpkg}*"`
    echo ${PACKAGE}
    cp $PACKAGE ${INPUT_DIR_ARA}
done

# Checkpoint: Input SWPKG search and copy
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: SWPKG found.\033[m"
else
    echo -e "\033[31mERROR: SWPKG not found\033[m"
    show_help
    exit 1
fi

ARXML_INPUT=`find ${INPUT_DIR}/ -name *.arxml`
cp $ARXML_INPUT $INPUT_DIR_ARA

# Checkpoint: Input ARXML search and copy
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: ARXML found.\033[m"
else
    echo -e "\033[31mERROR: ARXML not found\033[m"
    show_help
    exit 1
fi

# Command to generate vehicle package
echo -e "\033[33mOPERATION: Generating vehicle package\033[m"
python3 $ARAGEN_EXEC -o $OUTUT_VPKG -v -g "VPKG" -oem_crt $OEMSUBCA_CER -integrator_crt $INTEGRATOR_CER -pk $INTEGRATOR_PRI  $INPUT_DIR_ARA

# Proper exit messages
if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Vehicle package generated.\033[m"
    BUILD_END=$(date +"%Y-%m-%d %H:%M:%S")
    echo -e "\033[33mBUILD START: $BUILD_START\033[m"
    echo -e "\033[33mBUILD END: $BUILD_END\033[m"
    exit 0
else
    echo -e "\033[31mERROR: Vehicle package generation failed.\033[m"
    show_help
    exit 1
fi
