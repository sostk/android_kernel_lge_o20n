
vdec_src_top := $(if $(filter /%,$(src)),$(src),$(srctree)/$(src))


#
# determain chip name and revision
#

CHIP_NAME_$(CONFIG_XTENSA_PLATFORM_M14VDEC)	:= m14
CHIP_REV_$(CONFIG_XTENSA_PLATFORM_M14VDEC)	:= A0
CHIP_NAME_$(CONFIG_XTENSA_PLATFORM_H15VDEC)	:= h15
CHIP_REV_$(CONFIG_XTENSA_PLATFORM_H15VDEC)	:= A0
CHIP_NAME_$(CONFIG_XTENSA_PLATFORM_H15FPGAVDEC) := h15
CHIP_REV_$(CONFIG_XTENSA_PLATFORM_H15FPGAVDEC)	:= A0
CHIP_NAME_$(CONFIG_XTENSA_PLATFORM_M16VDEC)	:= m16
CHIP_REV_$(CONFIG_XTENSA_PLATFORM_M16VDEC)	:= A0
CHIP_NAME_$(CONFIG_XTENSA_PLATFORM_M16PVDEC)	:= m17
CHIP_REV_$(CONFIG_XTENSA_PLATFORM_M16PVDEC)	:= A0
CHIP_NAME_$(CONFIG_XTENSA_PLATFORM_M17VDEC)	:= m17
CHIP_REV_$(CONFIG_XTENSA_PLATFORM_M17VDEC)	:= A0
CHIP_NAME_$(CONFIG_XTENSA_PLATFORM_O18VDEC)	:= o18
CHIP_REV_$(CONFIG_XTENSA_PLATFORM_O18VDEC)	:= A0
CHIP_NAME_$(CONFIG_XTENSA_PLATFORM_M19VDEC)	:= m19
CHIP_REV_$(CONFIG_XTENSA_PLATFORM_M19VDEC)	:= A0
CHIP_NAME_$(CONFIG_XTENSA_PLATFORM_O20VDEC)	:= o20
CHIP_REV_$(CONFIG_XTENSA_PLATFORM_O20VDEC)	:= A0
CHIP_NAME_$(CONFIG_XTENSA_PLATFORM_E60VDEC)	:= e60
CHIP_REV_$(CONFIG_XTENSA_PLATFORM_E60VDEC)	:= A0

# in case of xtensa firmware build
ifneq ($(CHIP_NAME_y),)
CHIP_NAME ?= $(CHIP_NAME_y)
CHIP_REV ?= $(CHIP_REV_y)
endif

# in case of tvservice buildrule
ifneq ($(KDRV_PLATFORM_CFG),)
CHIP_NAME ?= $(word 1,$(subst _, ,$(KDRV_PLATFORM_CFG)))
endif

# in case of pioneer buildrule
ifneq ($(PLATFORM_CHIP_NAME),)
CHIP_NAME ?= $(PLATFORM_CHIP_NAME)
endif
ifneq ($(PLATFORM_CHIP_REV),)
CHIP_REV ?= $(PLATFORM_CHIP_REV)
endif

CHIP_NAME ?= a99
CHIP_REV ?= FF

#CHIP_NAME := m16
#CHIP_REV := A0
#PLATFORM_CHIP_TYPE := FPGA

ifeq ($(CHIP_NAME),m16p)
CHIP_NAME := m17
endif

ifneq ($(CONFIG_XTENSA),)
CONFIG_LG_BUILTIN_KDRIVER := y
endif
ifeq ($(KDRV_MODULE_BUILD), YES)
CONFIG_LG_BUILTIN_KDRIVER := m
endif

#
# ipc driver
#
obj-$(if $(filter $(CHIP_NAME),m14 l18),n,y) += ipc/

#
# compiled objects
#
vdec-objs		:=
ifneq ($(CONFIG_XTENSA),)
vdec-objs		+= driver.o
vdec-objs		+= audioinf.o
vdec-objs		+= proc.o
vdec-objs		+= vo.o
vdec-objs		+= utils.o

vdec-objs		+= ves/ves.o
vdec-objs		+= ves/ves_cpb.o
vdec-objs		+= ves/ves_auib.o
vdec-objs		+= ves/proc.o

vdec-objs		+= control/control.o
vdec-objs		+= control/callback.o
vdec-objs		+= control/debug.o
vdec-objs		+= control/feeddump.o
vdec-objs		+= control/feeder.o
vdec-objs		+= control/feedtimer.o
vdec-objs		+= control/helper.o
vdec-objs		+= control/monitor.o
vdec-objs		+= control/proc.o

vdec-objs		+= vds/disp_q.o
vdec-objs		+= vds/disp_clear_q.o
vdec-objs		+= vds/vdisp_drv.o
vdec-objs		+= vds/vdisp_debug.o
vdec-objs		+= vds/vdisp_cmd.o
vdec-objs		+= vds/vdec_rate.o
vdec-objs		+= vds/pts_drv.o
vdec-objs		+= vds/vsync_drv.o
vdec-objs		+= vds/de_if_drv.o
vdec-objs		+= vds/proc.o

vdec-objs		+= hal/proc.o
vdec-objs		+= hal/de_ipc.o
vdec-objs		+= hal/top_rc.o
vdec-objs		+= hal/pdec.o
vdec-objs		+= hal/byte_search.o
vdec-objs		+= hal/syntop.o
vdec-objs		+= hal/vsync.o
ifneq ($(CHIP_NAME),m14)
vdec-objs		+= hal/mcc.o
vdec-objs		+= hal/top_dec.o
endif
endif
ifneq ($(CONFIG_XTENSA),)
vdec-objs		+= hal/dma_xtensa.o
else
#vdec-objs		+= hal/dma_arm.o
endif

#
# final kernel module
#
ifneq ($(CONFIG_XTENSA),)
obj-$(CONFIG_LG_BUILTIN_KDRIVER) += vdec.o
endif

#
# for vdec_hal.ko
#
vdec_hal-objs		+= hal/av_lipsync.o
obj-$(CONFIG_LG_BUILTIN_KDRIVER) += vdec_hal.o

#
# compile flags
#
subdir-ccflags-y	+= -I$(vdec_src_top)
subdir-ccflags-y	+= -I$(vdec_src_top)/control
subdir-ccflags-y	+= -I$(abspath $(vdec_src_top)/../hma)
ifeq ($(CONFIG_XTENSA),)
subdir-ccflags-y	+= -I$(abspath $(vdec_src_top)/../../include)
subdir-ccflags-y	+= -I$(abspath $(vdec_src_top)/../base)
subdir-ccflags-y	+= -I$(abspath $(vdec_src_top)/../sys)
subdir-ccflags-y	+= -I$(abspath $(vdec_src_top)/../..)
subdir-ccflags-y	+= -I$(abspath $(vdec_src_top)/../../chip)
endif

subdir-ccflags-y	+= -DCHIP_NAME=\"$(CHIP_NAME)\"
subdir-ccflags-y	+= -DCHIP_NAME_$(CHIP_NAME)
subdir-ccflags-y	+= -DCHIP_REV=0x$(CHIP_REV)

ifeq ($(PLATFORM_CHIP_TYPE),FPGA)
subdir-ccflags-y	+= -DCONFIG_VDEC_ON_FPGA
endif

ifeq ($(INCLUDE_E60_CHIP_KDRV),YES)
subdir-ccflags-y	+= -DINCLUDE_E60_CHIP_KDRV
endif

