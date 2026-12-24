/*
 * Copyright (c) 2017 by SIC Lab. LG Electronics Inc.
 *
 * This program or software including the accompanying associated documentation
 * (“Software”) is the proprietary software of LG Electronics Inc. and or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate written license agreement between you
 * and LG Electronics Inc. (“Authorized License”). Except as set forth in an
 * Authorized License, LG Electronics Inc. grants no license (express or implied),
 * rights to use, or waiver of any kind with respect to the Software, and LG
 * Electronics Inc. expressly reserves all rights in and to the Software and all
 * intellectual property therein. If you have no Authorized License, then you have
 * no rights to use the Software in any ways, and should immediately notify LG
 * Electronics Inc. and discontinue all use of the Software.
 *
 * Alternatively, this file may be used under the terms of the GNU
 * General Public License version 2.0 as published by the Free Software
 * Foundation and appearing in the file LICENSE.GPL included in the
 * packaging of this file.  Please review the following information to
 * ensure the GNU General Public License version 2.0 requirements will be
 * met: https://www.gnu.org/licenses/old-licenses/gpl-2.0.html
 */

#ifndef _ADEC_COMMON_BUF_H_
#define _ADEC_COMMON_BUF_H_

#include "common/adec_config.h"

typedef struct _ADEC_COMMON_BUF_STATUS_T
{
    // Status Variable
    int                     indexAllocated;
    int                     readOffset;
    int                     writeOffset;
    short                   readIndex;
    short                   writeIndex;

    int                     written;
    int                     passed;
    int                     repeat_count;
}ADEC_COMMON_BUF_STATUS_T;

#include "buffer/adec_au_info.h"

typedef struct _ADEC_COM_BUF_AU_INFO_T
{
    ADEC_AU_INFO_T          base;
    int                     bufOffset;
    int                     __not_used;
}ADEC_COM_BUF_AU_INFO_T;

struct _ADEC_COMMON_BUF_T
{
    // Characteristic Variable
    int                     maxSize;
    int                     accessSize;
    int                     maxIndex;

// Use Repeat
// This option effects on the size of structure
// All platforms, share memory using inter buffer, use same option.
#define ADEC_OPT_BUF_USE_REPEAT         1

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    // Repeat support
    int                     repeatCnt;
    int                     repeatStartOffset;
    int                     repeatEndOffset;
    int                     repeatLength;
    int                     repeatStartIndex;
    int                     repeatEndIndex;
    int                     repeatIndexCnt;
#endif

// Use Rewind
// This option effects on the size of structure
// All platforms, share memory using inter buffer, use same option.
#define ADEC_OPT_BUF_USE_REWIND         0

#if (ADEC_OPT_BUF_USE_REWIND == 1)
    // Rewind support
    int                     totalConsumed;
    int                     totalIndex;
#endif

    ADEC_COM_BUF_AU_INFO_T  indexTable[1];
};
typedef struct _ADEC_COMMON_BUF_T ADEC_COMMON_BUF_T;

#include "buffer/adec_buf.h"
#include "common/adec_common.h"
#include "common/adec_processor_adap.h"


//=============================================================================
// Caution
//=============================================================================
// Do not use bellow functions directly.
// Please use ADEC_BUF_T implementations such as ADEC_INTERNAL_BUF_T.
//-----------------------------------------------------------------------------

int CommonBuffer_GetStructSize(int _indexCount);

int CommonBuffer_GetStatusStructSize(void);

int CommonBuffer_Create(
    int _bufferSize,
    int _maxAuSize,
    int _indexCount,
    struct _ADEC_BUF_T *buf);

int CommonBuffer_Create2(
    int au_size,
    int au_count,
    struct _ADEC_BUF_T *buf);

int CommonBuffer_Init(struct _ADEC_BUF_T *buf);

int CommonBuffer_GetFreeSize(
    struct _ADEC_BUF_T *buf)
ADEC_SECT_IRAM0_TEXT;

int CommonBuffer_GetPassSize(ADEC_COMMON_BUF_STATUS_T *_status);

int CommonBuffer_GetUsedSize(
    struct _ADEC_BUF_T *buf)
ADEC_SECT_IRAM0_TEXT;

int CommonBuffer_GetAuCnt(
    struct _ADEC_BUF_T *buf);

int CommonBuffer_GetMaxSize(
    struct _ADEC_BUF_T *buf);

int CommonBuffer_GetMaxAu(
    struct _ADEC_BUF_T *buf);

int CommonBuffer_GetMaxAuLength(
    struct _ADEC_BUF_T *buf);

void *CommonBuffer_GetBaseAddress(
    struct _ADEC_BUF_T *buf);

int CommonBuffer_CreateNewAu(
    ADEC_AU_INFO_T* _au,
    struct _ADEC_BUF_T *buf);

struct _ADEC_BUF_T;
void *CommonBuffer_RequestMem(
    ADEC_AU_INFO_T* _au,
    struct _ADEC_BUF_T* com_buf,
    unsigned int size);

int CommonBuffer_WriteData(
    unsigned char* _src,
    int _length,
    struct _ADEC_BUF_T *buf);

int CommonBuffer_WriteDataUser(
    unsigned char* _src,
    int _length,
    struct _ADEC_BUF_T *buf);

int CommonBuffer_FinishAu(
    struct _ADEC_BUF_T *buf);

int CommonBuffer_InsertAu(
    unsigned char* _src,
    int _length,
    ADEC_AU_INFO_T* _au,
    struct _ADEC_BUF_T *buf);

int CommonBuffer_InsertAuUser(
    unsigned char* _src,
    int _length,
    ADEC_AU_INFO_T* _au,
    struct _ADEC_BUF_T *buf);

int CommonBuffer_UpdateAu(
    ADEC_AU_INFO_T* _au,
    struct _ADEC_BUF_T *buf);

int CommonBuffer_GetAuInfo(
    int index,
    _OUT_ int* _offset,
    _OUT_ ADEC_AU_INFO_T* _au,
    struct _ADEC_BUF_T *buf);

int CommonBuffer_GetCurrentInfo(
    _OUT_ int* _offset,
    _OUT_ ADEC_AU_INFO_T* _au,
    struct _ADEC_BUF_T *buf);

int CommonBuffer_ReadData(
    _OUT_ unsigned char** _dst,
    _IN_OUT_ int* _size,
    _OUT_ int* _au_in_data,
    struct _ADEC_BUF_T *buf);

int CommonBuffer_FlushData(
    int* _size,
    struct _ADEC_BUF_T *buf);

int CommonBuffer_ReadAu(
    _OUT_ unsigned char** _dst,
    _OUT_ int* _size,
    _IN_OUT_ int* _au_cnt,
    struct _ADEC_BUF_T *buf);

int CommonBuffer_SetRepeat(
    _OUT_ int _cnt,
    struct _ADEC_BUF_T *buf);

int CommonBuffer_Ref(struct _ADEC_BUF_T* _buf);

int CommonBuffer_Unref(struct _ADEC_BUF_T* _buf);

#endif
