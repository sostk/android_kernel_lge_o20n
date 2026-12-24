/*
	SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
	Copyright(c) 2017 by LG Electronics Inc.

	This program is free software; you can redistribute it and/or
	modify it under the terms of the GNU General Public License
	version 2 as published by the Free Software Foundation.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
	GNU General Public License for more details.
*/

#include "adec_inter_buf_arm.h"
#include "audfw_drv.h"


static void ARM_DCache_Invalidate (void *_addr, unsigned int _length, void *_adap)
{
    ADEC_CACHE_INVALIDATE (_addr, _length);
    return;
}

static void ARM_DCache_Writeback (void *_addr, unsigned int _length, void *_adap)
{
    ADEC_CACHE_WRITEBACK (_addr, _length);
    return;
}

static unsigned char *ARM_Mem_Translator (unsigned char *_addr, void *_adap)
{
    return _addr;
}

static void ARM_DCache_Invalidate_for_Metadata (void *_addr, unsigned int _length, void *_adap)
{
    ADEC_CACHE_INVALIDATE (_addr, _length);
    return;
}

static void ARM_DCache_Writeback_for_Metadata (void *_addr, unsigned int _length, void *_adap)
{
    ADEC_CACHE_WRITEBACK (_addr, _length);
    return;
}

static unsigned char *ARM_Mem_Translator_for_Metadata (unsigned char *_addr, void *_adap)
{
    return _addr;
}

AUDFW_PROCESSOR_ADAP gArmWriterAdap = {
    ARM_DCache_Invalidate,
    ARM_DCache_Writeback,
    ARM_Mem_Translator
};

AUDFW_PROCESSOR_ADAP gArmWriterAdapForMetadata = {
    ARM_DCache_Invalidate_for_Metadata,
    ARM_DCache_Writeback_for_Metadata,
    ARM_Mem_Translator_for_Metadata
};
