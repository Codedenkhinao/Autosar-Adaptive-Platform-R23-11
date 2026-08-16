#!/bin/bash
script_dir=$(dirname $(readlink -f $0))

show_help(){
	echo
	echo " -----------------------------------------------"
	echo "NAME"
	echo "		create_sdk_ap_ubuntu.sh"
	echo
	echo "SYNOPSIS"
	echo "		create_sdk_ap_ubuntu.sh [OPTION]... --docker-network-name=<name> --network-mask=<network> --ip-address=<IP>"
	echo
	echo "DESRIPTION"
	echo "		Create a machine and a new network of docker if necessary."
	echo
	echo "		--docker-network-name, -dnn"
	echo "			docker network name."
	echo
	echo "		--network-mask, -nm"
	echo "			network."
	echo
	echo "		--ip-address, -ia"
	echo "			adaptive application MACHINE IP Address."
	echo
	echo "EXAMPLE"
	echo "		create_sdk_ap_ubuntu.sh -dnn=someipdemos -nm=192.168.1.0/24 -ia=192.168.1.11"
	echo
	echo " -----------------------------------------------"

	exit 0
}

for i in $*; do
	case "$i" in
		-dnn=* | --docker-network-name=*)
			DOCKER_NETWORK_NAME=${i#-*=}
			;;
		-nm=* | --network-mask=*)
			SUBNET=${i#-*=}
			;;
		-ia=* | --ip-address=*)
			CONTAINER_IP=${i#-*=}
			;;
		-h | --help)
			show_help
			exit 0
			;;
		*)
			echo "unknown option '$i'"
			show_help
			exit 1
			;;
	esac
done

SDK_CONTAINER=$(docker container ls -a --filter='NAME=sdk_ap_ubuntu' | grep -cw sdk_ap_ubuntu)
if [ 0 -ne ${SDK_CONTAINER} ]; then
	read -p "The container \"sdk_ap_ubuntu\" already exists. Do you want to delete it before create new one? [y/n]: " yn
	case "$yn" in
		[Yy])
			docker stop sdk_ap_ubuntu
			docker rm sdk_ap_ubuntu
			;;
		*)
			echo -e "\033[35m ### create_sdk_ap_ubuntu.sh User stop. ###\033[m"
			exit 0
			;;
	esac
fi

if [ ! -z ${CONTAINER_IP} ]; then
	docker network inspect ${DOCKER_NETWORK_NAME} &> /dev/null
	ret=$?
	if [ 0 -ne ${ret} ]; then
		echo "Create docker network. name=${DOCKER_NETWORK_NAME}, subnet=${SUBNET}"
		docker network create -o "com.docker.network.bridge.name=br_ap_nw" --subnet=${SUBNET} ${DOCKER_NETWORK_NAME}
	fi
fi

APDEMO_PATH=$(dirname $(dirname $script_dir))

if [ ! -z ${CONTAINER_IP} ]; then
	NETWORK_OPT=" --network=${DOCKER_NETWORK_NAME} --ip=${CONTAINER_IP}"
fi
echo "Create docker container sdk_ap_ubuntu"
docker create -it --name sdk_ap_ubuntu \
	-v $APDEMO_PATH/:/home/dev/ \
	--hostname sdk \
	--entrypoint /bin/bash \
	${NETWORK_OPT} \
	ubuntu_for_apd_r23:latest
	
docker start sdk_ap_ubuntu
docker cp ../internal/setup_ssh.sh sdk_ap_ubuntu:/
docker exec sdk_ap_ubuntu /bin/bash -c "bash /setup_ssh.sh"
if [ "$?" -gt "0" ]; then exit 1; fi

echo -e "\033[35m=-=-= $(basename $0) finished =-=-=\033[m"
exit 0
