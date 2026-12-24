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
 *  @file adec_mem_if.c
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-11-19
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC
 *  @{
 */

#include "adec_mem_if.h"
#include "adec_common.h"
#include "adec_debug_index.h"
#include "adec_debug.h"
#include "common/adec_hal.h"
#include "common/link.h"

#include "common/log.h"

logm_define (com_memif, log_level_noti);

#define trace(fmt,args...)      logm_trace(com_memif,fmt,##args)
#define debug(fmt,args...)      logm_debug(com_memif,fmt,##args)
#define info(fmt,args...)       logm_info(com_memif,fmt,##args)
#define noti(fmt,args...)       logm_noti(com_memif,fmt,##args)
#define error(fmt,args...)      logm_error(com_memif,fmt,##args)

#define ALLOC_TAG   (('M' << 8) | ('E' << 16) | ('M' << 24))
#define ALLOC_GUARD_TAG (('C' << 8) | ('H' << 16) | ('K' << 24))

#define ADEC_CNST_ALIGN_BYTE            8
#define ADEC_CNST_ALIGN_MASK            (~(ADEC_CNST_ALIGN_BYTE - 1))

#ifdef _XTENSA
#define message(fmt,args...)    IPC_WriteDebug((void*)gDebugPrintRemoteDbgIpc,1,0,IPC_DEBUG_ERROR,fmt,##args)
extern int dump_backtrace (unsigned long *sp);
#define show_backtrace()        dump_backtrace(NULL)
#define irq_save()              HAL_IRQ_Save()
#define irq_restore(s)          HAL_IRQ_Restore(s)
#else
#define message(fmt,args...)    noti(fmt,##args)
#define show_backtrace()        do{}while(0)
#define irq_save()              (0)
#define irq_restore(s)          do{}while(0)
#endif

typedef struct _AdecAllocBlock
{
    struct link link;

    const char *file_name;
    unsigned int file_line;
    unsigned int size;
    unsigned int tag;
} AdecAllocBlock;

typedef struct _AdecMemRegion
{
    struct link link;

    unsigned char *start_addr;
    unsigned int mem_size;
} AdecMemRegion;

static unsigned int gAllocSize;
static unsigned int gAllocCnt;

/* link of AdecMemRegion */
static struct link region_link = LINK_INITIALIZER (region_link);

/* link of AdecAllocBlock */
static struct link alloc_link = LINK_INITIALIZER (alloc_link);

static int mCount;

void *AdecMem_Alloc_Check (AdecMemStat _stat, unsigned int _size, const char *_file,
    unsigned int _line)
{
    void *alloc_ptr = NULL;

    alloc_ptr = (void *) __STD_MALLOC (_size);
    if (alloc_ptr == NULL)
    {
        error ("no mem. size %d, from %s:%d\n", _size, _file, _line);
        show_backtrace ();
        HAL_DSPRequestReset (0);        // 0: Malloc Fail, 1:RB_Tree Fail, 2:Notification Fail

        return NULL;
    }

    mCount++;

    //debug("[%4d] : [0x%x][%d]\n", mCount, alloc_ptr, _size);

    return alloc_ptr;
}

void AdecMem_Free_Check (AdecMemStat _stat, void *_ptr)
{
    if (_ptr == NULL)
    {
        //debug("NULL pointer...!!!\n");
        return;
    }

    __STD_FREE (_ptr);

    mCount--;

    //debug("[%4d] : [0x%x]\n", mCount, _ptr);

    return;
}

void *AdecMem_Alloc (AdecMemStat _stat, unsigned int _size, const char *_file, unsigned int _line)
{
    AdecAllocBlock *block;
    unsigned int *chk_byte;
    int alloc_size;
    unsigned long flag;

    _size = (_size + ADEC_CNST_ALIGN_BYTE - 1) & ADEC_CNST_ALIGN_MASK;
    alloc_size = _size + sizeof (AdecAllocBlock) + 8;

    block = (AdecAllocBlock *) __STD_MALLOC (alloc_size);

    if (block == NULL)
    {
        error ("Fail to allocation memory , size %d, %s:%d\n", _size, _file, _line);
        show_backtrace ();
        return NULL;
    }

    flag = irq_save ();

    block->file_line = _line;
    block->file_name = _file;
    block->size = _size;
    block->tag = ALLOC_TAG;
    link_add_tail (&alloc_link, &block->link);

    gAllocSize += _size;
    gAllocCnt++;

    chk_byte = (unsigned int *) (((unsigned char *) &block[1]) + _size);
    chk_byte[0] = ALLOC_GUARD_TAG;
    chk_byte[1] = ALLOC_GUARD_TAG;

    irq_restore (flag);

    debug ("New mem block allocated 0x%p - %d, total %d - %d blocks\n",
        (unsigned char *) (&block[1]), _size, gAllocSize, gAllocCnt);

    return (void *) (&block[1]);
}

void AdecMem_Free (AdecMemStat _stat, void *_ptr)
{
    AdecAllocBlock *block;
    unsigned int *chk_byte;
    unsigned long flag;

    block = (AdecAllocBlock *) _ptr;
    block--;

    if (block->tag != ALLOC_TAG)
    {
        error ("Unexpected tag - 0x%08X\n", block->tag);
        show_backtrace ();
        return;
    }

    chk_byte = (unsigned int *) (((unsigned char *) _ptr) + block->size);

    if (chk_byte[0] != ALLOC_GUARD_TAG || chk_byte[1] != ALLOC_GUARD_TAG)
    {
        error ("Memory corruption at the end of the block. Allocaded at %s:%d\n",
            block->file_name, block->file_line);
        error ("%p : %08X %08X\n", chk_byte, chk_byte[0], chk_byte[1]);
        show_backtrace ();
    }

    flag = irq_save ();

    link_del (&block->link);
    block->tag = 0;

    gAllocCnt--;
    gAllocSize -= block->size;

    irq_restore (flag);

    debug ("Freed memory block 0x%p - %d, total %d - %d blocks\n",
        (unsigned char *) (&block[1]), block->size, gAllocSize, gAllocCnt);

    __STD_FREE (block);

    return;
}

/* returns
 * 1 : access okey
 * 0 : invalid access
 */
static ADEC_INLINE int _AdecMem_CheckRegion (void *_ptr, int _size)
{
    AdecMemRegion *cur;
    AdecAllocBlock *block;
    unsigned char *start;
    unsigned char *end;
    unsigned long flag;

    flag = irq_save ();

    /* donot check when no region registered */
    if (link_empty (&region_link))
    {
        irq_restore (flag);
        return 1;
    }

    start = (unsigned char *) _ptr;
    end = start + _size;

    each_link_entry (cur, &region_link, link)
    {
        if (start >= cur->start_addr && end <= cur->start_addr + cur->mem_size)
        {
            irq_restore (flag);
            return 1;
        }
    }

    each_link_entry (block, &alloc_link, link)
    {
        if (start >= (unsigned char *) &block[1] &&
            end <= (unsigned char *) &block[1] + block->size)
        {
            irq_restore (flag);
            return 1;
        }
    }

    irq_restore (flag);
    return 0;
}

void *AdecMem_Set (AdecMemStat _stat, void *_ptr, int value, unsigned int _size, const char *_file,
    unsigned int _line)
{
    int result;

    result = _AdecMem_CheckRegion (_ptr, _size);

    if (result == 0)
    {
        error ("Invalid access %p - %d, (%d)%s\n", _ptr, _size, _line, _file);
        show_backtrace ();
        return NULL;
    }

    return __STD_MEMSET (_ptr, value, _size);
}

void *AdecMem_Copy (AdecMemStat _stat, void *_dst, void *_src, unsigned int _size,
    const char *_file, unsigned int _line)
{
    int result;

    result = _AdecMem_CheckRegion (_dst, _size);
    if (result == 0)
    {
        error ("Invalid dst access %p - %d, (%d)%s\n", _dst, _size, _line, _file);
        show_backtrace ();
        return NULL;
    }

    result = _AdecMem_CheckRegion (_src, _size);
    if (result == 0)
    {
        error ("Invalid src access %p - %d, (%d)%s\n", _src, _size, _line, _file);
        show_backtrace ();
        return NULL;
    }

    return __STD_MEMCPY (_dst, _src, _size);
}

void *AdecMem_Move (AdecMemStat _stat, void *_dst, void *_src, unsigned int _size,
    const char *_file, unsigned int _line)
{
    int result;

    result = _AdecMem_CheckRegion (_dst, _size);
    if (result == 0)
    {
        error ("Invalid dst access %p - %d, (%d)%s\n", _dst, _size, _line, _file);
        show_backtrace ();
        return NULL;
    }

    result = _AdecMem_CheckRegion (_src, _size);
    if (result == 0)
    {
        error ("Invalid src access %p - %d, (%d)%s\n", _src, _size, _line, _file);
        show_backtrace ();
        return NULL;
    }

    return __STD_MEMMOVE (_dst, _src, _size);
}

unsigned int AdecMem_GetAllocationSize (void)
{
    return gAllocSize;
}

unsigned int AdecMem_GetAllocationCnt (void)
{
    return gAllocCnt;
}

void AdecMem_Print (MemNodePrint _print_func)
{
    AdecAllocBlock *blk;
    unsigned int cnt = 0;
    unsigned long flag;

    flag = irq_save ();

    each_link_entry (blk, &alloc_link, link)
    {
        if (blk->tag != ALLOC_TAG)
        {
            unsigned int *tmp;

            error ("Memory Block Is Broken!!!\n");
            tmp = (unsigned int *) blk;

            error ("%p : %08X %08X %08X %08X\n", tmp, tmp[0], tmp[1], tmp[2], tmp[3]);
            error ("%p : %08X %08X %08X %08X\n", tmp + 4, tmp[4], tmp[5], tmp[6], tmp[7]);

            break;
        }
        cnt++;
        _print_func (blk->size, blk->file_name, blk->file_line);
    }

    irq_restore (flag);

    if (cnt != gAllocCnt)
    {
        error ("Missmatch : gAllocCnt = %d , actual cnt = %d\n", gAllocCnt, cnt);
    }
}

static void _Print_AllocList (int _size, const char *_file, int _line)
{
    message ("%4d - (%4d)%s\n", _size, _line, _file);
}

int AdecMem_Print2 (void)
{
    AdecMem_Print (_Print_AllocList);
    return 0;
}

int check_alloc_heap (void)
{
    char buf[18 * 4 + 16];
    int len, cnt, print_cnt;
    unsigned int alloc_size;
    AdecAllocBlock *blk;
    unsigned long flag;

    flag = irq_save ();

    len = cnt = print_cnt = 0;
    alloc_size = 0;
    each_link_entry (blk, &alloc_link, link)
    {
        unsigned int *chk_byte;

        if (blk->tag != ALLOC_TAG)
        {
            unsigned int *tmp;

            error ("Memory Block Is Broken!!!\n");
            tmp = (unsigned int *) blk;

            error ("%p : %08X %08X %08X %08X\n", tmp, tmp[0], tmp[1], tmp[2], tmp[3]);
            error ("%p : %08X %08X %08X %08X\n", tmp + 4, tmp[4], tmp[5], tmp[6], tmp[7]);

            break;
        }

        chk_byte = (unsigned int *) (((unsigned char *) &blk[1]) + blk->size);
        if (chk_byte[0] != ALLOC_GUARD_TAG || chk_byte[1] != ALLOC_GUARD_TAG)
        {
            error ("At the end of %dth(Total %d) block is corrupted!!! Allocated at %s:%d\n",
                cnt, gAllocCnt, blk->file_name, blk->file_line);
            error ("%p : %08X %08X\n", chk_byte, chk_byte[0], chk_byte[1]);
        }

        len += sprintf (buf + len, " %p(%05x)", blk + 1, blk->size);
        cnt++;
        alloc_size += blk->size;

        if (cnt == 4)
        {
            message ("%4d : %s\n", print_cnt, buf);
            cnt = len = 0;
            print_cnt += 4;
        }
    }

    irq_restore (flag);
    if (cnt)
        message ("%4d : %s\n", print_cnt, buf);

    message ("alloc          : %d(0x%x)\n", alloc_size, alloc_size);
    message ("non monitored alloc : %d\n", mCount);

    return 0;
}

int AdecMem_Validate (void)
{
    AdecAllocBlock *blk;
    unsigned int *chk_byte;
    int cnt = 0;
    unsigned long flag;

    flag = irq_save ();

    each_link_entry (blk, &alloc_link, link)
    {
        cnt++;
        if (blk->tag != ALLOC_TAG)
        {
            unsigned int *tmp;
            error ("%dth(Total %d) block is broken!!!\n", cnt, gAllocCnt);
            tmp = (unsigned int *) blk;

            error ("%p : %08X %08X %08X %08X\n", tmp, tmp[0], tmp[1], tmp[2], tmp[3]);
            error ("%p : %08X %08X %08X %08X\n", tmp + 4, tmp[4], tmp[5], tmp[6], tmp[7]);
            irq_restore (flag);
            return cnt;
        }

        chk_byte = (unsigned int *) (((unsigned char *) &blk[1]) + blk->size);

        if (chk_byte[0] != ALLOC_GUARD_TAG || chk_byte[1] != ALLOC_GUARD_TAG)
        {
            error ("At the end of %dth(Total %d) block is corrupted!!! Allocated at %s:%d\n",
                cnt, gAllocCnt, blk->file_name, blk->file_line);
            error ("%p : %08X %08X\n", chk_byte, chk_byte[0], chk_byte[1]);
        }
    }

    irq_restore (flag);

    return 0;
}

AdecMemStat AdecMem_Create (void)
{
    return NULL;
}

void AdecMem_Terminate (void *_stat)
{
}

void AdecMem_AddRegion (AdecMemStat _stat, void *_ptr, int _size)
{
    AdecMemRegion *cur;
    unsigned long flag;

    if (_size < 0)
    {
        _ptr = (unsigned char *) _ptr + _size;
        _size = -_size;
    }

    if (_size == 0)
    {
        return;
    }

    cur = __STD_MALLOC (sizeof (*cur));
    if (!cur)
    {
        error ("no mem\n");
        return;
    }

    flag = irq_save ();

    cur->start_addr = _ptr;
    cur->mem_size = _size;
    link_add_tail (&region_link, &cur->link);

    irq_restore (flag);
}

void AdecMem_SetDefaultStat (AdecMemStat _stat)
{
}

AdecMemStat AdecMem_GetDefaultStat (void)
{
    return (AdecMemStat) NULL;
}

/** @} */
