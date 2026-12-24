
fwload_src_top := $(if $(filter /%,$(src)),$(src),$(srctree)/$(src))

ifeq ($(PLATFORM_CHIP_NAME),m16p)
CHIP_NAME := m17
else
CHIP_NAME := $(PLATFORM_CHIP_NAME)
endif

ccflags-y += -I$(abspath $(fwload_src_top)/../base)
ccflags-y += -I$(abspath $(fwload_src_top)/../hma)
ccflags-y += -I$(abspath $(fwload_src_top)/../sys)
ccflags-y += -I$(abspath $(fwload_src_top)/../..)
ccflags-y += -I$(abspath $(fwload_src_top)/../../include)
ccflags-y += -I$(abspath $(fwload_src_top)/../../chip)
ccflags-y += -DCHIP_NAME=\"$(CHIP_NAME)\"
ccflags-y += -DCHIP_NAME_$(CHIP_NAME)


export KDRV_MODULE_BUILD
ifeq ($(KDRV_MODULE_BUILD),YES)
CONFIG_LG_BUILTIN_KDRIVER := m
endif
ifeq ($(CONFIG_LG_BUILTIN_KDRIVER),)
CONFIG_LG_BUILTIN_KDRIVER := m
endif


obj-$(CONFIG_LG_BUILTIN_KDRIVER) := fwload.o
fwload-objs += driver.o

# link mcu drivers after fwload.o
obj-$(CONFIG_LG_BUILTIN_KDRIVER) += fwload_vdec.o
obj-$(CONFIG_LG_BUILTIN_KDRIVER) += fwload_aud.o


ifneq ($(PLATFORM_CHIP_NAME),m19)
obj-$(CONFIG_LG_BUILTIN_KDRIVER) += voice_ext.o
obj-$(CONFIG_LG_BUILTIN_KDRIVER) += fwload_wov.o
endif
