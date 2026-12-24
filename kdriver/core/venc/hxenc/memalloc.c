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

/*-----------------------------------------------------------------------------
	Control Constants
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	File Inclusions
-----------------------------------------------------------------------------*/
//#include <asm/io.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/slab.h>
//#include <linux/ioport.h>
#include <linux/list.h>

#include "os_util.h"
#include "venc_drv.h"
#include "venc_cfg.h"
#include "hma_alloc.h"

/*-----------------------------------------------------------------------------
	Constant Definitions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Macro Definitions
-----------------------------------------------------------------------------*/
#ifndef MROUND
#define MROUND(number, multiple)                                               \
	((((number) / (multiple)) + (((number) % (multiple)) ? 1 : 0)) * (multiple))
#endif
#ifndef MIN
#define MIN(a, b) ((a) <= (b) ? (a) : (b))
#endif

#ifndef MAX
#define MAX(a, b) ((a) >= (b) ? (a) : (b))
#endif

#define _MB_(_sz) ((_sz) >> 20)
#define _KB_(_sz) ((_sz) > 1024) ? (((_sz) >> 10) & 0x3ff) : ((_sz) ? 1 : 0)

/*-----------------------------------------------------------------------------
	Type Definitions
-----------------------------------------------------------------------------*/
typedef struct {
	UINT32 base;
	UINT32 size;
	UINT32 request;

	char name[9];

	struct list_head list;
} MEMALLOC_LIST_T;

typedef struct {
	char *const pool_name;
	struct list_head *mem_list;
	spinlock_t spinlock;

	UINT32 base;
	UINT32 size;
} MEMALLOC_STATUS_T;

/*-----------------------------------------------------------------------------
	External Function Prototype Declarations
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	External Variables
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	global Functions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	global Variables
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Static Function Prototypes Declarations
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Static Variables
-----------------------------------------------------------------------------*/

static MEMALLOC_STATUS_T memalloc_status[2] = {
	[0] =
			{
					.pool_name = "venc0",
			},

	[1] =
			{
					.pool_name = "venc1",
			},
};

/*========================================================================================
	Implementation Group
========================================================================================*/

int MemallocGetBuffer(UINT32 id, UINT32 size, UINT32 *pAddr, char *name)
{
	UINT32 addr = 0;

	if (id > gpstVencConfig->num_device) {
		VENC_ERROR("Can't open #%d\n", id);
		return RET_ERROR;
	}

	if (pAddr == NULL) {
		return RET_INVALID_PARAMS;
	}

	addr = hma_alloc_user("venc0", MROUND(size, 0x1000),
						  0x1000, name); // 12bit aligned (4Kbyte)
	VENC_INFO("hma alloc addr 0x%x, size 0x%08x (0x%08x), %s\n", addr,
			  MROUND(size, 0x1000), size, name);

	if (addr == 0)
		return RET_ERROR;

	*pAddr = addr;

	return RET_OK;
}

EXPORT_SYMBOL(MemallocGetBuffer);

int MemallocFreeBuffer(UINT32 id, UINT32 addr)
{
	if (id > gpstVencConfig->num_device) {
		VENC_ERROR("Can't open #%d\n", id);
		return RET_ERROR;
	}

	VENC_INFO("hma free addr 0x%x\n", addr);
	hma_free(memalloc_status[id].pool_name, addr);

	return RET_OK;
}

EXPORT_SYMBOL(MemallocFreeBuffer);

int MemallocReadStatus(char *buffer)
{
	int len = 0;
	int i = 0;

	for (i = 0; i < gpstVencConfig->num_device; i++) {
		int index = 0;
		struct list_head *pos = NULL;
		struct list_head *list = NULL;

		UINT32 used_base = ~0;
		UINT32 used_end = 0;
		UINT32 used_size = 0;
		UINT32 used_request = 0;

		UINT32 free_base = 0;
		UINT32 free_size = 0;
		UINT32 free_end = 0;

		list = memalloc_status[i].mem_list;

		if (list == NULL) {
			continue;
		}

		len += sprintf(buffer + len, "MEMALLOC STATUS #%d\n", i);
		len += sprintf(
				buffer + len,
				"    --------------------------------------------------------------------------------\n");
		len += sprintf(
				buffer + len,
				"    ID,     NAME, Alloc Base ~ Alloc End  [Alloc Size] (Alloc Size MB), Request Size\n");
		len += sprintf(
				buffer + len,
				"    --------------------------------------------------------------------------------\n");

#if 1
		list_for_each (pos, list) {
			MEMALLOC_LIST_T *cur = NULL;

			cur = list_entry(pos, MEMALLOC_LIST_T, list);

			if (cur != NULL) {
				UINT32 start = cur->base;
				UINT32 end = cur->base + cur->size;
				UINT32 size = cur->size;
				UINT32 req = cur->request;

				used_base = MIN(used_base, start);
				used_end = MAX(used_end, end);
				used_size += size;
				used_request += req;

				len += sprintf(
						buffer + len,
						"    %2d, %8s, 0x%08X ~ 0x%08X [0x%08X] (%4dMb+%4dkB),   0x%08X\n",
						index, cur->name, start, end, size, _MB_(size),
						_KB_(size), req);
			}

			index++;
		}
#endif

		free_base = memalloc_status[i].base + used_size;
		free_size = memalloc_status[i].size - used_size;
		free_end = memalloc_status[i].base + memalloc_status[i].size;

		len += sprintf(
				buffer + len,
				"    --------------------------------------------------------------------------------\n");
		len += sprintf(
				buffer + len,
				"        %8s, 0x%08X ~ 0x%08X [0x%08X] (%4dMb+%4dkB),   0x%08X\n",
				"USED", used_base, used_end, used_size, _MB_(used_size),
				_KB_(used_size), used_request);
		len += sprintf(
				buffer + len,
				"        %8s, 0x%08X ~ 0x%08X [0x%08X] (%4dMb+%4dkB),   0x%08X\n",
				"FREE", free_base, free_end, free_size, _MB_(free_size),
				_KB_(free_size), free_size);
		len += sprintf(
				buffer + len,
				"    --------------------------------------------------------------------------------\n");
		len += sprintf(buffer + len, "\n");
	}

	return len;
}
