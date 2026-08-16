#!/bin/bash

if [ "$1" = "-ma1" ] || [ "$1" = "-ma2" ] || [ "$1" = "-all" ]
then
	bash internal/create_machine_sample_host_network.sh $1
fi

# Remove tmp folder
rm -rf tmp

if [ "$1" = "-ma1" ] || [ "$1" = "-all" ]
then
	mkdir -p tmp/ma1
	docker cp sdk_ap_ubuntu:/home/ap_machine/build/ma1/sysroot/ tmp/ma1/
	docker cp tmp/ma1/sysroot ma1:/
fi

if [ "$1" = "-ma2" ] || [ "$1" = "-all" ]
then
	mkdir -p tmp/ma2
	docker cp sdk_ap_ubuntu:/home/ap_machine/build/ma2/sysroot/ tmp/ma2/
	docker cp tmp/ma2/sysroot ma2:/
fi

# Remove tmp folder
rm -rf tmp

echo -e "\033[35m### $(basename $0) finished ###\033[m"
exit
