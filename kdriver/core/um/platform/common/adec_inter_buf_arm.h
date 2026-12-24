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

#ifndef _ADEC_INTER_BUF_ARM_H_
#define _ADEC_INTER_BUF_ARM_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "buffer/adec_common_buf.h"

typedef struct
{
    PFN_ADEC_CACHE_CONTROL      pfnInvalidate;
    PFN_ADEC_CACHE_CONTROL      pfnWriteback;
    PFN_ADEC_ADDR_TRANSLATOR    pfnAddrTrans;
}AUDFW_PROCESSOR_ADAP;

extern AUDFW_PROCESSOR_ADAP gArmWriterAdap;
extern AUDFW_PROCESSOR_ADAP gArmWriterAdapForMetadata;

#ifdef __cplusplus
}
#endif


#endif
