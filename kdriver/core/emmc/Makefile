# SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
# Copyright(c) 2013 by LG Electronics Inc.

# This program is free software; you can redistribute it and/or
# modify it under the terms of the GNU General Public License
# version 2 as published by the Free Software Foundation.

# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
#                                                                              #
#   ---------------------------------------------------------------------------#
#                                                                              #
#	FILE NAME	:	makefile                                       #
#	VERSION		:	1.0                                            #
#	AUTHOR		:	ingyu.yang (ingyu.yang@lge.com                 #
#	DATE            :       2015.07.17                                     #
#	DESCRIPTION	:	Makefile for building emmc module                #
#******************************************************************************#
include $(KDRV_TOP_DIR)/modules.mk
include $(pwd)
LOCAL_PATH := $(call my-dir)
emmc_MODULE			:= emmc

# TODO: define your driver source file
#-------------------------------------------------------------------------------

kdrv_emmc-objs		:= emmc_cfg.o
kdrv_emmc-objs		+= emmc_drv.o
kdrv_emmc-objs		+= emmc_core.o
kdrv_emmc-objs		+= emmc_proc.o
ifeq ($(INCLUDE_M17_CHIP_KDRV), YES)
kdrv_emmc-objs            += ../../chip/m17/emmc/emmc_m17_proc.o
kdrv_emmc-objs            += ../../chip/m17/emmc/emmc_m17_func.o
endif
ifeq ($(INCLUDE_M19_CHIP_KDRV), YES)
kdrv_emmc-objs            += ../../chip/m19/emmc/emmc_m19_proc.o
kdrv_emmc-objs            += ../../chip/m19/emmc/emmc_m19_func.o
endif
ifeq ($(INCLUDE_O18_CHIP_KDRV), YES)
kdrv_emmc-objs            += ../../chip/o18/emmc/emmc_o18_proc.o
kdrv_emmc-objs            += ../../chip/o18/emmc/emmc_o18_func.o
endif
ifeq ($(INCLUDE_O20_CHIP_KDRV), YES)
kdrv_emmc-objs            += ../../chip/o20/emmc/emmc_o20_proc.o
kdrv_emmc-objs            += ../../chip/o20/emmc/emmc_o20_func.o
endif
#-------
#-------------------------------------------------------------------------------
# TODO: define your driver specific CFLAGS
#-------------------------------------------------------------------------------
kdrv_emmc-CFLAGS	+= -I./
kdrv_emmc-CFLAGS	+=
kdrv_emmc-CFLAGS	+=
kdrv_emmc-ASFLAGS	+= -I./

#-------------------------------------------------------------------------------
# DO NOT change the below part
#-------------------------------------------------------------------------------
EXTRA_CFLAGS		+= $(kdrv_emmc-CFLAGS)
EXTRA_CFLAGS		+= $(kdrv_emmc-ASFLAGS)
EXTRA_CFLAGS		+= -I./

ifeq ($(KDRV_GLOBAL_LINK), YES)
# KDRV_MODULE_OBJS is used for KDRV_GLOBAL_LINK mode
KDRV_MODULE_OBJS	+= $(addprefix $(emmc_MODULE)/,$(kdrv_emmc-objs))
else
obj-m				:= kdrv_emmc.o
endif
