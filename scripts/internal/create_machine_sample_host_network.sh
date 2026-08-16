#!/bin/bash

if [ "$1" = "-ma1" ] || [ "$1" = "-allma" ]
then
	MA1_CONTAINER=$(docker container ls -a --filter='NAME=ma1' | grep -cw ma1)
	if [ 0 -ne ${MA1_CONTAINER} ]; then
		docker stop ma1
		docker rm ma1
	fi
	bash internal/create_customize_machine_host_network.sh --docker-network-name=someipdemos --network-mask=192.168.1.0/24 --docker-machine-name=ma1 --ip-address=192.168.1.10 --docker-image-name=ubuntu_for_apd_r23:latest
	ret=$?
fi

if [ "$1" = "-ma2" ] || [ "$1" = "-allma" ]
then
	MA2_CONTAINER=$(docker container ls -a --filter='NAME=ma2' | grep -cw ma2)
	if [ 0 -ne ${MA2_CONTAINER} ]; then
		docker stop ma2
		docker rm ma2
	fi
	bash internal/create_customize_machine_host_network.sh --docker-network-name=someipdemos --network-mask=192.168.1.0/24 --docker-machine-name=ma2 --ip-address=192.168.1.20 --docker-image-name=ubuntu_for_apd_r23:latest
	ret=$?
fi

if [ 0 -eq ${ret} ]; then
	echo -e "\033[35m ### $(basename $0) finished. ###\033[m"
else
	echo -e "\033[35m ### $(basename $0) finished with error(ret=${ret}). ###\033[m"
fi

exit 0
