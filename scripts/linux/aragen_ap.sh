#!/bin/bash
BUILD_START=$(date +"%Y-%m-%d %H:%M:%S")
script_dir=$(dirname $(readlink -f $0))

show_help() {
    echo "============================================================================================================"
    echo "NAME: aragen_ap.sh"
    echo "============================================================================================================"
    echo "SYNOPSIS"
    echo "		aragen_ap.sh [OPTION]... -<aragen machine>"
    echo "DESCRIPTION"
    echo "		Generate AP with various options described as below:"
    echo "		aragen machine"
    echo "		order 1   options: name                                              contents"
    echo "		                   ma1                                                    ma1"
    echo "		                   ma2                                                    ma2"
    echo "		                   allma                                         all machines"
    echo "		                   (default)                                     all machines"
    echo "============================================================================================================"
    echo "EXAMPLE"
    echo "		aragen_ap.sh                                     #all machines"
    echo "		aragen_ap.sh -ma1                                #ma1"
    echo "		aragen_ap.sh -ma2                                #ma2"
    echo "		aragen_ap.sh -h                                  #show help"
    echo "============================================================================================================"
    return 0
}

# Define the allowed values in an array
MAS=("-ma1" "-ma2" "-allma")

# Check if there is at least one argument provided || If no argument was provided default value is set
if [ $# -lt 1 ]; then
    MACHINE="allma"
fi

# Sets the directory for aragen executable and the arxmls to be used by aragen
APDEMO_PATH=$(dirname $script_dir)/..
ARAGEN_DIR="${APDEMO_PATH}/ara-api/apd/ara-gen/"
ARAGEN_EXEC="${ARAGEN_DIR}/aragen"
ARXML_DIR="${APDEMO_PATH}/arxmls/model"
CMN_ARXMLS=`find ${ARXML_DIR}/cmn -name *.arxml`
INTERFACE_ARXMLS=`find ${ARXML_DIR}/interfaces -name *.arxml`
MA1_ARXMLS=`find ${ARXML_DIR}/ma1 -name *.arxml`
MA2_ARXMLS=`find ${ARXML_DIR}/ma2 -name *.arxml`
ARXML_SRCS="$CMN_ARXMLS $INTERFACE_ARXMLS"

# Check if optional_arg is in the MAS arrays || Check if the machine indicated is allowed to be selected
for i in $*; do
    if [[ " -h " == *" $i "* ]]; then
        show_help
    elif [[ " ${MAS[*]} " == *" $i "* ]]; then
        MACHINE=${i#-}
    else
        echo "unknown option '$i'"
        show_help
    fi
done

echo $MACHINE


# Generate AP from CMakeList of each machine 

MACHINE_LIST=($MACHINE)
if [[ $MACHINE == "allma" ]] ; then 
    MACHINE_LIST=("ma1" "ma2")
fi

for machine in ${MACHINE_LIST[*]} ; do

        ARXML_SRCS=()
        if [[ $machine == "ma1" ]]; then
            ARXML_SRCS="$CMN_ARXMLS $INTERFACE_ARXMLS $MA1_ARXMLS"
        elif [[ $machine == "ma2" ]]; then
            ARXML_SRCS="$CMN_ARXMLS $INTERFACE_ARXMLS $MA2_ARXMLS"
        fi
        # Deleting old json and h and cpp files generated
        # echo "**************Delete old ${machine} ARXML**************"
        # echo "Deleting Package Manager and Vehicle Package Manager"

        # # Finds and deletes at least 2 subfolders below the indicated path 
        # find $APDEMO_PATH/generated/$machine -mindepth 2 -delete

        # Generates ALL (code and configuration or cpp, h, and json files for each process)
        echo "**************Generate ${machine} ARXML**************"

        echo "Generating Package Manager"
        python3 $ARAGEN_EXEC -o $APDEMO_PATH/generated/$machine/package_manager -v -p=/maaz/Machines/$machine/Processes/package_manager -g=ALL,RECURSIVE -m=$machine -d $ARXML_SRCS
        
        if [[ $machine == "ma1" ]]; then
            echo "Generating Vehicle Package Manager"
            python3 $ARAGEN_EXEC -o $APDEMO_PATH/generated/$machine/vehicle_package_manager -v -p=/maaz/Machines/$machine/Processes/vehicle_package_manager -g=ALL,RECURSIVE -m=$machine -d $ARXML_SRCS

            echo "Generating PHM"
            python3 $ARAGEN_EXEC -o $APDEMO_PATH/generated/$machine/ara_phm_daemon -v -p=/maaz/Machines/$machine/Processes/ara_phm_daemon -g=ALL,RECURSIVE -m=$machine -d $ARXML_SRCS
        fi

        echo "Generating Time Sync Daemon"
        python3 $ARAGEN_EXEC -o $APDEMO_PATH/generated/$machine/ara_tsync_daemon -v -p=/maaz/Machines/$machine/Processes/ara_tsync_daemon -g=ALL,RECURSIVE -m=$machine -d $ARXML_SRCS

        echo "Generating State Manager"
        python3 $ARAGEN_EXEC -o $APDEMO_PATH/generated/$machine/state_manager -v -p=/maaz/Machines/$machine/Processes/state_manager -g=ALL,RECURSIVE -m=$machine -d $ARXML_SRCS

        echo "Generating SMTool"
        python3 $ARAGEN_EXEC -o $APDEMO_PATH/generated/$machine/smtool -v -p=/maaz/Machines/$machine/Processes/smtool -g=ALL,RECURSIVE -m=$machine -d $ARXML_SRCS

        echo "Generating routingmanagerd"
        python3 $ARAGEN_EXEC -o $APDEMO_PATH/generated/$machine/routingmanagerd -v -p=/maaz/Machines/$machine/Processes/routingmanagerd -g=ALL,RECURSIVE -m=$machine -d $ARXML_SRCS
done

BUILD_END=$(date +"%Y-%m-%d %H:%M:%S")
echo "================================================================================"
echo "Build start: ${BUILD_START}"
echo "Build end:   ${BUILD_END}"

echo -e "\033[35m### $(basename $0) finished ###\033[m"
exit 0
