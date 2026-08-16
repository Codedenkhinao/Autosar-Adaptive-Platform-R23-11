#!/bin/bash

show_help() {
    echo " -----------------------------------------------"
    echo "NAME"
    echo "		genpkg_swcl.sh"
    echo "SYNOPSIS"
    echo "		genpkg_swcl.sh [OPTION]... <build environment> -<build machine> -<target application> -<build type>"
    echo "DESCRIPTION"
    echo "		Generate Package for SWCL with various options described as below:"
    echo "		order 1   -package name                                              contents"
    echo "		                   -pn=<name>                                    package name"
    echo "		order 2   -SWCL folder path                                          contents"
    echo "		                   -sp=<path>                              Path to SWCL build"
    echo "		                                           <Required> with -at=Install/Update"
    echo "		                                               <Not Required> with -at=Remove"
    echo "		order 3   -SWCL name                                                 contents"
    echo "		                   -sn=<name>                                       SWCL name"
    echo "		order *   -version new                                               contents"
    echo "		                   -v=<version>                                   New version"
    echo "		                   (default)                                            0.1.0"
    echo "		          -version previous                                          contents"
    echo "		                   -pv=<version>                            Prevision version"
    echo "		                   (default)                                            0.0.0"
    echo "		          -action type                                               contents"
    echo "		                   -at=<action type>                Install / Update / Remove"
    echo "		                   (default)                                          Install"
    echo "		          -function group claimed                                    contents"
    echo "		                   -fg=<FG name>                    AP Claimed Function Group"
    echo "		                   (default)                           UpdatableApplicationFG"
    echo "		          -ucm sub id                                                contents"
    echo "		                   -uid=<ucm sub id>                       UCM Sub Identifier"
    echo "		                   (default)                                           ma1UCM"    
    echo "EXAMPLE"
    echo "      # Generate package for install on ma1 virtual"
    echo "		    genpkg_swcl.sh -pn=sample_package_vir -sp=/home/guest/MAAZ_AP/swcl/ma1/swcl_vir -sn=SWCL_TEST_VIR"
    echo "      # Generate package for Update on ma1 virtual version 0.2.0 and pre-version 0.1.0"
    echo "          genpkg_swcl.sh -pn=sample_package_vir -sp=/home/guest/MAAZ_AP/swcl/ma1/swcl_vir -sn=SWCL_TEST_VIR -at=Update -v=0.2.0 -pv=0.1.0"
    echo "      # Generate package for Remove on ma1 virtual version 0.2.0 and pre-version 0.1.0"
    echo "          genpkg_swcl.sh -pn=sample_package_vir -at=Remove -sn=SWCL_TEST_VIR -v=0.2.0 -pv=0.2.0"
    echo "		# Generate package for install on ma1 arm"
    echo "		    genpkg_swcl.sh -pn=sample_package_arm -sp=/home/guest/MAAZ_AP/swcl/ma1/swcl_arm -sn=SWCL_TEST_ARM"
    echo " -----------------------------------------------"
    exit 0
}


if [ -d "${PWD%/*/*}/BackEndUI" ]; then
    BACKENDUI_PATH="${PWD%/*/*}/BackEndUI"
else
    echo "not found ${PWD%/*/*}/BackendUI path" 
    exit 0
fi

ACTION_TYPES=("Install" "Update" "Remove")

# Set default values for optional arguments if not provided
VERSION="0.1.0"
PRE_VERSION="0.0.0"
ACTION_TYPE="Install"
FUNCTION_GROUP="UpdatableApplicationFG"
ACTION_TYPE="Install"
UCM_ID="ma1UCM"

# parse options
for i in $*; do
    case "$i" in
        -pn=* | --package-name=*)
            PACKAGE_NAME=${i#-*=}
            ;;
        -sp=* | --swcl-path=*)
            SWCL_PATH=${i#-*=}
            ;;
        -sn=* | --swcl-name=*)
            SWCL_NAME=${i#-*=}
            ;;
        -v=* | --version=*)
            VERSION=${i#-*=}
            ;;
        -pv=* | --pre-version=*)
            PRE_VERSION=${i#-*=}
            ;;
        -at=* | --action-type=*)
            ACTION_TYPE=${i#-*=}
            ;;
        -fg=* | --function-group=*)
            FUNCTION_GROUP=${i#-*=}
            ;;
        -uid=* | --ucmsub-id=*)
            UCM_ID=${i#-*=}
            ;;
        -h | --help)
            show_help
            ;;
        *)
            echo "unknown option '$i'"
            show_help
            usage 1
            ;;
    esac
done

# check valib parse options
if [ -z "$PACKAGE_NAME" ]; then
    echo "the following arguments are required: -pn/--package-name"
    exit 0
fi

if [ -z "$ACTION_TYPE" ]; then
    echo "the following arguments are required: -at/--action-type=*"
    exit 0
elif [[ ! " ${ACTION_TYPES[*]} " == *" $ACTION_TYPE "* ]]; then
    echo "Please type --action-type is Install or Remove or Update" 
    exit 0
fi

if [ $ACTION_TYPE = "Remove" ]; then
    SWCL_PATH=""
elif [ -z "$SWCL_PATH" ]; then
    echo "the following arguments are required: -sp/--swcl-path"
    exit 0 
elif [ ! -d "$SWCL_PATH" ] ; then
    echo "$SWCL_PATH"
    echo "Link in --swcl-path doesn't exit"
    exit 0
fi

if [ -z "$SWCL_NAME" ]; then
    echo "the following arguments are required: -sn/--swcl-name"
    exit 0
fi

if [ -z "$VERSION" ]; then
    echo "the following arguments are required: -v/--version"
    exit 0
fi

if [ -z "$PRE_VERSION" ]; then
    echo "the following arguments are required: -pv/--pre-version"
    exit 0
fi

if [ -z "$UCM_ID" ]; then
    echo "the following arguments are required: -uid/--ucmsub-id"
    exit 0
fi

echo "PACKAGE_NAME=$PACKAGE_NAME"
echo "SWCL_PATH=$SWCL_PATH"
echo "SWCL_NAME=$SWCL_NAME"
echo "VERSION=$VERSION"
echo "PRE_VERSION=$PRE_VERSION"
echo "ACTION_TYPE=$ACTION_TYPE"
echo "FUNCTION_GROUP=$FUNCTION_GROUP"
echo "UCM_ID=$UCM_ID"


cd $BACKENDUI_PATH
python3 -c "import gen_pkg_ap; \
            gen_pkg_ap.generate_package_ap('$PACKAGE_NAME','$SWCL_PATH','$VERSION','$PRE_VERSION','$ACTION_TYPE','$FUNCTION_GROUP','$UCM_ID','$SWCL_NAME','true','true','true')"


echo -e "\033[35m### $(basename $0) finished ###\033[m"
exit

