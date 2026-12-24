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
 *  Brief description.
 *  Detailed description starts here.
 *
 *  @author     junghyun.son@lge.com
 *  @version    1.0
 *  @date       2013-09-25
 *  @note       Additional information.
 */

#ifndef _E60_VDEC_REG_BASE_H_
#define _E60_VDEC_REG_BASE_H_

#include <linux/io.h>

#ifndef __XTENSA__
#include "os_util.h"
#endif // __XTENSA__
#include "hma_alloc.h"

// Register base address
#ifdef __XTENSA__
#define VDEC_REG_BASE (0xF0000000)
#define VDEC1_REG_BASE (0xF0005000)
#define VDEC2A_REG_BASE (0xF0009000)
#define VDEC2B_REG_BASE (0xF000B000)
#define VDEC3A_REG_BASE (0xF000D000)
#define VDEC3B_REG_BASE (0xF000E000)
#else
#define VDEC_REG_BASE (0xC9800000)
#define VDEC1_REG_BASE (0xC9810000)
#define VDEC2A_REG_BASE (0xC9860000)
#define VDEC2B_REG_BASE (0xC9870000)
#define VDEC3A_REG_BASE (0xC9880000)
#define VDEC3B_REG_BASE (0xC9890000)
#endif // __XTENSA__
#define VDEC_REG_MCU_RC (VDEC_REG_BASE + 0x00000700)
#define VDEC_REG_MCU_IPC (VDEC_REG_BASE + 0x00000800)
#define VDEC_REG_MCU_DMA (VDEC_REG_BASE + 0x00000D00)
#define VDEC_REG_MSVC_BASE (VDEC_REG_BASE + 0x00001000)
#define VDEC_REG_RC0_BASE (VDEC_REG_BASE + 0x00001500)
#define VDEC_REG_RC1_BASE (VDEC_REG_BASE + 0x00001600)
#define VDEC_REG_SYNC_BASE (VDEC_REG_BASE + 0x00001700)
#define VDEC_REG_PDEC_BASE (VDEC_REG_BASE + 0x00001800)
#define VDEC_REG_TE_BASE (VDEC_REG_BASE + 0x00001B00)
/* to enable PQE INTR in CPU */
#ifndef __XTENSA__
#define CPU_INTR_EN_BASE_ADDR (0xC9026068) /* TODO: confirm in E60 */
#define VDEC_PQE_INTR_EN_BIT (14)
#endif

#define PDEC_BASE(i) (VDEC_REG_PDEC_BASE + (i * 0x100))
#define HEVC_REG_BASE(i)                                                       \
	({                                                                         \
		unsigned int base;                                                     \
		if ((i) == 0)                                                          \
			base = VDEC1_REG_BASE;                                             \
		else if ((i) == 1)                                                     \
			base = VDEC2A_REG_BASE;                                            \
		else if ((i) == 2)                                                     \
			base = VDEC2B_REG_BASE;                                            \
		else                                                                   \
			base = 0x0;                                                        \
		base;                                                                  \
	})
#define VDEC_BASE_GX(i)                                                        \
	({                                                                         \
		unsigned int base;                                                     \
		if ((i) == 0)                                                          \
			base = VDEC_REG_BASE + 0x1000;                                     \
		else if ((i) == 1)                                                     \
			base = VDEC1_REG_BASE + 0xe00;                                     \
		else if ((i) == 2)                                                     \
			base = VDEC3A_REG_BASE;                                            \
		else if ((i) == 3)                                                     \
			base = VDEC3B_REG_BASE;                                            \
		else                                                                   \
			base = 0x0;                                                        \
		base;                                                                  \
	})

#define VDEC_GET_DE_IF_BASE(rev, ch, base)                                     \
	do {                                                                       \
		base = (VDEC_REG_BASE + 0x1C00 + (ch * 0x40));                         \
	} while (0)

typedef enum {
	initialized,
	user_hevc,
	user_g1,
} user_type;

#define VDEC_BLOCK_OF_GX_CORE(i)                                               \
	({                                                                         \
		unsigned int vn;                                                       \
		if ((i) == 0)                                                          \
			vn = 0;                                                            \
		else if ((i) == 1)                                                     \
			vn = 1;                                                            \
		else if ((i) == 2)                                                     \
			vn = 4;                                                            \
		else if ((i) == 3)                                                     \
			vn = 5;                                                            \
		else                                                                   \
			vn = 0;                                                            \
		vn;                                                                    \
	})

/*TODO: vdec3a / vdec3b has to be checked */
#define NUM_OF_MCC_VDEC(i)                                                     \
	({                                                                         \
		unsigned int nom;                                                      \
		if ((i) == 0)                                                          \
			nom = 1;                                                           \
		else if ((i) == 1)                                                     \
			nom = 3;                                                           \
		else if ((i) == 2)                                                     \
			nom = 3;                                                           \
		else if ((i) == 3)                                                     \
			nom = 3;                                                           \
		else if ((i) == 4)                                                     \
			nom = 2;                                                           \
		else if ((i) == 5)                                                     \
			nom = 2;                                                           \
		else                                                                   \
			nom = 0;                                                           \
		nom;                                                                   \
	})

/*TODO: vdec3a / vdec3b has to be checked */
#define VDEC_BASE_MCC(i)                                                       \
	({                                                                         \
		unsigned int base;                                                     \
		if ((i) == 0)                                                          \
			base = VDEC_REG_BASE + 0x1200;                                     \
		else if ((i) == 1)                                                     \
			base = VDEC1_REG_BASE + 0x1000;                                    \
		else if ((i) == 2)                                                     \
			base = VDEC2A_REG_BASE + 0x1000;                                   \
		else if ((i) == 3)                                                     \
			base = VDEC2B_REG_BASE + 0x1000;                                   \
		else if ((i) == 4)                                                     \
			base = VDEC3A_REG_BASE + 0xC00;                                    \
		else if ((i) == 5)                                                     \
			base = VDEC3B_REG_BASE + 0xC00;                                    \
		else                                                                   \
			base = 0x0;                                                        \
		base;                                                                  \
	})

/*TODO: need to be considered for using top_dec */
#define VDEC_BASE_TOP(i)                                                       \
	({                                                                         \
		unsigned int base;                                                     \
		if ((i) == 0)                                                          \
			base = VDEC_REG_BASE + 0x1568;                                     \
		else if ((i) == 1)                                                     \
			base = VDEC1_REG_BASE + 0x1200;                                    \
		else                                                                   \
			base = 0x0;                                                        \
		base;                                                                  \
	})

// Irq settings
#ifdef __XTENSA__
#define VDEC_IRQ_NUM_IPC (0)
#define VDEC_IRQ_NUM_PDEC (1)
#define VDEC_IRQ_NUM_CNM (1)
#define VDEC_IRQ_NUM_SYNC (1)
#define PQE_INTR_IRQ_NUM (15)
#define VDEC_IRQ_NUM_GX(i)                                                     \
	({                                                                         \
		int ret;                                                               \
		if ((i) == 0)                                                          \
			ret = 1;                                                           \
		else if ((i) == 1)                                                     \
			ret = 4;                                                           \
		else if ((i) == 2)                                                     \
			ret = 18;                                                          \
		else if ((i) == 3)                                                     \
			ret = 19;                                                          \
		else                                                                   \
			ret = -1;                                                          \
		ret;                                                                   \
	})
#else
#define VDEC_IRQ_NUM_IPC (32 + 139)
#define VDEC_IRQ_NUM_PDEC (32 + 138)
#define VDEC_IRQ_NUM_CNM (32 + 138)
#define VDEC_IRQ_NUM_SYNC (32 + 138)
#define PQE_INTR_IRQ_NUM (32 + 105) // TODO : update E60 num
#define VDEC_IRQ_NUM_GX(i)                                                     \
	({                                                                         \
		int ret;                                                               \
		if ((i) == 0)                                                          \
			ret = (32 + 138);                                                  \
		else if ((i) == 1)                                                     \
			ret = (32 + 141);                                                  \
		else if ((i) == 2)                                                     \
			ret = (32 + 148);                                                  \
		else if ((i) == 3)                                                     \
			ret = (32 + 149);                                                  \
		else                                                                   \
			ret = -1;                                                          \
		ret;                                                                   \
	})
#endif // __XTENSA__

/* below define means number of vdu sub driver */
#define NUM_OF_VDEC_BLOCK (6)
#define NUM_OF_PDEC_HW (2)
#define VDEC_NUM_OF_CHANNEL 8

#define G1_NUM_OF_CORE 2
#define AV1_NUM_OF_CORE 2
#define HEVC_NUM_OF_CORE 3

/* For VDISP */
#define VDISP_NUM_OF_CH 32
#define PTS_NUM_OF_CH VDISP_NUM_OF_CH
#define VRATE_NUM_OF_CH VDISP_NUM_OF_CH
#define DISP_Q_NUM_OF_CH VDISP_NUM_OF_CH
#define DEIF_NUM_OF_CH VDISP_NUM_OF_CH
#define VSYNC_NUM_OF_CH 6
#define DE_IPC_NUM_OF_CH VSYNC_NUM_OF_CH

#define VDEC_CPB_SIZE 0x600000
#define VDEC_UHD_CPB_SIZE 0xB00000

#define UNKNOWN_PTS 0xFFFFFFFE

#ifdef __XTENSA__

#define vdec_alloc(size, align, name)                                          \
	({                                                                         \
		unsigned int a;                                                        \
		extern unsigned int ipc_vdec_alloc(int, unsigned int, const char *);   \
		a = ipc_vdec_alloc(size, align, name);                                 \
		a;                                                                     \
	})
#define vdec_free(addr)                                                        \
	{                                                                          \
		extern void ipc_vdec_free(unsigned int);                               \
		ipc_vdec_free(addr);                                                   \
	}

#define vdec_alloc_dpb(size, align, name)                                      \
	({                                                                         \
		unsigned int a;                                                        \
		extern unsigned int ipc_vdec_alloc_dpb(int, unsigned int,              \
											   const char *);                  \
		a = ipc_vdec_alloc_dpb(size, align, name);                             \
		a;                                                                     \
	})
#define vdec_free_dpb(addr)                                                    \
	{                                                                          \
		extern void ipc_vdec_free_dpb(unsigned int);                           \
		ipc_vdec_free_dpb(addr);                                               \
	}

#else

#define vdec_alloc(size, align, name)                                          \
	({                                                                         \
		unsigned long r = hma_alloc_user("vdec", size, align, name);           \
		if (r)                                                                 \
			r -= VDEC_BUS_OFFSET;                                              \
		r;                                                                     \
	})
#define vdec_free(addr) hma_free("vdec", addr + VDEC_BUS_OFFSET)
#define vdec_alloc_dpb(size, align, name)                                      \
	({                                                                         \
		unsigned long r = hma_alloc_user("vpb", size, align, name);            \
		if (r)                                                                 \
			r -= VDEC_BUS_OFFSET;                                              \
		r;                                                                     \
	})
#define vdec_free_dpb(addr) hma_free("vpb", addr + VDEC_BUS_OFFSET)

#endif

#define vdec_alloc1(size, align, name)                                         \
	({                                                                         \
		unsigned long r = hma_alloc_user("hevc", size, align, name);           \
		if (r)                                                                 \
			r -= VDEC_BUSa_OFFSET;                                             \
		r;                                                                     \
	})
#define vdec_free1(addr) hma_free("hevc", addr + VDEC_BUSa_OFFSET)

#define vdec_alloc3(size, align, name)                                         \
	({                                                                         \
		unsigned long r = hma_alloc_user("hevc_sb", size, align, name);        \
		if (r)                                                                 \
			r -= VDEC_BUSa_OFFSET;                                             \
		r;                                                                     \
	})
#define vdec_free3(addr) hma_free("hevc_sb", addr + VDEC_BUSa_OFFSET)

#define vdec_alloc_from(pool, size, align, name)                               \
	({                                                                         \
		unsigned long r = 0x00;                                                \
		if (pool == NULL) {                                                    \
		} else if (strcmp(pool, "hevc_sb") == 0) {                             \
			r = vdec_alloc3(size, align, name);                                \
		} else if (strcmp(pool, "hevc") == 0) {                                \
			r = vdec_alloc1(size, align, name);                                \
		} else if (strcmp(pool, "vpb") == 0) {                                 \
			r = vdec_alloc_dpb(size, align, name);                             \
		} else {                                                               \
			r = vdec_alloc(size, align, name);                                 \
		}                                                                      \
		r;                                                                     \
	})
#define vdec_free_from(pool, addr)                                             \
	({                                                                         \
		if (pool == NULL) {                                                    \
		} else if (strcmp(pool, "hevc_sb") == 0) {                             \
			vdec_free3(addr);                                                  \
		} else if (strcmp(pool, "hevc") == 0) {                                \
			vdec_free1(addr);                                                  \
		} else if (strcmp(pool, "vpb") == 0) {                                 \
			vdec_free_dpb(addr);                                               \
		} else {                                                               \
			vdec_free(addr);                                                   \
		}                                                                      \
	})

#ifdef __XTENSA__
#define vdec_remap(addr, size)                                                 \
	({                                                                         \
		void *r;                                                               \
		if (*(unsigned int *)0xf000071c <= addr)                               \
			r = ioremap((addr + VDEC_BUSa_OFFSET), size);                      \
		else if (*(unsigned int *)0xf0000718 <= addr)                          \
			r = ioremap((addr + VDEC_BUS8_OFFSET), size);                      \
		else if (*(unsigned int *)0xf0000714 <= addr)                          \
			r = ioremap((addr + VDEC_BUS_OFFSET), size);                       \
		else {                                                                 \
			printk("%s.%d: unknown address to vdec_remap(0x%x)\n", __func__,   \
				   __LINE__, (unsigned int)(addr));                            \
			r = NULL;                                                          \
		}                                                                      \
		r;                                                                     \
	})
#else
#define vdec_remap(addr, size) hma_map((addr + VDEC_BUS_OFFSET), size)
#endif

#define vdec_unmap(addr) hma_unmap(addr)

#define vdec_bus_to_phys(bus) ((bus) + VDEC_BUS_OFFSET)

#ifdef __XTENSA__
#define vdec_chip() LX_CHIP_E60
#define vdec_chip_rev()                                                        \
	((vdec_chip() << 8) | ((*(unsigned int *)0xf000080c) & 0x00ff))
#define VDEC_CHIP_REV(a, b) ((VDEC_CHIP_##a << 8) | 0x##b)
#define VDEC_COMP_CHIP(a, b) (((a)&0xffff00) - ((b) << 8))
#else
#define vdec_chip() lx_chip()
#define vdec_chip_rev() lx_chip_rev()
#define VDEC_CHIP_REV(a, b) LX_CHIP_REV(a, b)
#define VDEC_COMP_CHIP(a, b) LX_COMP_CHIP(a, b)
#endif

#ifdef CONFIG_VDEC_ON_FPGA
#define VDEC_HW_RATE (50)
#else
#define VDEC_HW_RATE (1)
#endif

#endif /* _E60_VDEC_REG_BASE_H_ */
