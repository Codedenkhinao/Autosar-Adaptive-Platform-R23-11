#!/bin/bash

if [ "$1" = "-ma1" ] || [ "$1" = "-all" ]
then
	docker stop ma1
fi

if [ "$1" = "-ma2" ] || [ "$1" = "-all" ]
then
	docker stop ma2
fi

echo -e "\033[35m### $(basename $0) finished ###\033[m"
exit
