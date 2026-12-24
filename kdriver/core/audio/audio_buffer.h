/*
    SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
    Copyright(c) 2013 by LG Electronics Inc.

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public License
    version 2 as published by the Free Software Foundation.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU General Public License for more details.
*/



/** @file
 *
 *  buffer interface header for audio device.
 *  buffer interface.
 *
 *  @author     jongsang.oh (jongsang.oh@lge.com)
 *  @version    1.0
 *  @date       2009.12.30
 *
 *  @addtogroup lg1152_adec
 *  @{
 */

#ifndef _AUDIO_BUFFER_H_
#define _AUDIO_BUFFER_H_

#include <linux/wait.h>

#include "common/adec_processor_adap.h"


#define AUDIO_CPB_MAX       2
#define AUDIO_DPB_MAX       2
#define AUDIO_MIX_MAX       8
#define AUDIO_CAP_MAX       5
#define AUDIO_IEC_MAX       2

// define audio buffer number
#define AUD_BUF_IF_REG_NUM              4

// define CPB / MPB / ENC / CAP buffer enumeration
#define CPB_MAX_ACCESS_SIZE             (20*1024)
#define MS12_CERTI_CPB_MAX_ACCESS_SIZE  (70*1024)
#define DPB_MAX_ACCESS_SIZE             (20*1024)
#define MPB_MAX_ACCESS_SIZE             (10*1024)
#define IEC_MAX_ACCESS_SIZE             (24*1024)
#define CAPB_MAX_ACCESS_SIZE            (20*1024)
#define MCB_MAX_ACCESS_SIZE             (48*1024)
#define PRB_MAX_ACCESS_SIZE             (20*1024)

#define CPB_AUI_INDEX_COUNT             (0x0400)    // 1024
#define DPB_AUI_INDEX_COUNT             (0x0400)    // 1024
#define MPB_AUI_INDEX_COUNT             (0x0400)    // 1024
#define IEC_AUI_INDEX_COUNT             (0x0400)    // 1024
#define CAPB_AUI_INDEX_COUNT            (0x0010)    // 16
#define MCB_AUI_INDEX_COUNT             (0x0020)    // 32
#define PRB_AUI_INDEX_COUNT             (0x0003)    // 10 > 3


typedef struct
{
    PFN_ADEC_CACHE_CONTROL      pfnInvalidate;
    PFN_ADEC_CACHE_CONTROL      pfnWriteback;
    PFN_ADEC_ADDR_TRANSLATOR    pfnAddrTrans;
}ARM_PROCESSOR_ADAP;

/**
 * AUDIO Buffer Index
 */
typedef enum {
    AUD_BUFFER_NONE,
    AUD_BUFFER_CPB_0,
    AUD_BUFFER_CPB_1,
    AUD_BUFFER_DPB_0,
    AUD_BUFFER_DPB_1,
    AUD_BUFFER_MPB_0,
    AUD_BUFFER_MPB_1,
    AUD_BUFFER_MPB_2,
    AUD_BUFFER_MPB_3,
    AUD_BUFFER_MPB_4,
    AUD_BUFFER_MPB_5,
    AUD_BUFFER_MPB_6,
    AUD_BUFFER_MPB_7,
    AUD_BUFFER_IEC_0,
    AUD_BUFFER_IEC_1,
    AUD_BUFFER_CAPB_0,  // capture buffer
    AUD_BUFFER_CAPB_1,  // capture buffer
    AUD_BUFFER_CAPB_2,  // capture buffer
    AUD_BUFFER_CAPB_3,  // capture buffer
    AUD_BUFFER_CAPB_4,  // capture buffer
//  AUD_BUFFER_CAPB_5,  // capture buffer, cap5_memory_size = 0(audio_cfg.c)
//  AUD_BUFFER_CAPB_6,  // capture buffer, cap6_memory_size = 0(audio_cfg.c)
//  AUD_BUFFER_CAPB_7,  // capture buffer, cap7_memory_size = 0(audio_cfg.c)
    AUD_BUFFER_ENC_0,
    AUD_BUFFER_PRB_0,
    AUD_BUFFER_MAX,
} AUD_BUFFER_T;

/**
 * AUDIO Buffer Type
 */
enum aud_buffer_type {
    AUD_BUFFER_TYPE_NONE,   // None buffer
    AUD_BUFFER_TYPE_CPB,    // Coded PCM buffer
    AUD_BUFFER_TYPE_DPB,    // Decoded PCM buffer
    AUD_BUFFER_TYPE_MPB,    // Mixed PCM buffer
    AUD_BUFFER_TYPE_IEC,    // IEC buffer
    AUD_BUFFER_TYPE_CAPB,   // capture buffer
    AUD_BUFFER_TYPE_ENC,    // encode buffer
    AUD_BUFFER_TYPE_PRB,    // PCM renderer buffer
    AUD_BUFFER_TYPE_MAX,
};
typedef enum aud_buffer_type AUD_BUFFER_TYPE_T;

/**
AUDIO MIX Memory Map configuration.
*/
struct aud_dev_info;
struct aud_buf_cfg
{
    struct list_head shared_buffer_list;

    struct _ADEC_BUF_T  *buf;
    void                *pMemVirBase;
    char                MemName[8];
    phys_addr_t MemPhyBase;
    UINT32              MemSize;
    unsigned int buffer_offset;
    AUD_BUFFER_TYPE_T   bufType;
    ARM_PROCESSOR_ADAP Adap;

    enum buf_poll
    {
        poll_no,
        poll_out,
        poll_in,
    } poll;
    struct aud_dev_info *dev_info;
    struct work_struct *updated_work;
    unsigned int mod_out, mod_in;
};
typedef struct aud_buf_cfg LX_AUD_BUF_MEM_CFG_S_T;

void *aud_phybuf_search (unsigned int offset, phys_addr_t *phys, unsigned int *size);

void ADEC_ARM_Create_Interbuf_Writer(void);
void ADEC_ARM_Create_Interbuf_Reader(void);

LX_AUD_BUF_MEM_CFG_S_T* AUDIO_AllocBufferCfg(AUD_BUFFER_TYPE_T bufType,
        unsigned int mod_out, unsigned int mod_in);
void AUDIO_FreeBufferCfg(LX_AUD_BUF_MEM_CFG_S_T*pBufCfg);
void AUDIO_BufferCfgTrigger (LX_AUD_BUF_MEM_CFG_S_T *buf_cfg);

struct _ADEC_BUF_T *AUDIO_SearchBufferWriter (struct aud_dev_info *info, bool out_port);
struct _ADEC_BUF_T *AUDIO_SearchBufferMonitor (struct aud_dev_info *info, bool out_port);

void AUDIO_ShowIoremap( void );
void AUDIO_ShowMemoryDump( LX_AUD_DEBUG_MEM_DUMP_T *pMemDump );


#endif /* _AUDIO_BUFFER_H_ */
