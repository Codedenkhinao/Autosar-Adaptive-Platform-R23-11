export SDK_PATH=/sysroot

# Used by gcc before compilation to search directories containing static and shared libraries that need to be linked to your program
export LIBRARY_PATH=/usr/lib:/usr/local/lib:/usr/lib/x86_64-linux-gnu
# Need for searching directories containing shared libraries after it has been successfully compiled and linked 
export LD_LIBRARY_PATH=/usr/lib:/usr/local/lib:/usr/lib/x86_64-linux-gnu

# Add ara-api libs to ldconfig
echo "/sysroot/lib" >> /etc/ld.so.conf.d/ara_api.conf

ldconfig

echo "SDK_PATH        = $SDK_PATH"
echo "AP_ROOT         = $AP_ROOT"
echo "PATH            = $PATH"
echo "LIBRARY_PATH    = $LIBRARY_PATH"
echo "LD_LIBRARY_PATH = $LD_LIBRARY_PATH"