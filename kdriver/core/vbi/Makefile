
# SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
# Copyright(c) 2013 by LG Electronics Inc.

# This program is free software; you can redistribute it and/or
# modify it under the terms of the GNU General Public License
# version 2 as published by the Free Software Foundation.

# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.


#   ---------------------------------------------------------------------------#
#                                                                              #
#	FILE NAME	:	makefile                                                   #
#	VERSION		:	1.0                                                        #
#	AUTHOR		:	won.hur (won.hur@lge.com)
#	DATE        :	2012.04.18
#	DESCRIPTION	:	Makefile for building vbi module                           #
#******************************************************************************#
include $(KDRV_TOP_DIR)/modules.mk

vbi_MODULE			:= vbi

#-------------------------------------------------------------------------------
# TODO: define your driver source file
#-------------------------------------------------------------------------------
kdrv_vbi-objs		:= vbi_cfg.o
kdrv_vbi-objs		+= vbi_drv.o
kdrv_vbi-objs		+= vbi_proc.o
kdrv_vbi-objs		+= vbi_data.o
kdrv_vbi-objs		+= vbi_module.o
kdrv_vbi-objs		+= vbi_kwrap.o
kdrv_vbi-objs       += v4l2/v4l2_vbi.o

ifeq ($(INCLUDE_E60_CHIP_KDRV), YES)
kdrv_vbi-objs		+= ../../chip/e60/vbi/ttx_hw_e60a0.o
kdrv_vbi-objs		+= ../../chip/e60/vbi/cc_hw_e60a0.o
endif
ifeq ($(INCLUDE_O20_CHIP_KDRV), YES)
kdrv_vbi-objs		+= ../../chip/o20/vbi/ttx_hw_o20a0.o
kdrv_vbi-objs		+= ../../chip/o20/vbi/cc_hw_o20a0.o
endif
ifeq ($(INCLUDE_M19_CHIP_KDRV), YES)
kdrv_vbi-objs		+= ../../chip/m19/vbi/ttx_hw_m19a0.o
kdrv_vbi-objs		+= ../../chip/m19/vbi/cc_hw_m19a0.o
endif
ifeq ($(INCLUDE_O18_CHIP_KDRV), YES)
kdrv_vbi-objs		+= ../../chip/o18/vbi/ttx_hw_o18a0.o
kdrv_vbi-objs		+= ../../chip/o18/vbi/cc_hw_o18a0.o
endif
#-------------------------------------------------------------------------------
# TODO: define your driver specific CFLAGS
#-------------------------------------------------------------------------------
kdrv_vbi-CFLAGS	+= -DUSE_V4L2_VBI
kdrv_vbi-CFLAGS	+=
kdrv_vbi-CFLAGS	+=

#-------------------------------------------------------------------------------
# DO NOT change the below part
#-------------------------------------------------------------------------------
EXTRA_CFLAGS		+= $(kdrv_vbi-CFLAGS)

ifeq ($(KDRV_GLOBAL_LINK), YES)
# KDRV_MODULE_OBJS is used for KDRV_GLOBAL_LINK mode
KDRV_MODULE_OBJS	+= $(addprefix $(vbi_MODULE)/,$(kdrv_vbi-objs))
else
obj-m				:= kdrv_vbi.o
endif
