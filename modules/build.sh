#!/bin/bash
# Build the Wi-Fi and Bluetooth drivers for a kernel that is already built:
#   KOUT=<kernel output folder> [OUT=<where the stripped .ko go>] modules/build.sh      needs the arm64 and arm32 cross compilers in PATH
set -e; H=$(cd "$(dirname "$0")" && pwd); K=$H/../linux-rockhopper; OUT=${OUT:-$PWD}; [ -f "$KOUT/Module.symvers" ] || { sed -n 2,3p "$0"; exit 1; }
KOUT=$(cd "$KOUT" && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; cp -r "$H/btmtk_usb" "$H/wlan_mt7668" "$W/"; X=${CROSS_COMPILE:-aarch64-linux-gnu-}
mk() { make $(tr '\n' ' ' < "$H/../configs/linux-rockhopper/make.args") -C "$K" O="$KOUT" ARCH=arm64 CROSS_COMPILE=$X CROSS_COMPILE_ARM32=${CROSS_COMPILE_ARM32:-arm-linux-gnueabi-} -j${J:-4} "$@" modules > "$W/log" 2>&1 || { tail -20 "$W/log"; exit 1; }; }
mk M="$W/btmtk_usb"
mk M="$W/wlan_mt7668" PWD="$W/wlan_mt7668" CONFIG_MTK_WIFI_ONLY=m CONFIG_MTK_COMBO_WIFI=m CONFIG_MTK_COMBO_WIFI_HIF=usb WLAN_CHIP_ID=MT7668 MODULE_NAME=wlan_mt7668_usb
for m in btmtk_usb/btmtk_usb wlan_mt7668/wlan_mt7668_usb; do ${X}strip --strip-debug "$W/$m.ko" -o "$OUT/${m##*/}.ko"; echo "$OUT/${m##*/}.ko"; done
