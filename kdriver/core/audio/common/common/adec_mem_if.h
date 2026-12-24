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


/**
 *  @file adec_mem_if.h
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-03-15
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC_COMMON
 *  @{
 */

/******************************************************************************
  Header File Guarder
 ******************************************************************************/
#ifndef __ADEC_MEM_IF_H__
#define __ADEC_MEM_IF_H__

typedef void* AdecMemStat;

typedef void (*MemNodePrint)(int _size, const char *_file, int _line);

void *AdecMem_Alloc_Check(AdecMemStat _stat, unsigned int _size, const char *_file, unsigned int _line);
void AdecMem_Free_Check(AdecMemStat _stat, void* _ptr);
void *AdecMem_Alloc(AdecMemStat _stat, unsigned int _size, const char *_file, unsigned int _line);
void AdecMem_Free(AdecMemStat _stat, void* _ptr);
void *AdecMem_Set(AdecMemStat _stat, void* _ptr, int value, unsigned int _size, const char *_file, unsigned int _line);
void *AdecMem_Copy(AdecMemStat _stat, void* _dst, void* _src, unsigned int _size, const char *_file, unsigned int _line);
void *AdecMem_Move(AdecMemStat _stat, void *_dst, void *_src, unsigned int _size, const char *_file, unsigned int _line);

unsigned int AdecMem_GetAllocationSize(void);
unsigned int AdecMem_GetAllocationCnt(void);
void AdecMem_Print(MemNodePrint _print_func);
int AdecMem_Validate(void);

AdecMemStat AdecMem_Create(void);
void AdecMem_Terminate(void *_stat);
void AdecMem_AddRegion(AdecMemStat _stat, void *_ptr, int _size);
void AdecMem_SetDefaultStat(AdecMemStat _stat);
AdecMemStat AdecMem_GetDefaultStat(void);

#if defined(_USE_MEM_STAT) && (_USE_MEM_STAT == 1)
#define ADEC_MALLOC(__MEM, __SIZE, __TYPE)      ((__TYPE*)AdecMem_Alloc(__MEM, __SIZE, __FILE__, __LINE__))
#define ADEC_FREE(__MEM, __PTR)                 (AdecMem_Free(__MEM, __PTR))
#define ADEC_MEMSET(__MEM, __DST, __VAL, __LEN) (AdecMem_Set(__MEM, __DST, __VAL, __LEN, __FILE__, __LINE__))
#define ADEC_MEMCPY(__MEM, __DST, __SRC, __LEN) (AdecMem_Copy(__MEM, __DST, __SRC, __LEN, __FILE__, __LINE__))
#define ADEC_MEMMOVE(__MEM, __DST, __SRC, __LEN) (AdecMem_Move(__MEM, __DST, __SRC, __LEN, __FILE__, __LINE__))
#else
#if 0//def _XTENSA
#define ADEC_MALLOC(__MEM, __SIZE, __TYPE)      ((__TYPE*)AdecMem_Alloc_Check(__MEM, __SIZE, __FILE__, __LINE__))
#define ADEC_FREE(__MEM, __PTR)                 (AdecMem_Free_Check(__MEM, __PTR))
#else
#define ADEC_MALLOC(__MEM, __SIZE, __TYPE)      ((__TYPE*)__STD_MALLOC(__SIZE))
#define ADEC_FREE(__MEM, __PTR)                 (__STD_FREE(__PTR))
#endif // #ifdef _XTENSA
#define ADEC_MEMSET(__MEM, __DST, __VAL, __LEN) (__STD_MEMSET(__DST,__VAL,__LEN))
#define ADEC_MEMCPY(__MEM, __DST, __SRC, __LEN) (__STD_MEMCPY(__DST,__SRC,__LEN))
#define ADEC_MEMMOVE(__MEM, __DST, __SRC, __LEN) (__STD_MEMMOVE(__DST, __SRC, __LEN))
#endif

#define ADEC_CALLOC(__MEM, __SIZE, __TYPE)      ({__TYPE *ret; ret=ADEC_MALLOC(__MEM, __SIZE, __TYPE); if(ret) ADEC_MEMSET(__MEM, ret, 0, __SIZE); ret; })
#define ADEC_MEMCMP(__MEM, __DST, __SRC, __LEN) (__STD_MEMCMP(__DST, __SRC, __LEN))

#endif


/** @} */
