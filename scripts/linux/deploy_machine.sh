#!/bin/bash

set -u

SCRIPT_DIR="$(
    cd -- "$(dirname -- "${BASH_SOURCE[0]}")" >/dev/null 2>&1
    pwd
)"

APD_BUILD_PATH="${SCRIPT_DIR}/../build"
INTERNAL_SCRIPT_PATH="${SCRIPT_DIR}/../internal"
SDK_CONTAINER="sdk_ap_ubuntu"
RTU_DEPLOY_PATH="${SCRIPT_DIR}/../../../maaz_ap/aapf_fc/vir"

print_error()
{
    echo -e "\033[31mERROR: $*\033[0m" >&2
}

print_info()
{
    echo -e "\033[36m[INFO] $*\033[0m"
}

print_success()
{
    echo -e "\033[32m[SUCCESS] $*\033[0m"
}

show_help()
{
    echo "Usage:"
    echo "  bash $(basename "$0") -ma1"
    echo "  bash $(basename "$0") -ma2"
    echo "  bash $(basename "$0") -allma"
    echo "  bash $(basename "$0") -rtu -ma1"
    echo "  bash $(basename "$0") -rtu -ma2"
    echo "  bash $(basename "$0") -rtu -allma"
}

container_exists()
{
    local container_name="$1"

    docker container inspect \
        "$container_name" >/dev/null 2>&1
}

container_running()
{
    local container_name="$1"

    [ "$(
        docker container inspect \
            --format '{{.State.Running}}' \
            "$container_name" 2>/dev/null
    )" = "true" ]
}

ensure_container_running()
{
    local container_name="$1"

    if ! container_exists "$container_name"; then
        print_error "Container does not exist: $container_name"
        return 1
    fi

    if ! container_running "$container_name"; then
        print_info "Starting container: $container_name"

        if ! docker start "$container_name" >/dev/null; then
            print_error "Could not start container: $container_name"
            return 1
        fi
    fi

    return 0
}

prepare_host_sysroot()
{
    local machine_name="$1"
    local machine_build_path="${APD_BUILD_PATH}/${machine_name}"
    local host_sysroot="${machine_build_path}/sysroot"
    local sdk_sysroot="/home/ap_machine/build/${machine_name}/sysroot"
    local unreadable_path

    print_info "Preparing ${machine_name} sysroot"

    if ! ensure_container_running "$SDK_CONTAINER"; then
        return 1
    fi

    if ! docker exec "$SDK_CONTAINER" \
        test -d "$sdk_sysroot"; then

        print_error "Sysroot does not exist inside ${SDK_CONTAINER}:"
        print_error "${sdk_sysroot}"
        print_error "Run aragen/build scripts before deploying."
        return 1
    fi

    # Remove old host-side deployment output.
    if [ -e "$machine_build_path" ]; then
        print_info "Removing old build output: $machine_build_path"

        if ! rm -rf -- "$machine_build_path"; then
            print_error "Could not remove: $machine_build_path"
            print_error "Check its ownership and permissions."
            return 1
        fi
    fi

    if ! mkdir -p "$host_sysroot"; then
        print_error "Could not create: $host_sysroot"
        return 1
    fi

    print_info "Copying sysroot from ${SDK_CONTAINER}"

    if ! docker cp -q \
        "${SDK_CONTAINER}:${sdk_sysroot}/." \
        "${host_sysroot}/"; then

        print_error "Could not copy sysroot from ${SDK_CONTAINER}."
        return 1
    fi

    # docker cp must be able to read every source file when copying
    # the sysroot from the host into the machine container.
    #
    # Some installed programs, especially network_up, may originally
    # have mode 0111 (execute-only). Add read/write permission for the
    # owner while preserving existing execute bits.
    print_info "Normalizing sysroot permissions"

    if ! find "$host_sysroot" \
        -type d \
        -exec chmod u+rwx {} +; then

        print_error "Could not update sysroot directory permissions."
        return 1
    fi

    if ! find "$host_sysroot" \
        -type f \
        -exec chmod u+rw {} +; then

        print_error "Could not update sysroot file permissions."
        return 1
    fi

    unreadable_path="$(
        find "$host_sysroot" ! -readable -print -quit
    )"

    if [ -n "$unreadable_path" ]; then
        print_error "Unreadable sysroot path:"
        print_error "$unreadable_path"
        return 1
    fi

    if [ ! -f "${host_sysroot}/set-ap-env.sh" ]; then
        print_error "Missing file: ${host_sysroot}/set-ap-env.sh"
        return 1
    fi

    if [ ! -f "${host_sysroot}/sbin/execution-manager" ]; then
        print_error \
            "Missing file: ${host_sysroot}/sbin/execution-manager"
        return 1
    fi

    if [ ! -x "${host_sysroot}/sbin/execution-manager" ]; then
        print_error "execution-manager is not executable."
        return 1
    fi

    print_success "${machine_name} host sysroot is ready"

    return 0
}

deploy_machine_container()
{
    local machine_name="$1"
    local host_sysroot="${APD_BUILD_PATH}/${machine_name}/sysroot"

    if ! prepare_host_sysroot "$machine_name"; then
        return 1
    fi

    if ! ensure_container_running "$machine_name"; then
        return 1
    fi

    print_info "Clearing old /sysroot in ${machine_name}"

    if ! docker exec "$machine_name" \
        bash -c 'rm -rf /sysroot && mkdir -p /sysroot'; then

        print_error \
            "Could not prepare /sysroot inside ${machine_name}."
        return 1
    fi

    print_info \
        "Deploying sysroot to ${machine_name}:/sysroot"

    if ! docker cp -q \
        "${host_sysroot}/." \
        "${machine_name}:/sysroot/"; then

        print_error \
            "Could not deploy sysroot to ${machine_name}."
        return 1
    fi

    if ! docker exec "$machine_name" bash -c '
        test -f /sysroot/set-ap-env.sh &&
        test -x /sysroot/sbin/execution-manager
    '; then
        print_error \
            "Required runtime files are missing in ${machine_name}."
        return 1
    fi

    print_success \
        "Successfully deployed sysroot to ${machine_name}"

    return 0
}

deploy_rtu_machine()
{
    local machine_name="$1"
    local source_path="${APD_BUILD_PATH}/${machine_name}"
    local destination_path="${RTU_DEPLOY_PATH}/${machine_name}"

    if ! prepare_host_sysroot "$machine_name"; then
        return 1
    fi

    if ! mkdir -p "$RTU_DEPLOY_PATH"; then
        print_error "Could not create RTU path: $RTU_DEPLOY_PATH"
        return 1
    fi

    if [ -e "$destination_path" ]; then
        if ! rm -rf -- "$destination_path"; then
            print_error "Could not remove: $destination_path"
            return 1
        fi
    fi

    print_info "Deploying ${machine_name} to RTU directory"

    if ! cp -a "$source_path" "$destination_path"; then
        print_error \
            "Could not copy ${machine_name} to RTU directory."
        return 1
    fi

    print_success \
        "Successfully deployed ${machine_name} to RTU directory"

    return 0
}

create_machine_containers()
{
    local machine_option="$1"
    local create_script="${INTERNAL_SCRIPT_PATH}/create_machine_sample.sh"

    if [ ! -f "$create_script" ]; then
        print_error "Missing script: $create_script"
        return 1
    fi

    # Recreate only the machine selected for deployment.
    # Never remove sdk_ap_ubuntu here.
    case "$machine_option" in
        -ma1)
            print_info "Removing old ma1 container if present"
            docker rm -f ma1 >/dev/null 2>&1 || true
            ;;

        -ma2)
            print_info "Removing old ma2 container if present"
            docker rm -f ma2 >/dev/null 2>&1 || true
            ;;

        -allma)
            print_info "Removing old ma1 and ma2 containers if present"
            docker rm -f ma1 ma2 >/dev/null 2>&1 || true
            ;;

        *)
            print_error "Invalid machine option: $machine_option"
            return 1
            ;;
    esac

    print_info "Creating new machine container(s): $machine_option"

    if ! bash "$create_script" "$machine_option"; then
        print_error "Machine container creation failed."
        return 1
    fi

    return 0
}

main()
{
    local option="${1:-}"
    local rtu_option="${2:-}"

    if ! command -v docker >/dev/null 2>&1; then
        print_error "Docker command was not found."
        return 1
    fi

    if ! docker info >/dev/null 2>&1; then
        print_error \
            "Docker daemon is unavailable or user lacks permission."
        return 1
    fi

    case "$option" in
        -ma1)
            if ! create_machine_containers "-ma1"; then
                return 1
            fi

            deploy_machine_container "ma1"
            ;;

        -ma2)
            if ! create_machine_containers "-ma2"; then
                return 1
            fi

            deploy_machine_container "ma2"
            ;;

        -allma)
            if ! create_machine_containers "-allma"; then
                return 1
            fi

            if ! deploy_machine_container "ma1"; then
                return 1
            fi

            deploy_machine_container "ma2"
            ;;

        -rtu)
            case "$rtu_option" in
                -ma1)
                    deploy_rtu_machine "ma1"
                    ;;

                -ma2)
                    deploy_rtu_machine "ma2"
                    ;;

                -allma)
                    if ! deploy_rtu_machine "ma1"; then
                        return 1
                    fi

                    deploy_rtu_machine "ma2"
                    ;;

                *)
                    print_error \
                        "Invalid RTU machine option: ${rtu_option:-<empty>}"
                    show_help
                    return 1
                    ;;
            esac
            ;;

        -h|--help)
            show_help
            return 0
            ;;

        *)
            print_error "Invalid option: ${option:-<empty>}"
            show_help
            return 1
            ;;
    esac
}

if main "$@"; then
    echo -e \
        "\033[35m### $(basename "$0") finished successfully ###\033[0m"
    exit 0
else
    print_error "$(basename "$0") failed."
    exit 1
fi