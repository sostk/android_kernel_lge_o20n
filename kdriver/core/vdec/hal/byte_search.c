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

/* 목적: byte search hardware를 제어하는 code */

#include <linux/kernel.h>
#include <linux/workqueue.h>
#include <linux/spinlock.h>
#include <linux/mutex.h>
#include <linux/interrupt.h> /* request irq, irqreturn */
#include <linux/version.h>
#include <linux/io.h>
#include <linux/wait.h>
#include <linux/sched.h>
#ifdef __XTENSA__
#include <linux/pci.h>
#include <linux/dma-mapping.h>
#endif

#include "hal/byte_search.h"
#include "hal/byte_search_reg.h"
#include "hal/top_rc.h"
#include "hal/vdec_base.h"
#include "hal/hma.h"
#include "log.h"

//#define ENABLE_DEBUG

#define VDEC_REG_BS_BASE (VDEC_REG_BASE + 0x00001A00)
#define BYTE_SEARCH_INT_MASK (14)
#define BYTE_SEARCH_CLOCK_DOMAIN_MHZ (480)

#ifdef __XTENSA__
#define cache_sync(p, s, d) consistent_sync(p, s, d)
#else
#define cache_sync(p, s, d)                                                    \
	do {                                                                       \
	} while (0)
#endif

logm_define(vdec_bs, log_level_warning);

typedef struct {
	bool done;
	bool detect_flag;
	bool rmif_error;
} bs_int_status;

static struct {
	struct mutex WorkLock;
	wait_queue_head_t WaitHw;
	BYTE_SEARCH_REG_T *pstReg;
	atomic_t WaitDone;
	bs_int_status interrupt_reason;
	unsigned int offset;
	unsigned int pno;
	unsigned int counted;
} stByteSearch;

static irqreturn_t _hwByteSearch_IrqHandler(int irq, void *dev_id);
static bool _chkHwAvailable(void);

#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 7, 0))
extern struct workqueue_struct *system_wq;
#define bs_wq system_wq
#else
extern struct workqueue_struct *system_highpri_wq;
#define bs_wq system_highpri_wq
#endif

/* Implemantation */

void hwByteSearch_Init(void)
{
	unsigned long flags;
	if (!_chkHwAvailable())
		return;
#if defined(CONFIG_VDEC_ON_FPGA)
	flags = IRQF_SHARED | IRQF_TRIGGER_HIGH;
#else
	flags = IRQF_SHARED;
#endif
	TOP_HAL_EnableIntr(BYTE_SEARCH_INT_MASK);

	mutex_init(&stByteSearch.WorkLock);
	init_waitqueue_head(&stByteSearch.WaitHw);

	if (request_irq(VDEC_IRQ_NUM_PDEC, _hwByteSearch_IrqHandler, flags, "bs",
					(void *)0xbdbdbd))
		logm_error(vdec_bs, "byte_search request_irq failed \n");

	stByteSearch.pstReg = (BYTE_SEARCH_REG_T *)ioremap(VDEC_REG_BS_BASE, 0x80);
}
EXPORT_SYMBOL(hwByteSearch_Init);

void hwByteSearch_DeInit(void)
{
	if (!_chkHwAvailable())
		return;
	iounmap((void *)stByteSearch.pstReg);

	TOP_HAL_DisableIntr(BYTE_SEARCH_INT_MASK);
}
EXPORT_SYMBOL(hwByteSearch_DeInit);

phys_addr_t hwByteSearch_MPEG_StartCode(phys_addr_t source_addr,
										unsigned int len)
{
	void *remap_addr;
	if (!_chkHwAvailable())
		return 0;
	mutex_lock(&stByteSearch.WorkLock);
	/* null check */
	if (stByteSearch.pstReg) {
		PATTERN_INFO pinfo = {
			0,
		};
#if defined(ENABLE_DEBUG)
		BYTE_SEARCH_REG_T backupReg;
#endif

		/* 0x000001 */
		stByteSearch.pstReg->msb_pattern_0.msb_pattern = 0x00000100;
		stByteSearch.pstReg->lsb_pattern_0.lsb_pattern = 0;
		stByteSearch.pstReg->msb_pattern_bit_masking_0.msb_pattern_bit_masking =
				0xffffff00;
		stByteSearch.pstReg->lsb_pattern_bit_masking_0.lsb_pattern_bit_masking =
				0;
		/* 0x00000001 */
		stByteSearch.pstReg->msb_pattern_1.msb_pattern = 0x00000001;
		stByteSearch.pstReg->lsb_pattern_1.lsb_pattern = 0;
		stByteSearch.pstReg->msb_pattern_bit_masking_1.msb_pattern_bit_masking =
				0xffffffff;
		stByteSearch.pstReg->lsb_pattern_bit_masking_1.lsb_pattern_bit_masking =
				0;

		/* 28:1byte swap, 29: 2byte swap, pattern1:4byte, pattern0:3byte
         * pattern0,1 enable */
		pinfo.pattern_endian = 0;
		pinfo.pattern_bytes_1 = 4;
		pinfo.pattern_bytes_0 = 3;
		pinfo.pattern_en_1 = 1;
		pinfo.pattern_en_0 = 1;

		stByteSearch.pstReg->pattern_info = pinfo;

		/* source information */
		stByteSearch.pstReg->search_start.addr = (unsigned int)source_addr;
		stByteSearch.pstReg->search_size.size = len;

		remap_addr = vdec_remap(source_addr, len);
		if (remap_addr) {
			cache_sync(remap_addr, len, PCI_DMA_TODEVICE);
#if 0
            /* input dump */
            {
                int i;
                for (i=0; i<len;)
                {
                    int j;
                    char tmp[32*3+1];
                    for (j=0; j<32 && i+j<len; j++)
                        sprintf(tmp+j*3,"%02X ",((unsigned char*)remap_addr)[i+j]);
                    tmp[j*3] = 0;
                    logm_trace(vdec_bs,"%X: %s\n",(unsigned int)source_addr,tmp);
                    i += j;
                }
            }
#endif
			vdec_unmap(remap_addr);
		} else {
			logm_warning(vdec_bs, "remap failed\n");
			return 0;
		}

		atomic_set(&stByteSearch.WaitDone, 0);

		/* dump all registers */
		{
			int i;
			for (i = 0; i < sizeof(BYTE_SEARCH_REG_T) / 4; i += 4) {
				logm_trace(vdec_bs, "%08x : %08x %08x %08x %08x\n",
						   VDEC_REG_BS_BASE + i * 4,
						   ((unsigned int *)stByteSearch.pstReg)[i],
						   ((unsigned int *)stByteSearch.pstReg)[i + 1],
						   ((unsigned int *)stByteSearch.pstReg)[i + 2],
						   ((unsigned int *)stByteSearch.pstReg)[i + 3]);
			}
		}

#if defined(ENABLE_DEBUG)
		memcpy(&backupReg, stByteSearch.pstReg, sizeof(BYTE_SEARCH_REG_T));
#endif

		/* run */
		stByteSearch.pstReg->gmau_info.rmif_start = 1;

		/* sleep till hw done */
		wait_event(stByteSearch.WaitHw,
				   atomic_read(&stByteSearch.WaitDone) != 0);

		logm_info(
				vdec_bs,
				"src:%x \t sz:%8d \t isr(done%d detect%d err%d) \t offset:%x \t pno:%d \t time:%5d us\n",
				(unsigned int)source_addr, len,
				stByteSearch.interrupt_reason.done,
				stByteSearch.interrupt_reason.detect_flag,
				stByteSearch.interrupt_reason.rmif_error, stByteSearch.offset,
				stByteSearch.pno,
				stByteSearch.counted / BYTE_SEARCH_CLOCK_DOMAIN_MHZ);

#if defined(ENABLE_DEBUG)
		if (stByteSearch.interrupt_reason.detect_flag == 0 &&
			stByteSearch.interrupt_reason.rmif_error) {
			int i;
			for (i = 0; i < sizeof(BYTE_SEARCH_REG_T) / 4; i += 4) {
				logm_warning(vdec_bs, "before run byte scanner\n");
				logm_warning(vdec_bs, "%08x : %08x %08x %08x %08x\n",
							 VDEC_REG_BS_BASE + i * 4,
							 ((unsigned int *)&backupReg)[i],
							 ((unsigned int *)&backupReg)[i + 1],
							 ((unsigned int *)&backupReg)[i + 2],
							 ((unsigned int *)&backupReg)[i + 3]);
			}
			for (i = 0; i < sizeof(BYTE_SEARCH_REG_T) / 4; i += 4) {
				logm_warning(vdec_bs, "\nafter run byte scanner\n");
				logm_warning(vdec_bs, "%08x : %08x %08x %08x %08x\n",
							 VDEC_REG_BS_BASE + i * 4,
							 ((unsigned int *)stByteSearch.pstReg)[i],
							 ((unsigned int *)stByteSearch.pstReg)[i + 1],
							 ((unsigned int *)stByteSearch.pstReg)[i + 2],
							 ((unsigned int *)stByteSearch.pstReg)[i + 3]);
			}
		}
#endif

		if (stByteSearch.interrupt_reason.detect_flag) {
			mutex_unlock(&stByteSearch.WorkLock);
			return source_addr + (phys_addr_t)stByteSearch.offset;
		}
	}
	mutex_unlock(&stByteSearch.WorkLock);
	return 0;
}
EXPORT_SYMBOL(hwByteSearch_MPEG_StartCode);

static irqreturn_t _hwByteSearch_IrqHandler(int irq, void *dev_id)
{
	irqreturn_t ret = IRQ_NONE;
	unsigned int reason = 0;

	reason = TOP_HAL_GetIntrStatus();
	if (reason & (1 << BYTE_SEARCH_INT_MASK)) {
		logm_trace(vdec_bs, "irq %d \n", reason);
		/* back up macth count & reason */
		stByteSearch.interrupt_reason.done =
				stByteSearch.pstReg->interrupt_status.done;
		stByteSearch.interrupt_reason.detect_flag =
				stByteSearch.pstReg->interrupt_status.detect_flag;
		stByteSearch.interrupt_reason.rmif_error =
				stByteSearch.pstReg->interrupt_status.rmif_error;
		stByteSearch.offset = stByteSearch.pstReg->fmpi.matched_pattern_offset;
		stByteSearch.pno = stByteSearch.pstReg->fmpi.matched_pattern_num;
		stByteSearch.counted = stByteSearch.pstReg->clock_counter.counted;
		TOP_HAL_ClearIntrMsk(1 << BYTE_SEARCH_INT_MASK);
		/* wake up after job done */
		atomic_set(&stByteSearch.WaitDone, 1);
		wake_up_all(&stByteSearch.WaitHw);
		ret = IRQ_HANDLED;
	}
	return ret;
}

static bool _chkHwAvailable(void)
{
	/* use byte search h/w from e60 */
	if (vdec_chip() >= VDEC_CHIP_E60)
		return true;
	else {
		logm_noti(vdec_bs, "not support chip:%x \n", vdec_chip());
		return false;
	}
}
