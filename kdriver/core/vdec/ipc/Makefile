
ifneq ($(CONFIG_XTENSA),)
CONFIG_LG_BUILTIN_KDRIVER := y
endif
ifeq ($(KDRV_MODULE_BUILD), YES)
CONFIG_LG_BUILTIN_KDRIVER := m
endif

ifneq ($(CONFIG_XTENSA),)
obj-y += ipc.o
else
obj-$(CONFIG_LG_BUILTIN_KDRIVER) += ipc.o
endif

ccflags-y		+= -I$(src)
ccflags-y		+= -I$(src)/../../fwload

ipc-objs += core.o
ipc-objs += proc.o
ipc-objs += vdec.o
ipc-objs += util.o
ipc-objs += uart.o
ipc-objs += call.o
ifeq ($(CONFIG_XTENSA),)
ipc-objs += local/driver.o
ipc-objs += local/common.o
ipc-objs += local/vdec.o
ipc-objs += local/vo.o
ipc-objs += local/hma.o
ipc-objs += local/hmalist.o
ipc-objs += local/proc.o
ipc-objs += local/v4l2_vdec.o
ipc-objs += local/v4l2_vdo.o
else
ipc-objs += remote/driver.o
ipc-objs += remote/common.o
ipc-objs += remote/vdec.o
ipc-objs += remote/vo.o
ipc-objs += remote/hma.o
endif
