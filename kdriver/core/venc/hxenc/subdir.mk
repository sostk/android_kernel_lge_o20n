#******************************************************************************#
#   SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA                          #
#   Copyright(c) 2013 by LG Electronics Inc.                                   #
#                                                                              #
#   This program is free software; you can redistribute it and/or              #
#   modify it under the terms of the GNU General Public License                #
#   version 2 as published by the Free Software Foundation.                    #
#                                                                              #
#   This program is distributed in the hope that it will be useful,            #
#   but WITHOUT ANY WARRANTY; without even the implied warranty of             #
#   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the              #
#   GNU General Public License for more details.                               #
#                                                                              #
#   ---------------------------------------------------------------------------#
#                                                                              #
#    FILE NAME   :    subdir.mk                                                #
#    VERSION     :    1.0                                                      #
#    AUTHOR      :    jaeseop.so (jaeseop.so@lge.com)                          #
#    DATE        :    2011.08.14                                               #
#    DESCRIPTION :    Makefile for building venc module                        #
#******************************************************************************#

#-------------------------------------------------------------------------------
# TODO: define your driver source file
#-------------------------------------------------------------------------------

kdrv_venc-objs          += hxenc/h1encode_wrapper.o
kdrv_venc-objs          += hxenc/h1encode_ctrl.o
kdrv_venc-objs          += hxenc/h1encode.o
kdrv_venc-objs          += hxenc/h1encode_h264.o
kdrv_venc-objs          += hxenc/h1encode_vp8.o
kdrv_venc-objs          += hxenc/h1encode_aui.o
kdrv_venc-objs          += hxenc/hx280enc.o
kdrv_venc-objs          += hxenc/memalloc.o

#-------------------------------------------------------------------------------
# TODO: define your driver specific CFLAGS
#-------------------------------------------------------------------------------

