obj-m := pmt.o
pmt-objs := pmt_drv.o
ccflags-y += -I$(KDRV_INC_DIR)
ccflags-y += -I$(abspath $(pmt_src_top)/../../include)

EXTRA_CFLAGS += -I$(KDRV_INC_DIR)
EXTRA_CFLAGS += -I$(src)
EXTRA_CFLAGS += -I$(src)/../../include

