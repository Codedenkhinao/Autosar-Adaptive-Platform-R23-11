#!/bin/bash

cd /sysroot
rm -rf *

cd /var/redirected
rm -rf *

cd /tmp
rm -rf *

cd /opt
rm -rf *


echo "\033[35m### $(basename $0) finished ###\033[m"
exit
