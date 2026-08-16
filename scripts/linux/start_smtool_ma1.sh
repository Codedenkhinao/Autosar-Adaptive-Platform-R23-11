AP_ROOT=/sysroot
script_dir=$(dirname $(readlink -f $0))

docker exec -it ma1 /bin/bash -c "source ${AP_ROOT}/set-ap-env.sh; \
                                 ${AP_ROOT}/sbin/smtool $1"

echo -e "\033[35m### $(basename $0) finished ###\033[m"

exit
