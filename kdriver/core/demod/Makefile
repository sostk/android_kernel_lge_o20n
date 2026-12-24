
# SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
# Copyright(c) 2013 by LG Electronics Inc.

# This program is free software; you can redistribute it and/or
# modify it under the terms of the GNU General Public License
# version 2 as published by the Free Software Foundation.

# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.


#-------------------------------------------------------------------------------#
#										#
#	FILE NAME	:	makefile					#
#	VERSION		:	1.0						#
#	AUTHOR		:	jeongpil.yun (jeongpil.yun@lge.com)		#
#	DATE		:	2009.12.30					#
#	MODIFY		:	2019.06.05					#
#	DESCRIPTION	:	Makefile for building demod module		#
#*******************************************************************************#
include $(KDRV_TOP_DIR)/modules.mk

demod_MODULE	:= demod

# DEMOD_CHIP_OPT  [SOC or EXT, IPC, DDR, POLL]
# SOC or EXT : communication interface using APB for SOC or using I2C for External Demod
# IPC : kdriver <-> mcu communication with IPC logic
# DDR : mcu booting using DDR
# POLL : use polling thread instead of interrupt handler when using IPC. if EXT, POLL is default

# PLATFORM_CHIP o20, DEMOD_CHIP o20
# set build option O20, don't have to set DEMOD_CHIP_NAME
# valid combinations
# - SOC (traditional version) / SOC IPC / SOC IPC DDR / SOC IPC POLL / SOC IPC DDR POLL

DEMOD_CHIP_OPT	+= SOC
DEMOD_CHIP_OPT	+= IPC
DEMOD_CHIP_OPT	+= IPC_RETRANSMIT
DEMOD_CHIP_OPT	+= DDR
#DEMOD_CHIP_OPT	+= EXT
#DEMOD_CHIP_OPT	+= POLL

# if didn't defined DEMOD_CHIP_NAME, default set according to PLATFORM_CHIP_NAME
ifeq ($(DEMOD_CHIP_NAME),)
DEMOD_CHIP_NAME := $(PLATFORM_CHIP_NAME)
endif

# remove unnecessary spaces of until line end, to upper case
#DEMOD_CHIP_NAME := $(shell echo $(strip $(DEMOD_CHIP_NAME)) | tr a-z A-Z)
# remove unnecessary spaces of until line end
DEMOD_CHIP_NAME := $(strip $(DEMOD_CHIP_NAME))
DEMOD_CHIP_OPT  := $(strip $(DEMOD_CHIP_OPT))

# replace comma to space
comma:= ,
empty:=
space:= $(empty) $(empty)
DEMOD_CHIP_OPT  := $(subst $(comma),$(space),$(DEMOD_CHIP_OPT))
DEMOD_CHIP_OPT  := $(strip $(DEMOD_CHIP_OPT))

# add define chip name for DEMOD
kdrv_demod-CFLAGS := -DDEMOD_CHIP_NAME=$(DEMOD_CHIP_NAME) -DDEMOD_CHIP_NAME_$(DEMOD_CHIP_NAME)

# if different from PLATFORM_CHIP And DEDOD_CHIP, adding config of CROSS_PLATFORM.
ifneq ($(PLATFORM_CHIP_NAME), $(DEMOD_CHIP_NAME))
DEMOD_CHIP_OPT := $(filter-out SOC, $(DEMOD_CHIP_OPT))
DEMOD_CHIP_OPT += CROSS_PLATFORM
DEMOD_CHIP_OPT += EXT
DEMOD_CHIP_OPT += POLL
endif

# if didn't define interface option, set interface to default(SOC)
ifeq ($(findstring EXT, $(DEMOD_CHIP_OPT)),)
ifeq ($(findstring SOC, $(DEMOD_CHIP_OPT)),)
DEMOD_CHIP_OPT += SOC
endif
endif

# not support IPC in M17, L18, O18, M19, remove IPC, DDR
ifneq ($(filter m16p m17 l18 o18 m19, $(DEMOD_CHIP_NAME)),)
DEMOD_CHIP_OPT := $(filter-out IPC DDR, $(DEMOD_CHIP_OPT))
endif

# if set POLL, but didn't set IPC, delete POLL
ifeq ($(findstring POLL, $(DEMOD_CHIP_OPT)), POLL)
ifeq ($(findstring IPC, $(DEMOD_CHIP_OPT)), )
DEMOD_CHIP_OPT := $(filter-out POLL, $(DEMOD_CHIP_OPT))
endif
endif

# if EXT, add POLL
ifeq ($(findstring EXT, $(DEMOD_CHIP_OPT)), EXT)
ifeq ($(findstring POLL, $(DEMOD_CHIP_OPT)),)
DEMOD_CHIP_OPT += POLL
endif
endif

# make DEMOD_CONFIG list
$(foreach opt, $(DEMOD_CHIP_OPT), $(eval DEMOD_CONFIG_$(opt) := YES))
$(foreach opt, $(DEMOD_CHIP_OPT), $(eval kdrv_demod-CFLAGS += -DDEMOD_CONFIG_$(opt)))

# check DEMOD_CONFIG list

# if M17/L18, use LGDBB
ifeq ($(INCLUDE_M17_CHIP_KDRV), YES)
INCLUDE_LGDBB_MODULE := YES
endif
ifeq ($(INCLUDE_L18_CHIP_KDRV), YES)
INCLUDE_LGDBB_MODULE := YES
endif
ifeq ($(INCLUDE_O18_CHIP_KDRV), YES)
INCLUDE_LGDBB_MODULE := YES
endif
ifeq ($(INCLUDE_M19_CHIP_KDRV), YES)
INCLUDE_LGDBB_MODULE := YES
endif

ifeq ($(DEMOD_CHIP_NAME), o20)
INCLUDE_LGDBB_IPC_MODULE := YES
endif
ifeq ($(DEMOD_CHIP_NAME), e60)
INCLUDE_LGDBB_IPC_MODULE := YES
endif
ifeq ($(DEMOD_CHIP_NAME), o22)
INCLUDE_LGDBB_IPC_MODULE := YES
endif

ifeq ($(INCLUDE_LGDBB_IPC_MODULE), YES)
INCLUDE_LGDBB_MODULE := NO
endif

#-------------------------------------------------------------------------------
# TODO: define your driver source file
#-------------------------------------------------------------------------------
kdrv_demod-objs		:= demod_cfg.o
kdrv_demod-objs		+= demod_drv.o
kdrv_demod-objs		+= demod_proc.o
kdrv_demod-objs		+= demod_module.o
kdrv_demod-objs		+= demod_hw.o
kdrv_demod-objs		+= demod_util.o

kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb

ifeq ($(INCLUDE_LGDBB_MODULE), YES)
kdrv_demod-CFLAGS += -DDEMOD_CONFIG_LGDBB

ifeq ($(INCLUDE_M16P_CHIP_KDRV), YES)
kdrv_demod-objs		+= ../../chip/m16p/demod/demod_drv_m16p.o
kdrv_demod-objs		+= ../../chip/m16p/demod/demod_common_m16p.o
kdrv_demod-objs		+= ../../chip/m16p/demod/demod_dvb_m16p.o
kdrv_demod-objs		+= ../../chip/m16p/demod/demod_vqi_m16p.o
kdrv_demod-objs		+= ../../chip/m16p/demod/demod_analog_m16p.o


kdrv_demod-objs		+= analog_common/ademod_common.o
kdrv_demod-objs		+= analog_common/ademod_common_demod.o
kdrv_demod-objs		+= analog_common/ademod_common_Menu.o
kdrv_demod-objs		+= analog_common/ademod_common_Paramtable.o
kdrv_demod-objs		+= analog_common/ademod_common_Presets.o
kdrv_demod-objs		+= analog_common/ademod_common_Regtable.o
kdrv_demod-objs		+= analog_common/ademod_common_userdef.o
kdrv_demod-objs		+= analog_common/ademod_common_UserUtilities.o


kdrv_demod-objs		+= ../../chip/m16p/demod/comm_abb/ademod_m16p_agc.o
kdrv_demod-objs		+= ../../chip/m16p/demod/comm_abb/ademod_m16p_agc_dig.o
kdrv_demod-objs		+= ../../chip/m16p/demod/comm_abb/ademod_m16p_audio.o
kdrv_demod-objs		+= ../../chip/m16p/demod/comm_abb/ademod_m16p_bsp.o
kdrv_demod-objs		+= ../../chip/m16p/demod/comm_abb/ademod_m16p_demod.o
kdrv_demod-objs		+= ../../chip/m16p/demod/comm_abb/ademod_m16p_factory.o
kdrv_demod-objs		+= ../../chip/m16p/demod/comm_abb/ademod_m16p_hostI2C.o
kdrv_demod-objs		+= ../../chip/m16p/demod/comm_abb/ademod_m16p_legacy.o
kdrv_demod-objs		+= ../../chip/m16p/demod/comm_abb/ademod_m16p_lowif.o
kdrv_demod-objs		+= ../../chip/m16p/demod/comm_abb/ademod_m16p_Presets.o
kdrv_demod-objs		+= ../../chip/m16p/demod/comm_abb/ademod_m16p_UserSettings.o
kdrv_demod-objs		+= ../../chip/m16p/demod/comm_abb/ademod_m16p_video.o

kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/../chip/m16p/demod/comm_abb
kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/demod/analog_common
kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/../chip/m16p/demod/lgdbb
endif

ifeq ($(INCLUDE_L18_CHIP_KDRV), YES)
kdrv_demod-objs		+= ../../chip/l18/demod/demod_drv_l18f.o
kdrv_demod-objs		+= ../../chip/l18/demod/demod_common_l18f.o
kdrv_demod-objs		+= ../../chip/l18/demod/demod_dvb_l18f.o
kdrv_demod-objs		+= ../../chip/l18/demod/demod_sat_l18f.o
kdrv_demod-objs		+= ../../chip/l18/demod/demod_vqi_l18f.o
kdrv_demod-objs		+= ../../chip/l18/demod/demod_analog_l18f.o


kdrv_demod-objs		+= analog_common/ademod_common.o
kdrv_demod-objs		+= analog_common/ademod_common_demod.o
kdrv_demod-objs		+= analog_common/ademod_common_Menu.o
kdrv_demod-objs		+= analog_common/ademod_common_Paramtable.o
kdrv_demod-objs		+= analog_common/ademod_common_Presets.o
kdrv_demod-objs		+= analog_common/ademod_common_Regtable.o
kdrv_demod-objs		+= analog_common/ademod_common_userdef.o
kdrv_demod-objs		+= analog_common/ademod_common_UserUtilities.o


kdrv_demod-objs		+= ../../chip/l18/demod/comm_abb/ademod_l18f_agc.o
kdrv_demod-objs		+= ../../chip/l18/demod/comm_abb/ademod_l18f_agc_dig.o
kdrv_demod-objs		+= ../../chip/l18/demod/comm_abb/ademod_l18f_audio.o
kdrv_demod-objs		+= ../../chip/l18/demod/comm_abb/ademod_l18f_bsp.o
kdrv_demod-objs		+= ../../chip/l18/demod/comm_abb/ademod_l18f_demod.o
kdrv_demod-objs		+= ../../chip/l18/demod/comm_abb/ademod_l18f_factory.o
kdrv_demod-objs		+= ../../chip/l18/demod/comm_abb/ademod_l18f_hostI2C.o
kdrv_demod-objs		+= ../../chip/l18/demod/comm_abb/ademod_l18f_legacy.o
kdrv_demod-objs		+= ../../chip/l18/demod/comm_abb/ademod_l18f_lowif.o
kdrv_demod-objs		+= ../../chip/l18/demod/comm_abb/ademod_l18f_Presets.o
kdrv_demod-objs		+= ../../chip/l18/demod/comm_abb/ademod_l18f_UserSettings.o
kdrv_demod-objs		+= ../../chip/l18/demod/comm_abb/ademod_l18f_video.o

kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/../chip/l18/demod/comm_abb
kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/demod/analog_common
kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/../chip/l18/demod/l18f_lgdbb
endif

ifeq ($(INCLUDE_O18_CHIP_KDRV), YES)
kdrv_demod-objs		+= ../../chip/o18/demod/demod_drv_o18.o
kdrv_demod-objs		+= ../../chip/o18/demod/demod_common_o18.o
kdrv_demod-objs		+= ../../chip/o18/demod/demod_dvb_o18.o
kdrv_demod-objs		+= ../../chip/o18/demod/demod_sat_o18.o
kdrv_demod-objs		+= ../../chip/o18/demod/demod_vqi_o18.o
kdrv_demod-objs		+= ../../chip/o18/demod/demod_analog_o18.o
kdrv_demod-objs		+= ../../chip/o18/demod/demod_dtmb_o18.o

kdrv_demod-objs		+= analog_common/ademod_common.o
kdrv_demod-objs		+= analog_common/ademod_common_demod.o
kdrv_demod-objs		+= analog_common/ademod_common_Menu.o
kdrv_demod-objs		+= analog_common/ademod_common_Paramtable.o
kdrv_demod-objs		+= analog_common/ademod_common_Presets.o
kdrv_demod-objs		+= analog_common/ademod_common_Regtable.o
kdrv_demod-objs		+= analog_common/ademod_common_userdef.o
kdrv_demod-objs		+= analog_common/ademod_common_UserUtilities.o


kdrv_demod-objs		+= ../../chip/o18/demod/comm_abb/ademod_o18_agc.o
kdrv_demod-objs		+= ../../chip/o18/demod/comm_abb/ademod_o18_agc_dig.o
kdrv_demod-objs		+= ../../chip/o18/demod/comm_abb/ademod_o18_audio.o
kdrv_demod-objs		+= ../../chip/o18/demod/comm_abb/ademod_o18_bsp.o
kdrv_demod-objs		+= ../../chip/o18/demod/comm_abb/ademod_o18_demod.o
kdrv_demod-objs		+= ../../chip/o18/demod/comm_abb/ademod_o18_factory.o
kdrv_demod-objs		+= ../../chip/o18/demod/comm_abb/ademod_o18_hostI2C.o
kdrv_demod-objs		+= ../../chip/o18/demod/comm_abb/ademod_o18_legacy.o
kdrv_demod-objs		+= ../../chip/o18/demod/comm_abb/ademod_o18_lowif.o
kdrv_demod-objs		+= ../../chip/o18/demod/comm_abb/ademod_o18_Presets.o
kdrv_demod-objs		+= ../../chip/o18/demod/comm_abb/ademod_o18_UserSettings.o
kdrv_demod-objs		+= ../../chip/o18/demod/comm_abb/ademod_o18_video.o

kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/../chip/o18/demod/comm_abb
kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/demod/analog_common
kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/../chip/o18/demod/o18_lgdbb
endif

ifeq ($(INCLUDE_M19_CHIP_KDRV), YES)
kdrv_demod-objs		+= ../../chip/m19/demod/demod_drv_m19.o
kdrv_demod-objs		+= ../../chip/m19/demod/demod_common_m19.o
kdrv_demod-objs		+= ../../chip/m19/demod/demod_dvb_m19.o
kdrv_demod-objs		+= ../../chip/m19/demod/demod_sat_m19.o
kdrv_demod-objs		+= ../../chip/m19/demod/demod_vqi_m19.o
kdrv_demod-objs		+= ../../chip/m19/demod/demod_analog_m19.o
#kdrv_demod-objs		+= ../../chip/m19/demod/demod_dtmb_o18.o

kdrv_demod-objs		+= analog_common/ademod_common.o
kdrv_demod-objs		+= analog_common/ademod_common_demod.o
kdrv_demod-objs		+= analog_common/ademod_common_Menu.o
kdrv_demod-objs		+= analog_common/ademod_common_Paramtable.o
kdrv_demod-objs		+= analog_common/ademod_common_Presets.o
kdrv_demod-objs		+= analog_common/ademod_common_Regtable.o
kdrv_demod-objs		+= analog_common/ademod_common_userdef.o
kdrv_demod-objs		+= analog_common/ademod_common_UserUtilities.o


kdrv_demod-objs		+= ../../chip/m19/demod/comm_abb/ademod_m19_agc.o
kdrv_demod-objs		+= ../../chip/m19/demod/comm_abb/ademod_m19_agc_dig.o
kdrv_demod-objs		+= ../../chip/m19/demod/comm_abb/ademod_m19_audio.o
kdrv_demod-objs		+= ../../chip/m19/demod/comm_abb/ademod_m19_bsp.o
kdrv_demod-objs		+= ../../chip/m19/demod/comm_abb/ademod_m19_demod.o
kdrv_demod-objs		+= ../../chip/m19/demod/comm_abb/ademod_m19_factory.o
kdrv_demod-objs		+= ../../chip/m19/demod/comm_abb/ademod_m19_hostI2C.o
kdrv_demod-objs		+= ../../chip/m19/demod/comm_abb/ademod_m19_legacy.o
kdrv_demod-objs		+= ../../chip/m19/demod/comm_abb/ademod_m19_lowif.o
kdrv_demod-objs		+= ../../chip/m19/demod/comm_abb/ademod_m19_Presets.o
kdrv_demod-objs		+= ../../chip/m19/demod/comm_abb/ademod_m19_UserSettings.o
kdrv_demod-objs		+= ../../chip/m19/demod/comm_abb/ademod_m19_video.o

kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/../chip/m19/demod/comm_abb
kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/demod/analog_common
kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/../chip/m19/demod/m19_lgdbb
endif

kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L0_Connection.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L1_API.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L1_Commands.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L1_Properties.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L2_DVB_API.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L2_Common_API.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L2_ATSC_API.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L2_ISDB_API.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L2_SAT_API.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L2_DTMB_API.o
endif


ifeq ($(INCLUDE_LGDBB_IPC_MODULE), YES)
kdrv_demod-CFLAGS += -DDEMOD_CONFIG_LGDBB_IPC

kdrv_demod-objs		+= ../../chip/$(PLATFORM_CHIP_NAME)/demod/demod_drv_$(PLATFORM_CHIP_NAME).o
kdrv_demod-objs		+= ../../chip/$(PLATFORM_CHIP_NAME)/demod/demod_common_$(PLATFORM_CHIP_NAME).o
kdrv_demod-objs		+= ../../chip/$(PLATFORM_CHIP_NAME)/demod/demod_dvb_$(PLATFORM_CHIP_NAME).o
kdrv_demod-objs		+= ../../chip/$(PLATFORM_CHIP_NAME)/demod/demod_sat_$(PLATFORM_CHIP_NAME).o
kdrv_demod-objs		+= ../../chip/$(PLATFORM_CHIP_NAME)/demod/demod_vqi_$(PLATFORM_CHIP_NAME).o
kdrv_demod-objs		+= ../../chip/$(PLATFORM_CHIP_NAME)/demod/demod_dtmb_$(PLATFORM_CHIP_NAME).o
kdrv_demod-objs		+= ../../chip/$(PLATFORM_CHIP_NAME)/demod/demod_api_$(PLATFORM_CHIP_NAME).o
kdrv_demod-objs		+= ../../chip/$(PLATFORM_CHIP_NAME)/demod/demod_ipc_$(PLATFORM_CHIP_NAME).o
kdrv_demod-objs		+= ../../chip/$(PLATFORM_CHIP_NAME)/demod/demod_util_$(PLATFORM_CHIP_NAME).o
kdrv_demod-objs		+= ../../chip/$(PLATFORM_CHIP_NAME)/demod/demod_fw_$(PLATFORM_CHIP_NAME).o

kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/../chip/$(PLATFORM_CHIP_NAME)/demod

kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L0_Connection.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L1_API.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L1_Commands.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L1_Properties.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L2_DVB_API.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L2_Common_API.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L2_ATSC_API.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L2_ISDB_API.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L2_SAT_API.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L2_DTMB_API.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L0_CBUF.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L0_CBUF_RAM.o
kdrv_demod-objs		+= ../../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb/DBB_DEMOD_L1_IPC.o

kdrv_demod-CFLAGS	+= -I$(KDRV_TOP_DIR)/../chip/$(DEMOD_CHIP_NAME)/demod/lgdbb
endif

#-------------------------------------------------------------------------------
# TODO: define your driver specific CFLAGS
#-------------------------------------------------------------------------------
kdrv_demod-CFLAGS	+=

#-------------------------------------------------------------------------------
# DO NOT change the below part
#-------------------------------------------------------------------------------
EXTRA_CFLAGS		+= $(kdrv_demod-CFLAGS)

ifeq ($(KDRV_GLOBAL_LINK), YES)
# KDRV_MODULE_OBJS is used for KDRV_GLOBAL_LINK mode
KDRV_MODULE_OBJS	+= $(addprefix $(demod_MODULE)/,$(kdrv_demod-objs))
else
obj-m				:= kdrv_demod.o
endif

$(info DEMOD build legacy $(INCLUDE_LGDBB_MODULE), ipc $(INCLUDE_LGDBB_IPC_MODULE))
$(info DEMOD objs $(kdrv_demod-objs))
$(info DEMOD flags $(kdrv_demod-CFLAGS))

