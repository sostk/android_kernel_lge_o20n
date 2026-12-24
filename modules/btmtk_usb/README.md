# btmtk_usb Bluetooth driver for LG webOS 6.0 TV

This package contains the source code of the MediaTek `btmtk_usb` Bluetooth USB
driver (MT7663/MT7668) used on LG webOS 6.0 TVs.

| Item | Value |
|---|---|
| Driver version | 6.0.23090101 |
| License | GPL-2.0 (see the header of each source file) |
| Target kernel | Linux 4.4.84, arm64 (o20n) |
| Output | `btmtk_usb.ko` |

The driver version of a running TV can be checked with:

```
cat /sys/bus/usb/drivers/btmtk_usb/module/version
```

Bluetooth firmware binaries loaded by the driver are not part of this package.

## Requirements

1. x86_64 Linux host with `make`.
2. webOS 6.0 toolchain:
   `starfish-sdk-x86_64-ca9v1-toolchain-5.0.0-20191125.sh`
   (from the webOS 6.0 toolchain directory of the LG open source distribution).
3. Kernel build directory for the TV, configured and prepared for external
   module builds (contains `.config` and `Module.symvers`), e.g.
   `linux-rockhopper_build_o20` from the webOS 6.0 open source package.

## 1. Install the toolchain

```
chmod +x starfish-sdk-x86_64-ca9v1-toolchain-5.0.0-20191125.sh
./starfish-sdk-x86_64-ca9v1-toolchain-5.0.0-20191125.sh -d <SDK dir>
```

If `-d` is omitted, the toolchain is installed to
`/opt/starfish-sdk-x86_64/5.0.0-20191125`.

The kernel and this driver are built with the aarch64 compiler in the toolchain:
`<SDK dir>/sysroots/x86_64-starfishsdk-linux/usr/bin/aarch64-starfish-linux/aarch64-starfish-linux-gcc` (GCC 8.2.0).

## 2. Build

```
./build.sh -k <kernel dir> -s <SDK dir>
```

The result is `btmtk_usb.ko` in this directory.

To clean:

```
./build.sh clean -k <kernel dir> -s <SDK dir>
```

`build.sh` runs the standard kernel external module build:

```
make -C <kernel dir> ARCH=arm64 \
     CROSS_COMPILE=<SDK dir>/sysroots/x86_64-starfishsdk-linux/usr/bin/aarch64-starfish-linux/aarch64-starfish-linux- \
     M=$(pwd) modules
```

## Tested environment

| Item | Value |
|---|---|
| Host | x86_64 Linux |
| Toolchain | starfish-sdk-x86_64-ca9v1-toolchain-5.0.0-20191125.sh, aarch64-starfish-linux-gcc 8.2.0 |
| Kernel | `linux-rockhopper_build_o20` (4.4.84-214) from the webOS 6.0 open source package |
| Result | `btmtk_usb.ko`: ELF 64-bit aarch64, `vermagic=4.4.84-214 SMP preempt mod_unload aarch64` |

## Files

| File | Description |
|---|---|
| `btmtk_usb_main.c/.h` | Driver core |
| `btmtk_usb_fifo.c/.h` | FIFO handling |
| `btmtk_usb_netlink.c/.h` | Netlink interface |
| `btmtk_usb_dbgfs.c/.h` | Debugfs interface (not built by default) |
| `btmtk_config.h`, `btmtk_define.h` | Configuration and definitions |
| `Makefile` | Kbuild makefile |
| `build.sh` | Build script for the webOS 6.0 toolchain |
