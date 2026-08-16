AP_ROOT=/sysroot
script_dir=$(dirname $(readlink -f $0))


if [ "$1" = "-ma1" ]
then
	docker exec -it ma1 /bin/bash -c "source ${AP_ROOT}/set-ap-env.sh; \
		                         ${AP_ROOT}/sbin/smtool setstate Shutdown"
elif [ "$1" = "-rcar" ]
then 
	source ${AP_ROOT}/set-ap-env.sh
	${AP_ROOT}/sbin/smtool setstate Shutdown
fi

echo -e "\033[35m### $(basename $0) finished ###\033[m"

exit
