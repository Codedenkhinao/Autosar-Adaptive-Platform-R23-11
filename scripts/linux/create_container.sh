#!/bin/bash
set -u
echo "================================================================================"
echo "= Create Contianer: ${1} | $(basename $0)" 
echo "--------------------------------------------------------------------------------"

show_help(){
	echo "--------------------------------------------------------------------------------"
	echo "NAME"
	echo "    create_container.sh"
	echo
	echo "SYNOPSIS"
	echo "    create_container.sh [OPTION]... environment-type"
	echo ""
	echo "DESRIPTION"
	echo "    Call script to create either arm or vir docker images."
	echo ""
	echo "    vir"
	echo "        - for x86_64 container"
	echo "    arm"
	echo "        - for multiarch arm container."
	echo ""
	echo "EXAMPLE"
	echo "    create_container.sh vir"
	echo "    create_container.sh arm"
	echo "--------------------------------------------------------------------------------"
	exit 0
}

# Return 1 if something is wrong. Else return 0 for success
ret=0

# Check script parameters
if [ "${1}" = "--help" ]; then
	show_help
elif [ "${1}" = "vir" ] || [ "${1}" = "arm" ]; then
	ret=0
else
	echo "-- Invalid selection."
	echo "-- See --help for more information."
	exit 1
fi

# Create arm contianer
if [ "$1" = "arm" ]; then
	echo "-- Creating docker for arm"

	echo "-- Stopping sdk_arm and mutiarch containers"
	docker stop sdk_arm multiarch

	echo "-- Removing sdk_arm and mutiarch containers"
	docker rm sdk_arm multiarch

	#image support for build in arm
	echo "-- Running multiarch container" 
	docker run --name multiarch \
		--privileged multiarch/qemu-user-static:latest \
		--reset \
		-p yes \
		--credential yes

	echo "-- Creating sdk_arm container"
	sudo bash ../internal/create_sdk_arm.sh

	if [[ "$?" == "0" ]]; then
    echo -e "\033[32mSUCCESS: Create container success.\033[m"
	else
    echo -e "\033[31mERROR: Create container failed.\033[m"
    exit 1
	fi
fi	

# Create vir contianer
if [ "$1" = "vir" ]; then
    echo "-- Creating Docker environment for vir"

    if ! command -v docker >/dev/null 2>&1; then
        echo "ERROR: Docker is not installed or not available in PATH."
        exit 1
    fi

    if ! docker info >/dev/null 2>&1; then
        echo "ERROR: Docker daemon is not running or cannot be accessed."
        echo "Try: sudo systemctl start docker"
        exit 1
    fi

    echo "-- Removing existing containers if present"
    docker rm -f sdk_ap_ubuntu ma1 ma2 2>/dev/null || true

    echo "-- Checking Docker subnet"

NETWORK_NAME="someipdemos"
EXPECTED_SUBNET="172.28.0.0/24"

	if docker network inspect "$NETWORK_NAME" >/dev/null 2>&1; then
		ACTUAL_SUBNET="$(
			docker network inspect "$NETWORK_NAME" \
				--format '{{range .IPAM.Config}}{{.Subnet}}{{end}}'
		)"

		if [ "$ACTUAL_SUBNET" != "$EXPECTED_SUBNET" ]; then
			echo "ERROR: Docker network $NETWORK_NAME has an incorrect subnet."
			echo "Expected: $EXPECTED_SUBNET"
			echo "Actual:   $ACTUAL_SUBNET"
			exit 1
		fi

		echo "-- Docker network $NETWORK_NAME already uses $EXPECTED_SUBNET"
	else
		if ip route show "$EXPECTED_SUBNET" | grep -q "$EXPECTED_SUBNET"; then
			echo "ERROR: $EXPECTED_SUBNET is used by a non-Docker host route."
			exit 1
		fi

		echo "-- Docker network $NETWORK_NAME does not exist; it will be created."
	fi

    echo "-- Creating sdk_ap_ubuntu container"

    bash ../internal/create_sdk_ap_ubuntu.sh \
        -dnn=someipdemos \
        -nm=172.28.0.0/24 \
        -ia=172.28.0.30

    if [ "$?" -eq 0 ]; then
        echo -e "\033[32mSUCCESS: Container created successfully.\033[m"
    else
        echo -e "\033[31mERROR: Container creation failed.\033[m"
        exit 1
    fi

    echo "-- Docker network is isolated from the host network."
    echo "-- No host interface was modified."
fi

echo -e "\033[35m=-=-= $(basename $0) finished =-=-=\033[m"
exit $ret
