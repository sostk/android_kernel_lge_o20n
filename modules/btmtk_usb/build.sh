#!/bin/sh
#
# Build script for the MediaTek btmtk_usb Bluetooth USB driver (MT7663/MT7668)
# as shipped on LG webOS 6.0 TVs (o20n, kernel 4.4.84, arm64).
#
# Usage:
#   ./build.sh -k <kernel dir> [-s <SDK dir>]
#   ./build.sh clean -k <kernel dir> [-s <SDK dir>]
#
#   -k  Prepared kernel build directory (contains .config and Module.symvers),
#       e.g. linux-rockhopper_build_o20 from the webOS 6.0 open source package.
#   -s  Install directory of the webOS 6.0 toolchain
#       (starfish-sdk-x86_64-ca9v1-toolchain-5.0.0-20191125.sh).
#       Default: /opt/starfish-sdk-x86_64/5.0.0-20191125
#
# Output: ./btmtk_usb.ko

set -e

SRC_DIR=$(cd "$(dirname "$0")" && pwd)
SDK_DIR=${SDK_DIR:-/opt/starfish-sdk-x86_64/5.0.0-20191125}
KERNEL_DIR=${KERNEL_DIR:-}
TARGET=modules

usage() {
    sed -n '2,17p' "$0" | sed 's/^# \{0,1\}//'
    exit 1
}

if [ "$1" = "clean" ]; then
    TARGET=clean
    shift
fi

while getopts "k:s:h" opt; do
    case $opt in
        k) KERNEL_DIR=$OPTARG ;;
        s) SDK_DIR=$OPTARG ;;
        *) usage ;;
    esac
done

[ -n "$KERNEL_DIR" ] || { echo "ERROR: kernel directory is not given (-k)"; usage; }
[ -f "$KERNEL_DIR/Makefile" ] || { echo "ERROR: $KERNEL_DIR is not a kernel directory"; exit 1; }
[ -f "$KERNEL_DIR/.config" ] || {
    echo "ERROR: $KERNEL_DIR/.config not found."
    echo "       The kernel directory must be configured and prepared for external modules."
    exit 1
}

CROSS_COMPILE=${CROSS_COMPILE:-$SDK_DIR/sysroots/x86_64-starfishsdk-linux/usr/bin/aarch64-starfish-linux/aarch64-starfish-linux-}
[ -x "${CROSS_COMPILE}gcc" ] || {
    echo "ERROR: cross compiler ${CROSS_COMPILE}gcc not found."
    echo "       Install the webOS 6.0 toolchain and pass its directory with -s."
    exit 1
}

echo "Kernel dir    : $KERNEL_DIR"
echo "Cross compiler: ${CROSS_COMPILE}gcc ($("${CROSS_COMPILE}gcc" -dumpversion))"

make -C "$KERNEL_DIR" ARCH=arm64 CROSS_COMPILE="$CROSS_COMPILE" M="$SRC_DIR" $TARGET

if [ "$TARGET" = "modules" ]; then
    echo
    echo "Build done: $SRC_DIR/btmtk_usb.ko"
fi
