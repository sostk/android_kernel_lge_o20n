#!/bin/bash -ex

CPUS=$(grep -c '^processor' /proc/cpuinfo || true)
if test -z "$CPUS" -o "$CPUS" = 0; then
	CPUS=16
fi

# default values
JOBS=$CPUS
ARCH=arm64
if test $ARCH = arm64; then
	CROSS_COMPILE=aarch64-linux-gnu-
	CROSS_COMPILE_COMPAT=arm-linux-gnueabi-
else
	CROSS_COMPILE=arm-linux-gnueabi-
	CROSS_COMPILE_COMPAT=
fi
# kernel release of the distributed kernel, WEBOS_KERNEL_EXTRAVERSION = "-${WEBOS_SUBMISSION}"
EXTRAVERSION=-229.kcl4tv.6
DEFCONFIG=lg1k_defconfig
IMAGETYPES="Image.lz4"

function usage() {
	echo ""
	echo " build.sh [options ...]"
	echo "   options:"
	echo "     -j <jobs>                         : default $JOBS"
	echo "     -t <cross-compiler-prefix>        : default $CROSS_COMPILE"
	echo "     -T <32bit-cross-compiler-prefix>  : for compat vDSO, default $CROSS_COMPILE_COMPAT"
	echo ""
}

while getopts j:t:T:h name; do
	case $name in
	j) JOBS="$OPTARG" ;;
	t) CROSS_COMPILE="$OPTARG" ;;
	T) CROSS_COMPILE_COMPAT="$OPTARG" ;;
	*) usage; exit 1 ;;
	esac
done

TOP=$(pwd)
K=linux-rockhopper

# apply the patches which are applied to the distributed kernel
if test -f patches/linux-rockhopper/series; then
	for p in $(cat patches/linux-rockhopper/series); do
		if patch -d $K -p1 -R -s -f --dry-run < patches/linux-rockhopper/$p > /dev/null; then
			echo "$p: already applied"
		else
			patch -d $K -p1 < patches/linux-rockhopper/$p
		fi
	done
fi

# kdriver is built into the kernel (drivers/lg_kdriver)
rm -Rf $K/drivers/lg_kdriver
ln -sfn ../../kdriver $K/drivers/lg_kdriver

# webOS extension headers of v4l2, dvbv5, alsa, ... (linuxtv-ext-header)
if test -d linuxtv-ext-header/linux; then
	for h in linuxtv-ext-ver.h v4l2-ext dvbv5-ext alsa-ext voice-ext fb-ext; do
		if test -e linuxtv-ext-header/linux/$h -a ! -e $K/include/uapi/linux/$h; then
			ln -sfn ../../../../linuxtv-ext-header/linux/$h $K/include/uapi/linux/$h
		fi
	done
fi

ARGS=(-C $K)
ARGS+=(ARCH=$ARCH)
ARGS+=(CROSS_COMPILE=$CROSS_COMPILE)
if test $ARCH = arm64; then
	if test -n "$CROSS_COMPILE_COMPAT" && which ${CROSS_COMPILE_COMPAT}gcc > /dev/null; then
		ARGS+=(CROSS_COMPILE_ARM32=$CROSS_COMPILE_COMPAT)
	else
		ARGS+=(CROSS_COMPILE_ARM32=)
	fi
fi
ARGS+=(EXTRAVERSION=$EXTRAVERSION)
# the kdriver core/Makefile of webOS 2.0 fails without KERNEL_NAME
# (linux-rockhopper-<version> in the product build, only used as a directory name)
if test $ARCH = arm; then
	ARGS+=(KERNEL_NAME=linux-rockhopper)
fi
# make variables which are used to build the distributed kernel (PLATFORM_CHIP, KDRV_PLATFORM_CFG, ...)
if test -f configs/linux-rockhopper/make.args; then
	ARGS+=($(cat configs/linux-rockhopper/make.args))
fi
if test -n "$JOBS"; then
	ARGS+=(-j $JOBS)
fi

# kernel configuration: the defconfig with the options which the kernel recipe sets
# (configs/linux-rockhopper/defconfig.set) and the config fragments merged
cp $K/arch/$ARCH/configs/$DEFCONFIG $K/arch/$ARCH/configs/$DEFCONFIG.release
if test -f configs/linux-rockhopper/defconfig.set; then
	for c in $(cat configs/linux-rockhopper/defconfig.set); do
		sed -i "s/^# ${c%%=*} is not set/$c/" $K/arch/$ARCH/configs/$DEFCONFIG.release
	done
fi
rm -f $K/.config
if ls configs/linux-rockhopper/*.cfg > /dev/null 2>&1; then
	(cd $K && ./scripts/kconfig/merge_config.sh -m -r arch/$ARCH/configs/$DEFCONFIG.release $TOP/configs/linux-rockhopper/*.cfg)
else
	cp $K/arch/$ARCH/configs/$DEFCONFIG.release $K/.config
fi
make "${ARGS[@]}" olddefconfig

# webOS build tools which the kernel image types need:
# Image.lz4 (arm64) and zImage of CONFIG_KERNEL_LG_LZ4 (arm) are compressed by lz4pack,
# zImage of CONFIG_KERNEL_LG_LZO by lzopack, and uImage is made by mkimage from zImage
function image_tools() {
	case $1 in
	Image.lz4) echo lz4pack ;;
	zImage|uImage)
		if grep -q '^CONFIG_KERNEL_LG_LZ4=y' $K/.config; then echo lz4pack; fi
		if grep -q '^CONFIG_KERNEL_LG_LZO=y' $K/.config; then echo lzopack; fi
		if test $1 = uImage; then echo mkimage; fi
		;;
	esac
	return 0
}

make "${ARGS[@]}" Image
for t in $IMAGETYPES; do
	missing=""
	for tool in $(image_tools $t); do
		if ! which $tool > /dev/null; then
			missing="$missing $tool"
		fi
	done
	if test -n "$missing"; then
		echo "skip $t: no$missing"
		continue
	fi
	make "${ARGS[@]}" $t
done
make "${ARGS[@]}" modules
make "${ARGS[@]}" modules_install INSTALL_MOD_PATH=$TOP/target
if test -f configs/linux-rockhopper/devicetree; then
	make "${ARGS[@]}" $(cat configs/linux-rockhopper/devicetree)
fi

echo Done.
