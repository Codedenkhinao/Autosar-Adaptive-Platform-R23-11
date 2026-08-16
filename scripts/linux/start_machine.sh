AP_ROOT=/sysroot
script_dir=$(dirname $(readlink -f $0))

prepare_filesystem() {
	PROC=${AP_ROOT}/proc
	if [ -d "${PROC}" ]
	then
		umount -l ${PROC}
    fi

	SYS=${AP_ROOT}/sys
	if [ -d "${SYS}" ]
	then
		umount -l ${SYS}
	fi
}

if [[ "$1" = "-ma1" ]]
then
	docker stop ma1
	docker start ma1
	docker exec -it ma1 /bin/bash -c "route add -nv 224.0.0.1 dev eth0; \
									source ${AP_ROOT}/set-ap-env.sh; \
									${AP_ROOT}/sbin/execution-manager ARA_ROOT=${AP_ROOT}/"
fi

if [[ "$1" = "-ma2" ]]
then
	docker stop ma2
	docker start ma2
	docker exec -it ma2 /bin/bash -c "route add -nv 224.0.0.1 dev eth0; \
									source ${AP_ROOT}/set-ap-env.sh; \
									${AP_ROOT}/sbin/execution-manager ARA_ROOT=${AP_ROOT}/"
fi

echo -e "\033[35m### $(basename $0) finished ###\033[m"

exit
