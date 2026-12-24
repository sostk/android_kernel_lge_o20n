/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2013 by LG Electronics Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

/** @file
 *
 *  FBC format based memory cleaner
 *	http://clm.lge.com/issue/browse/SICDTV-3678
 *
 *  author		raxis
 *  version		1.0
 *  date		2010.02.01
 *  note		Additional information.
 *
 *  @addtogroup lg1150_fbdev
 *	@{
 */

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/
#define USE_CACHE_OP
#define	USE_DATA_CLEANER /* see TVPM-11926, DITTEST-350, DITEST-408 */

/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include "fbdev_impl.h"
#include "fbdev_hw.h"
#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/vmalloc.h>

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/
#define	AFBC_HDR_BLK_SZ		16
#define	AFBC_DAT_BLK_SZ		1024

#define	AFBC_DAT_LUT_SZ		8

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/
enum
{
	AFBC_FILL_COLOR_CLEAR	= 0,	// 00020000  ff ff 00 00 00 00 00 00
	AFBC_FILL_COLOR_BLACK,			// 00020000  ff ef 00 00 00 00 00 00
	AFBC_FILL_COLOR_WHIE,			// 00020000  ff ef ff ff ff 00 00 00
	AFBC_FILL_COLOR_RED,			// 00020000  ff ef 00 00 ff 00 00 00
	AFBC_FILL_COLOR_GREEN,			// 00020000  ff ef 00 ff 00 00 00 00
	AFBC_FILL_COLOR_BLUE,			// 00020000  ff ef ff 00 00 00 00 00
	AFBC_FILL_COLOR_MAX
};

typedef struct
{
	char*	text;
	UINT32	dummy;				/*  unknown filed. it seems 6 if transparent, 6 if opaque */
	UINT8	data[AFBC_DAT_LUT_SZ];
}
AFBC_LOOKUP_TABLE_T;

typedef struct
{
	UINT32		offset;			/* payload block offset in bytes from start point of image */
	UINT32		dummy;			/* unknown filed. it seems 6 if transparent, 6 if opaque */
}
AFBC_BLK_HDR_T;

/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/
static const AFBC_LOOKUP_TABLE_T afbc_lookup_table[AFBC_FILL_COLOR_MAX] =
{
	{ "clear",	0x6, { 0xff, 0xff, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00} },		// clear
	{ "black",	0x5, { 0xff, 0xef, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00} },		// black
	{ "whie",	0x5, { 0xff, 0xef, 0xff, 0xff,  0xff, 0x00, 0x00, 0x00} },		// white
	{ "red",	0x5, { 0xff, 0xef, 0x00, 0x00,  0xff, 0x00, 0x00, 0x00} },		// red
	{ "green",	0x5, { 0xff, 0xef, 0xff, 0x00,  0x00, 0x00, 0x00, 0x00} },		// green
	{ "blue",	0x5, { 0xff, 0xef, 0x00, 0xff,  0x00, 0x00, 0x00, 0x00} },		// blue
};

static int	fbdev_afbc_clear_mode = AFBC_FILL_COLOR_CLEAR;
module_param(fbdev_afbc_clear_mode, int, 0644 );

/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/
UINT32 fbdev_fbc_get_afbc_image_size (UINT32 w, UINT32 h)
{
    int number_block;
    int width;
    int height;
    int alloc_size;

    width = ALIGN(w, 16);
    height = ALIGN(h, 16);
    number_block = width * height / (16 * 16);
    alloc_size = ALIGN(number_block * (128/8), (1 << 10));
    alloc_size += width * height * 4;

    return alloc_size;
}

UINT32 fbdev_fbc_get_afbc_header_size (UINT32 w, UINT32 h)
{
    int number_block;
    int width;
    int height;
    int alloc_size;

    width = ALIGN(w, 16);
    height = ALIGN(h, 16);
    number_block = width * height / (16 * 16);
    alloc_size = ALIGN(number_block * (128/8), (1 << 10));

    return alloc_size;
}

int	fbdev_fbc_initialize	(void)
{
	return RET_OK;
}

int	fbdev_fbc_clear_afbc_image ( LX_FBDEV_FBC_FORMAT_T fbc_fmt, UINT32 fbmem_addr, UINT32 width, UINT32 height )
{
	int		fbmem_blk_num;
	UINT32	fbmem_dat_sz;
	UINT32  fbmem_hdr_sz;

	UINT8*	fbmem_hdr_ptr;
	UINT8*	fbmem_dat_ptr;

    OS_CACHE_MAP_T cmap;
	int	ret = RET_ERROR;
	int afbc_mode = (fbc_fmt==LX_FBDEV_FBC_FORMAT_AFBC)? 1:0;

	/* caculate header & surface size */
	if (afbc_mode)
	{
		fbmem_hdr_sz = fbdev_fbc_get_afbc_header_size(width,height);
		fbmem_dat_sz = fbdev_fbc_get_afbc_image_size(width,height) - fbmem_hdr_sz;
		fbmem_blk_num= fbmem_dat_sz/AFBC_DAT_BLK_SZ;
	}
	else
	{
		fbmem_hdr_sz = 0;
 		fbmem_dat_sz = width*height*4;
		fbmem_blk_num= 0;
	}

#ifdef USE_CACHE_OP
    OS_OpenCacheMap(&cmap, (ULONG)fbmem_addr, fbmem_hdr_sz+fbmem_dat_sz);
#else
	cmap.virt_addr = (ULONG)vmap_phys((phys_addr_t)fbmem_addr, fbmem_hdr_sz+fbmem_dat_sz);
#endif
	printk("ioremap 0x%x -> %p (%d) blk=%d\n", fbmem_addr, cmap.virt_addr,fbmem_hdr_sz+fbmem_dat_sz, fbmem_blk_num);

	fbmem_hdr_ptr = (UINT8*)cmap.virt_addr;
	fbmem_dat_ptr = (UINT8*)cmap.virt_addr + fbmem_hdr_sz;

	FBDEV_NOTI("image=%s mode=%s fmem=0x%08x sz=%dx%d\n",
		(afbc_mode)? "afbc":"argb", afbc_lookup_table[fbdev_afbc_clear_mode].text, fbmem_addr, width, height);

	// fill AFBC payload
	if (afbc_mode)
	{
		int	i;
		AFBC_BLK_HDR_T	afbc_hdr;
		UINT8			afbc_dat[AFBC_DAT_LUT_SZ];

		memcpy(afbc_dat, afbc_lookup_table[fbdev_afbc_clear_mode].data, AFBC_DAT_LUT_SZ);

		memset(&afbc_hdr, 	  0x0, sizeof(AFBC_BLK_HDR_T));
		memset(fbmem_hdr_ptr, 0x0, fbmem_hdr_sz);
#ifdef	USE_DATA_CLEANER
		memset(fbmem_dat_ptr, 0x0, fbmem_dat_sz);
#endif
		afbc_hdr.offset= fbmem_hdr_sz;
		afbc_hdr.dummy = afbc_lookup_table[fbdev_afbc_clear_mode].dummy;

		for (i=fbmem_blk_num; i>0; i--)
		{
			memcpy(fbmem_hdr_ptr, &afbc_hdr, sizeof(AFBC_BLK_HDR_T));

			afbc_hdr.offset += AFBC_DAT_BLK_SZ;	/* increase offset  by 1024 byte */
			fbmem_hdr_ptr 	+= AFBC_HDR_BLK_SZ; /* increase hdr_ptr by 16 byte */
		}

		for (i=fbmem_blk_num; i>0; i--)
		{
			memcpy(fbmem_dat_ptr, afbc_dat, sizeof(afbc_dat));
			fbmem_dat_ptr += AFBC_DAT_BLK_SZ;	/* increase dat_ptr by 1024 byte */
		}
		wmb();
	}
	else
	{
#ifdef	USE_DATA_CLEANER
		memset(fbmem_dat_ptr, 0xff, fbmem_dat_sz);
#endif
		wmb();
	}

#ifdef USE_CACHE_OP
	OS_CleanCacheMap(&cmap, 0x0, fbmem_hdr_sz+fbmem_dat_sz);
	OS_CloseCacheMap(&cmap);
#else
	vunmap_phys((void*)cmap.virt_addr);
#endif

	ret = RET_OK; /* all work done */

	return ret;
}

