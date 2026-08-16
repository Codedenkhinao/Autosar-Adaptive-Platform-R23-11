#!/bin/bash



if [ "$1" = "-ma1" ] || [ "$1" = "-allma" ]
then
	docker stop ma1
	echo "remove old sysroot folder"
	ssh root@192.168.1.10 "rm -rf /sysroot"
	echo "copy new sysroot"
	docker container exec -it sdk_arm /bin/bash -c "scp -r /home/ap_machine/build/ma1/sysroot/ root@192.168.1.10:/"
fi

if [ "$1" = "-ma2" ] || [ "$1" = "-allma" ]
then
	docker stop ma2
	echo "remove old sysroot folder"
	ssh root@192.168.1.20 "rm -rf /sysroot"
	echo "copy new sysroot"
	docker container exec -it sdk_arm /bin/bash -c "scp -r /home/ap_machine/build/ma2/sysroot/ root@192.168.1.20:/"
fi


echo -e "\033[35m### $(basename $0) finished ###\033[m"
exit
