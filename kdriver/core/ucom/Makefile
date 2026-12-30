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
#	DATE            :       2009.12.30                                     #
#	DESCRIPTION	:	Makefile for building ucom module                #
#******************************************************************************#
include $(KDRV_TOP_DIR)/modules.mk
include $(pwd)
LOCAL_PATH := $(call my-dir)
ucom_MODULE			:= ucom

# TODO: define your driver source file
#-------------------------------------------------------------------------------

kdrv_ucom-objs		:= ucom_cfg.o
kdrv_ucom-objs		+= ucom_drv.o
kdrv_ucom-objs		+= ucom_proc.o
kdrv_ucom-objs		+= ucom_core.o

ifeq ($(INCLUDE_O20_CHIP_KDRV), YES)
kdrv_ucom-objs            += ../../chip/o20/ucom/ucom_o20_main.o
kdrv_ucom-objs            += ../../chip/o20/ucom/ucom_o20_poll.o
kdrv_ucom-objs            += ../../chip/o20/ucom/ucom_o20_standby.o
kdrv_ucom-objs            += ../../chip/o20/ucom/ucom_o20_panel.o
kdrv_ucom-objs            += ../../chip/o20/ucom/ucom_o20_proc.o
kdrv_ucom-objs            += ../../chip/o20/ucom/ucom_o20_func.o
endif

ifeq ($(INCLUDE_E60_CHIP_KDRV), YES)
kdrv_ucom-objs            += ../../chip/e60/ucom/ucom_e60_main.o
kdrv_ucom-objs            += ../../chip/e60/ucom/ucom_e60_proc.o
kdrv_ucom-objs            += ../../chip/e60/ucom/ucom_e60_func.o
endif
#-------------------------------------------------------------------------------
# TODO: define your driver specific CFLAGS
#-------------------------------------------------------------------------------
kdrv_ucom-CFLAGS	+= -I./
kdrv_ucom-CFLAGS	+=
kdrv_ucom-CFLAGS	+=
kdrv_ucom-ASFLAGS	+= -I./

#-------------------------------------------------------------------------------
# DO NOT change the below part
#-------------------------------------------------------------------------------
EXTRA_CFLAGS		+= $(kdrv_ucom-CFLAGS)
EXTRA_CFLAGS		+= $(kdrv_ucom-ASFLAGS)
EXTRA_CFLAGS		+= -I./

ifeq ($(KDRV_GLOBAL_LINK), YES)
# KDRV_MODULE_OBJS is used for KDRV_GLOBAL_LINK mode
KDRV_MODULE_OBJS	+= $(addprefix $(ucom_MODULE)/,$(kdrv_ucom-objs))
else
obj-m				:= kdrv_ucom.o
endif
