#!/bin/bash
script_dir=$(dirname $(readlink -f $0))

show_help(){
	echo
	echo " -----------------------------------------------"
	echo "NAME"
	echo "		create_sdk_arm.sh"
	echo " -----------------------------------------------"

	exit 0
}

for i in $*; do
	case "$i" in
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

SDK_CONTAINER=$(docker container ls -a --filter='NAME=sdk_arm' | grep -cw sdk_arm)
if [ 0 -ne ${SDK_CONTAINER} ]; then
	read -p "The container \"sdk_arm\" already exists. Do you want to delete it before create new one? [y/n]: " yn
	case "$yn" in
		[Yy])
			docker stop sdk_arm
			docker rm sdk_arm
			;;
		*)
			echo -e "\033[35m ### create_sdk_arm.sh User stop. ###\033[m"
			exit 0
			;;
	esac
fi

APDEMO_PATH=$(dirname $(dirname $script_dir))

echo "Create docker container sdk_arm"
docker create -it --name sdk_arm \
	-v $APDEMO_PATH/:/home/dev/ \
	--platform linux/arm64/v8 \
	--hostname sdk \
	--entrypoint /bin/bash \
	--network=someipdemos \
	--ip=192.168.1.31 \
	ubuntu_for_arm:latest
	
docker start sdk_arm
docker cp ../internal/setup_ssh.sh sdk_arm:/
docker exec sdk_arm /bin/bash -c "bash /setup_ssh.sh"
# docker container exec -it sdk_arm /bin/bash
