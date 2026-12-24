
# SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
# Copyright(c) 2013 by LG Electronics Inc.

# This program is free software; you can redistribute it and/or
# modify it under the terms of the GNU General Public License
# version 2 as published by the Free Software Foundation.

# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
CHIP_NAME := $(PLATFORM_CHIP_NAME)

ifeq ($(CHIP_NAME), $(filter $(CHIP_NAME),o20 e60))
EXTRA_CFLAGS += -DINCLUDE_KDRV_HDMI20
endif

audio-objs	+= proc.o
audio-objs	+= audio_cfg.o
audio-objs	+= user_imc.o
audio-objs	+= module_list.o

audio-objs	+= audio_drv.o
audio-objs	+= audio_drv_aad.o
audio-objs	+= audio_drv_hal.o
audio-objs	+= audio_drv_hal_mixedIP.o

audio-objs	+= audio_drv_decoder.o
audio-objs	+= audio_drv_decoder_param.o
audio-objs	+= audio_drv_decoder_cb.o

audio-objs	+= audio_drv_encoder.o
audio-objs	+= audio_drv_capturer.o
audio-objs	+= audio_drv_renderer.o
audio-objs	+= audio_drv_renderer_cb.o
audio-objs	+= audio_drv_renderer_param.o
audio-objs	+= audio_drv_renderer_connect.o
audio-objs	+= audio_drv_master.o
audio-objs	+= audio_drv_master_cfg.o
audio-objs	+= audio_drv_master_param.o
audio-objs	+= audio_drv_master_connect.o
audio-objs	+= audio_drv_master_se.o
audio-objs	+= audio_resource_manager.o
audio-objs	+= audio_connect_manager.o
audio-objs	+= audio_drv_manager_debug.o
audio-objs	+= audio_drv_debug.o
audio-objs	+= audio_buffer.o
audio-objs	+= audio_buffer_manager.o
audio-objs	+= audio_imc_func.o

audio-objs	+= common/buffer/adec_buf_dbg.o
audio-objs	+= common/buffer/adec_buf_helper.o
audio-objs	+= common/buffer/adec_common_buf.o
audio-objs	+= common/buffer/adec_inter_buf.o
audio-objs	+= common/buffer/adec_inter_buf_reader.o
audio-objs	+= common/buffer/adec_inter_buf_writer.o
audio-objs	+= common/module/adec_module_list.o
audio-objs	+= common/buffer/adec_buf_monitor.o
audio-objs	+= common/buffer/adec_buf_evt.o
audio-objs	+= common/buffer/adec_internal_buf.o
audio-objs	+= common/buffer/adec_multi_sink_buf.o
audio-objs	+= common/buffer/adec_multi_sink_client.o

audio-objs	+= common/common/adec_error.o
audio-objs	+= common/common/adec_processor_adap.o
audio-objs	+= common/common/adec_reg_api.o
audio-objs	+= common/common/adec_debug_index.o
audio-objs	+= common/common/log.o

audio-objs	+= common/imc/adec_imc.o
audio-objs	+= common/ipc/adec_ipc.o
audio-objs	+= common/ipc/adec_ipc_dbg.o
audio-objs	+= common/util/adec_rbtree.o
audio-objs	+= common/platform/adec_platform_arm64.o

audio-objs	+= alsa/alsa_machine.o
audio-objs	+= alsa/alsa_codec.o
audio-objs	+= alsa/alsa_platform_pcm.o
audio-objs	+= alsa/alsa_platform_dai.o
audio-objs	+= alsa/alsa_decoder.o
audio-objs	+= alsa/alsa_sndout.o
audio-objs	+= alsa/alsa_sif.o
audio-objs	+= alsa/alsa_se.o
audio-objs	+= alsa/mc2.o

ifeq ($(CHIP_NAME), o20)
audio-objs	+= chip/o20/audio_drv_hal_o20.o
EXTRA_CFLAGS += -DINCLUDE_O20_CHIP_KDRV
EXTRA_CFLAGS += -DHAVE_WOV
EXTRA_CFLAGS += -DHAVE_EARC
endif

ifeq ($(CHIP_NAME), e60)
audio-objs	+= chip/e60/audio_drv_hal_e60.o
audio-objs	+= chip/e60/mixedIP/mixedIP_drv_e60.o
EXTRA_CFLAGS += -DINCLUDE_E60_CHIP_KDRV
EXTRA_CFLAGS += -DHAVE_WOV
EXTRA_CFLAGS += -DHAVE_EARC
endif

ifneq ($(PLATFORM_CHIP_TYPE),FPGA)
ifeq ($(CHIP_NAME), o20)
audio-objs	+= chip/o20/mixedIP/mixedIP_drv_o20.o
endif

endif

audio-objs	+= aad/audio_aad_coredrv.o
audio-objs	+= aad/audio_aad_coredrv_cfg.o
audio-objs	+= aad/audio_aad_coredrv_info.o
audio-objs	+= aad/audio_aad_coredrv_vol.o
audio-objs	+= aad/audio_aad_coredrv_debug.o

EXTRA_CFLAGS += -D_ADEC_ARM
EXTRA_CFLAGS += -DCHIP_NAME_$(CHIP_NAME)
EXTRA_CFLAGS += -DAPPLY_DYNAMIC_ALLOCATION=1
EXTRA_CFLAGS += -DCODE_USER=1
EXTRA_CFLAGS += -DCODE_KERNEL=2
EXTRA_CFLAGS += -DCODE_DSP=3
EXTRA_CFLAGS += -DADEC_OPT_CODE=CODE_KERNEL
EXTRA_CFLAGS += -DKDRV_DEBUG_BUILD

EXTRA_CFLAGS += -DAPPLY_SINGLE_DSP=0
EXTRA_CFLAGS += -DSUPPORT_ARC
EXTRA_CFLAGS += -DKDRV_CONFIG_PM
EXTRA_CFLAGS += -DKDRV_CONFIG_PM_AAD
EXTRA_CFLAGS += -DKDRV_CONFIG_PM_AUDIO

ifeq ($(PLATFORM_CHIP_TYPE),FPGA)
EXTRA_CFLAGS += -D_AUDIO_FPGA_TEST
endif

ifneq ($(TARGET_DISTRO),)
EXTRA_CFLAGS += -DWEBOS_TARGET_DISTRO_`echo $(TARGET_DISTRO) | tr a-z A-Z`
endif

EXTRA_CFLAGS += -I$(src)
EXTRA_CFLAGS += -I$(src)/../../include
EXTRA_CFLAGS += -I$(src)/../../chip
EXTRA_CFLAGS += -I$(src)/../base
EXTRA_CFLAGS += -I$(src)/../gpio
EXTRA_CFLAGS += -I$(src)/../hma
EXTRA_CFLAGS += -I$(src)/../fwload
EXTRA_CFLAGS += -I$(src)/../lgbus
EXTRA_CFLAGS += -I$(src)/../sys
EXTRA_CFLAGS += -I$(src)/common
EXTRA_CFLAGS += -I$(src)/platform

ifeq ($(KDRV_MODULE_BUILD), YES)
CONFIG_LG_BUILTIN_KDRIVER := m
endif
obj-$(CONFIG_LG_BUILTIN_KDRIVER) += audio.o
ifeq ($(CHIP_NAME), o20)
obj-$(CONFIG_LG_BUILTIN_KDRIVER) += alsa/
endif
ifeq ($(CHIP_NAME), e60)
obj-$(CONFIG_LG_BUILTIN_KDRIVER) += alsa/
endif
