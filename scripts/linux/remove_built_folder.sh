# find ${PWD%/*} -type d -name "build_*" -print -exec rm -rf {} +

script_dir=$(dirname $(readlink -f $0))
APDEMO_PATH=$(dirname $script_dir)/..


find ${APDEMO_PATH} -type d -name "build*" -print -exec rm -rf {} +
