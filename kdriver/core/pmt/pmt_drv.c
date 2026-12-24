/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2018 by LG Electronics Inc.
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

/*
    @code
    ASD Group, SystemIC Center, LG Electronics
    @endcode

    @file	pmt_drv.c
    @author	hyunsoo0802.lim@lg.com
    @date	2018/04/24
    @brief  performance monitoring target driver
*/

#ifndef _PERF_MON_TARGET_DRV_C_
#define _PERF_MON_TARGET_DRV_C_

/*=========================================================================================*
| Header files
*==========================================================================================*/
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/types.h>
#include <linux/fcntl.h>
#include <asm/uaccess.h>
#include <linux/ioport.h>
#include <asm/io.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/delay.h>
#include <linux/time.h>
#include <linux/timer.h>
#include <linux/sched.h>
#include <linux/platform_device.h>
#include "pmt.h"

/*=========================================================================================*
| Symbolic Constant
*==========================================================================================*/
MODULE_LICENSE("Dual BSD/GPL");

#define O18_REG_RETRY_COUNT		100

#define PMT_DEBUG_ENABLE		0
#define PMT_DEBUG(fmt, args...) \
	do { if(PMT_DEBUG_ENABLE) printk(fmt,## args); } while(0)

#define	PMT_ERROR(fmt,args...)		printk("[PMT-Err] %s:%d " fmt, __F__, __LINE__, ##args)

#define PMT_CHECK_CODE(__checker,__if_action,fmt,args...)   \
		__CHECK_IF_ERROR(__checker, PMT_ERROR, __if_action , fmt, ##args )

/*=========================================================================================*
| Type definitions
*==========================================================================================*/
typedef struct	{
	volatile void* 	bus_reg_base[QOS_MAX_IDX];
	volatile void* 	cmn_reg_base[QOS_MAX_IDX];
	int 					irq[QOS_MAX_IDX];
	int						chipVer;
	UINT32					bType;
	UINT32					freqDomain;
	UINT32					irqDomain;
	pmt_ops_t				func;
} 
pmt_ctrl_t;

/*=========================================================================================*
| Function Prototype
*==========================================================================================*/
int pmt_open(struct inode *i_psInode, struct file *i_psFilePtr);
static long pmt_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
#ifdef CONFIG_COMPAT
static long pmt_compat_ioctl( struct file* filp, unsigned int cmd, unsigned long arg);
#endif

void pmt_init_conf(UINT32 bType);
void pmt_init_tbl(REG_LIST_T* addr_tbl, REG_MULTIPLE_T* value_tbl, REG_MULTIPLE_T* addr, UINT32 nData);
void pmt_read(REG_LIST_T* addr, REG_MULTIPLE_T* value);
void pmt_init_version(void);
void pmt_init_mode(void);
void pmt_write_reg(UINT32 *data, UINT32 nData, UINT32 regType);
void pmt_scale(UINT32 scale);
void pmt_vsync_start(UINT32 vsync_intr, UINT32 scale);
void pmt_vsync_stop(void);
void pmt_vsync_end(void);
void pmt_fast_start(UINT32 *data);
void pmt_fast_stop(UINT32 *data);
void pmt_end(void);

static irqreturn_t pmt_irq(int irq, void *dev);
static int MyFasync(int fd, struct file *filp, int mode);

void qos_settmr(UINT32 scale);
void change_scale(UINT32 scale);
void signal_send(void);
void PQE_Performance_Init(void);

/*==========================================================================================*
| Global variables
*==========================================================================================*/
pmt_ops_t pmt_func =
{
	.init_conf = pmt_init_conf,
	.init_tbl = pmt_init_tbl,
	.read = pmt_read,
	.scale = pmt_scale,
	.write_reg = pmt_write_reg,
	.vsync_start = pmt_vsync_start,
	.vsync_stop = pmt_vsync_stop,
	.vsync_end = pmt_vsync_end,
	.end = pmt_end,
};

struct file_operations pmt_fops =
{
	.open = pmt_open,
	.unlocked_ioctl = pmt_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = pmt_compat_ioctl,
#endif
	.fasync = MyFasync,
	.release = NULL,
	.mmap = NULL,
};

static pmt_ctrl_t pmt_ctrl;
static struct fasync_struct *async_queue;

static REG_LIST_T addrIP;
static REG_LIST_T addrReg;
//REG_MULTIPLE_T addrIP;
//REG_MULTIPLE_T addrReg;
static REG_MULTIPLE_T valueIP;
static REG_MULTIPLE_T valueReg;

static volatile void* apb_fail_addr = 0;

char bEnableVsyncBUSMode = 0;

/*=========================================================================================*
| Function Definitions
*==========================================================================================*/
int pmt_module_init(void)
{
	int ret = RET_ERROR;

	/* Registering device */
	ret	= register_chrdev(PMT_MAJOR_NUM, PMT_DEV_NAME, &pmt_fops);
	if (ret < 0)
	{
		printk("<1>%s: cannot obtain major number %d\n", PMT_MODULE_NAME, ret);
		return ret;
	}
	else
	{
		ret = PMT_MAJOR_NUM;
		printk("<1>%s: Major number %d assigned\n", PMT_MODULE_NAME, ret);
	}
	printk("\n\n\n\nINFO(pmt_module_init)-  Inserting module:%s\n\n\n\n", PMT_MODULE_NAME);

	/* create perfmon class */
    {
        static struct class* class = NULL;

        class = class_create(THIS_MODULE, PMT_MODULE_NAME);
        device_create (class, NULL, MKDEV(PMT_MAJOR_NUM,0), NULL, PMT_MODULE_NAME);
    }
	return 0;
}

void pmt_module_exit(void)
{
	unregister_chrdev(PMT_MAJOR_NUM, PMT_DEV_NAME);
}

module_init(pmt_module_init);
module_exit(pmt_module_exit);

void signal_send(void)
{
	kill_fasync(&async_queue, SIGIO, POLL_IN);
}
static int MyFasync(int fd, struct file *filp, int mode)
{
	return fasync_helper(fd,filp,mode,&async_queue);
}

/*
; file operation function
*/
int pmt_open(struct inode *i_psInode, struct file *i_psFilePtr)
{
	PMT_DEBUG("[PMT] ______________________ %s ______________________\n", __F__);

	pmt_ctrl.irq[L_QOS_IDX] = IRQ_LBUS_TIMER;
	pmt_ctrl.irq[G_QOS_IDX] = IRQ_GBUS_TIMER;
	pmt_ctrl.irq[CCI_QOS_IDX] = IRQ_CCI_TIMER;
	pmt_ctrl.func = pmt_func;
	return 0;
}

void reg_wr(volatile void* addr, UINT32 value, UINT32 addr_org)
{
	int i;
	UINT32 apb_fail_value;
	PMT_DEBUG("[PMT] ______________________ %s ______________________\n", __F__);

	//O18 && 0xC97Fxxxx
	if((pmt_ctrl.chipVer == IDX_O18_VER) && ((addr_org >> 16) == 0xC97F))
	{
		for(i = 0; i < O18_REG_RETRY_COUNT; i++)
		{
			PMT_REG_WR(addr, value);
			if(value == PMT_REG_RD(addr))
				break;
		}

		if(i == O18_REG_RETRY_COUNT)
		{
			apb_fail_value = PMT_REG_RD(apb_fail_addr);
			apb_fail_value &= 0x0000FFFF;			//init [31:16]
			apb_fail_value |= (addr_org << 16);		//address [31:16]
			PMT_REG_WR(apb_fail_addr, apb_fail_value);

			printk("[PMT] O18 Register Write Error (addr : 0x%08X, curr. value : 0x%08X)\n\n", addr_org, PMT_REG_RD(addr));
		}
	}
	else
	{
		PMT_REG_WR(addr, value);
	}
}
	
void reg_wr_no_check(volatile void* addr, UINT32 value, UINT32 addr_org)
{
	int i;
	PMT_DEBUG(" [PMT] ______________________ %s ______________________\n", __F__);

	for(i = 0; i < O18_REG_RETRY_COUNT; i++)
		PMT_REG_WR(addr, value);
}

void pmt_apb_error_clear(void)
{
	UINT32 apb_fail_value;

	apb_fail_value = PMT_REG_RD(apb_fail_addr);
	apb_fail_value &= 0x0000FFFF;			//init [31:16]
	PMT_REG_WR(apb_fail_addr, apb_fail_value);
}

static irqreturn_t pmt_irq(int irq, void *dev)
{
	PMT_DEBUG("[PMT] ______________________ %s ______________________\n", __F__);

	reg_wr(pmt_ctrl.cmn_reg_base[pmt_ctrl.irqDomain] + MNT_INTR_CLR, 0x1, (unsigned long)common_reg[pmt_ctrl.chipVer][pmt_ctrl.irqDomain] + MNT_INTR_CLR);

	signal_send();
	return IRQ_HANDLED;
}

void PQE_Performance_Init(void)
{
	volatile void* pqe_base;		//M16
	volatile void* sre_base;		//M16P
	volatile void* vcp_base;		//M16P
	volatile void* fms_base;		//M16P
	volatile void* fmc_base;		//M16P

	UINT32 value = 0;
	if(pmt_ctrl.chipVer == IDX_M16_VER)
	{
		pqe_base = (volatile void*)ioremap((unsigned long)M16_PQE_BASE, 0x200);
		PMT_CHECK_CODE(pqe_base==NULL, return, "ioremap failed\n");

		PMT_REG_WR(pqe_base+0x98, 0x800051E0);
		PMT_REG_WR(pqe_base+0x138, 0x800051E0);
		PMT_REG_WR(pqe_base+0x18C, 0x81E051E0);
		if (pqe_base) iounmap(pqe_base);
	}
	else if(pmt_ctrl.chipVer == IDX_M16P_VER)
	{
		sre_base = (volatile void*)ioremap(0xC900A2E4, 0x4);
		vcp_base = (volatile void*)ioremap(0xC900C09C, 0x100);
		fms_base = (volatile void*)ioremap(0xC90330E4, 0x4);
		fmc_base = (volatile void*)ioremap(0xC90370E4, 0x4);

		PMT_CHECK_CODE(sre_base==NULL, return, "ioremap failed\n");
		PMT_CHECK_CODE(vcp_base==NULL, return, "ioremap failed\n");
		PMT_CHECK_CODE(fms_base==NULL, return, "ioremap failed\n");
		PMT_CHECK_CODE(fmc_base==NULL, return, "ioremap failed\n");

		value = PMT_REG_RD(sre_base);
		value &= 0x88FFFFFF;		//init
		value |= 0x55000000;		//[30:28] 0x5, [26:24] 0x5
		PMT_REG_WR(sre_base, value);

		PMT_REG_WR(vcp_base, 0x80F051E0);
		PMT_REG_WR(vcp_base + 0xF0, 0x80F051E0);

		value = PMT_REG_RD(fms_base);
		value &= 0x88FFFFFF;		//[30:28] 0x0, [26:24] 0x0
		PMT_REG_WR(fms_base, value);

		value = PMT_REG_RD(fmc_base);
		value &= 0x88FFFFFF;		//[30:28] 0x0, [26:24] 0x0
		PMT_REG_WR(fmc_base, value);

		if (sre_base) iounmap(sre_base);
		if (vcp_base) iounmap(vcp_base);
		if (fms_base) iounmap(fms_base);
		if (fmc_base) iounmap(fmc_base);
	}
}

void qos_settmr(UINT32 scale)
{
	unsigned int i;
	unsigned int tmr_val[FREQ_MAX_IDX] = {0, };
	PMT_DEBUG(" [PMT] ______________________ %s ______________________\n", __F__);
		

	if(pmt_ctrl.bType == CMD_INIT_FPGA)
	{
		//FPGA Timer Done Setting
		//FPGA BUS/CPU Clock * FPGA RATIO / 60
		for(i=0; i<FREQ_MAX_IDX; i++)
			tmr_val[i] = (unsigned int)((freq[pmt_ctrl.chipVer][i][pmt_ctrl.bType]* MHz * fpga_ratio[pmt_ctrl.chipVer] / 60) / scale);
		printk("[PMT] FPGA Timer (1/%d sec)\n", (int)scale);
	}
	else if(pmt_ctrl.bType == CMD_INIT_ASIC)
	{
		for(i=0; i<FREQ_MAX_IDX; i++)
			tmr_val[i] = (unsigned int)((freq[pmt_ctrl.chipVer][i][pmt_ctrl.bType] * MHz) / scale);
		printk("[PMT] ASIC Timer (1/%d sec)\n", (int)scale);
	}

	if(pmt_ctrl.chipVer == IDX_M16_VER)
	{
		for(i = 0; i < FREQ_MAX_IDX-1; i++)
		{
			PMT_REG_WR(pmt_ctrl.cmn_reg_base[i] + rf_timer_init[pmt_ctrl.chipVer], tmr_val[BUS_FREQ_IDX]);
		}
		PMT_REG_WR(pmt_ctrl.cmn_reg_base[CCI_QOS_IDX] + MNT_CPU_TIMER_INIT_VALUE, tmr_val[CPU_FREQ_IDX]);
		PMT_REG_WR(pmt_ctrl.cmn_reg_base[CCI_QOS_IDX] + MNT_PERI_TIMER_INIT_VALUE, tmr_val[PERI_FREQ_IDX]);
	}
	else if(pmt_ctrl.chipVer == IDX_M16P_VER)
	{
		//LBUS, GBUS, CPU
		for(i = 0; i < FREQ_MAX_IDX; i++)
		{
			if(((pmt_ctrl.freqDomain >> i) & 0x1) == 0x1)
				PMT_REG_WR(pmt_ctrl.cmn_reg_base[i] + rf_timer_init[pmt_ctrl.chipVer], tmr_val[i]);
		}
	}
	else if(pmt_ctrl.chipVer == IDX_L18F_VER)
	{
		//LBUS
		for(i = 0; i < FREQ_MAX_IDX; i++)
        {
            if(i==1 || i==2)
                continue;
			PMT_REG_WR(pmt_ctrl.cmn_reg_base[i] + rf_timer_init[pmt_ctrl.chipVer], tmr_val[i]);
        }
		PMT_REG_WR(pmt_ctrl.cmn_reg_base[CCI_QOS_IDX], tmr_val[CPU_FREQ_IDX]);
	}
	else if(pmt_ctrl.chipVer == IDX_O18_VER)
	{
		//LBUS, GBUS, CPU
		for(i = 0; i < FREQ_MAX_IDX; i++)
		{
			if(((pmt_ctrl.freqDomain >> i) & 0x1) == 0x1)
				reg_wr(pmt_ctrl.cmn_reg_base[i] + rf_timer_init[pmt_ctrl.chipVer], tmr_val[i], (unsigned long)common_reg[pmt_ctrl.chipVer][i] + rf_timer_init[pmt_ctrl.chipVer]);
		}
	}
	else if(pmt_ctrl.chipVer == IDX_M16P3_VER)
	{
		//LBUS, GBUS, CPU
		for(i = 0; i < FREQ_MAX_IDX; i++)
		{
			if(((pmt_ctrl.freqDomain >> i) & 0x1) == 0x1)
				PMT_REG_WR(pmt_ctrl.cmn_reg_base[i] + rf_timer_init[pmt_ctrl.chipVer], tmr_val[i]);
		}
	}
	else if(pmt_ctrl.chipVer == IDX_O20_VER)
	{
		//LBUS, GBUS, CPU
		for(i = 0; i < FREQ_MAX_IDX; i++)
		{
			if(((pmt_ctrl.freqDomain >> i) & 0x1) == 0x1)
				PMT_REG_WR(pmt_ctrl.cmn_reg_base[i] + rf_timer_init[pmt_ctrl.chipVer], tmr_val[i]);
		}
	}
	else if(pmt_ctrl.chipVer == IDX_E60_VER)
	{
		//LBUS_N, LBUS_S, CPU
		for(i = 0; i < FREQ_MAX_IDX; i++)
		{
			PMT_REG_WR(pmt_ctrl.cmn_reg_base[i] + rf_timer_init[pmt_ctrl.chipVer], tmr_val[i]);
		}
	}
}


void change_scale(UINT32 scale)
{
	PMT_DEBUG("[PMT] ______________________ %s ______________________\n", __F__);

	free_irq(bus_irq[pmt_ctrl.chipVer][pmt_ctrl.irqDomain],(void*)&pmt_ctrl);
	reg_wr(pmt_ctrl.cmn_reg_base[pmt_ctrl.irqDomain] + MNT_INTR_EN, 0x0, (unsigned long)common_reg[pmt_ctrl.chipVer][pmt_ctrl.irqDomain] + MNT_INTR_EN);

	qos_settmr(scale);

	reg_wr(pmt_ctrl.cmn_reg_base[pmt_ctrl.irqDomain] + MNT_INTR_EN, 0x1, (unsigned long)common_reg[pmt_ctrl.chipVer][pmt_ctrl.irqDomain] + MNT_INTR_EN);
	if (request_irq(bus_irq[pmt_ctrl.chipVer][pmt_ctrl.irqDomain], pmt_irq, IRQF_SHARED | IRQF_TRIGGER_HIGH, "BUS", (void*)&pmt_ctrl))
		printk(" [PMT] request_irq %sBUS in %s is failed\n", (pmt_ctrl.irqDomain==L_QOS_IDX)?"L":"G", __F__);
}

void pmt_init_conf(UINT32 bType)
{
	int i;
	PMT_DEBUG("[PMT] ______________________ %s ______________________\n", __F__);

	pmt_ctrl.bType = bType;

	for(i = 0; i < QOS_MAX_IDX; i++)
	{
	    if(pmt_ctrl.chipVer == IDX_L18F_VER)
        {
            if (i==1)
                continue;
        }
		pmt_ctrl.bus_reg_base[i] = (volatile void*)ioremap((unsigned long)common_reg[pmt_ctrl.chipVer][i], 0x200);
		PMT_CHECK_CODE(pmt_ctrl.bus_reg_base[i]==NULL, return, "ioremap failed\n");

		pmt_ctrl.cmn_reg_base[i] = pmt_ctrl.bus_reg_base[i];
	}

	//board type, 1 scale
	qos_settmr(1);

	reg_wr(pmt_ctrl.cmn_reg_base[pmt_ctrl.irqDomain] + MNT_INTR_EN, 0x1, (unsigned long)common_reg[pmt_ctrl.chipVer][pmt_ctrl.irqDomain] + MNT_INTR_EN);

   	PQE_Performance_Init();
	if (request_irq(bus_irq[pmt_ctrl.chipVer][pmt_ctrl.irqDomain], pmt_irq, IRQF_SHARED | IRQF_TRIGGER_HIGH, "BUS", (void*)&pmt_ctrl))
		printk(" [PMT] request_irq BUS in %s is failed\n", __F__);
	printk(" [PMT] Set %sBUS IRQ\n", (pmt_ctrl.irqDomain==L_QOS_IDX)?"L":"G");
   
    printk("pmt_init_conf completed\n");
}

void pmt_init_tbl(REG_LIST_T* addr_tbl, REG_MULTIPLE_T* value_tbl, REG_MULTIPLE_T* addr, UINT32 nData)
{
	int i;
	PMT_DEBUG("[PMT] ______________________ %s ______________________\n", __F__);

	addr_tbl->nData = nData;
	addr_tbl->Data	= (volatile void**)vmalloc(sizeof(volatile void*) * nData);
	PMT_CHECK_CODE(addr_tbl->Data==NULL, return, "out of memory\n");

	value_tbl->nData = nData;
	value_tbl->Data = (UINT32 *)vmalloc(sizeof(UINT32) * nData);
	PMT_CHECK_CODE(value_tbl->Data==NULL, return, "out of memory\n");

	for(i=0; i<addr_tbl->nData; i++)
	{
		addr_tbl->Data[i] = (volatile void*)ioremap((unsigned long)addr->Data[i], 4);
		PMT_CHECK_CODE(addr_tbl->Data[i]==NULL, return, "ioremap for 0x%08x failed\n", addr->Data[i]);
	}
}

void pmt_init_version(void)
{
	UINT32 i, temp_version;
	volatile void* reg;
	
	reg = (volatile void*)ioremap((unsigned long)CHIP_ID_REG, 4);
	PMT_CHECK_CODE(reg==NULL, return, "ioremap failed\n");
	
	temp_version = PMT_REG_RD(reg) & 0xFFFF;
	for(i = IDX_L18F_VER; i < IDX_MAX_VER; i++)
	{
		if(temp_version == chip_id[i])
		{
			pmt_ctrl.chipVer = i;
			break;
		}
	}
	
	if (reg)
		iounmap(reg);
}

void pmt_init_mode(void)
{
	volatile void* mode = (volatile void*)ioremap(CHIP_ID_REG, 4);
	PMT_CHECK_CODE(mode==NULL, return, "ioremap failed\n");

	//FPGA
	if((PMT_REG_RD(mode) & 0xF0000000) == 0xF0000000)
	{
		pmt_ctrl.bType = CMD_INIT_FPGA;
	}
	//Default : ASIC
	else
	{
		pmt_ctrl.bType = CMD_INIT_ASIC;
	}

	if (mode)
		iounmap(mode);
}

void pmt_read(REG_LIST_T* addr, REG_MULTIPLE_T* value)
{
    int i;
    PMT_DEBUG("[PMT] ______________________ %s ______________________\n", __F__);

    for(i=0; i<addr->nData; i++)
    {
		value->Data[i] = PMT_REG_RD(addr->Data[i]);
		//printk("reg(0x%08x) -> %08x\n", addr->Data[i], value->Data[i]);
    }
}

void pmt_scale(UINT32 scale)
{
	PMT_DEBUG("[PMT] ______________________ %s ______________________\n", __F__);
	change_scale(scale);
}

void pmt_write_reg(UINT32 *data, UINT32 nData, UINT32 regType)
{
	int i;
	volatile void* addr_reg;
	UINT32 addr_org;

	for(i = 0; i < nData; i += 2)
	{
		addr_org = *data++;
		addr_reg = (volatile void*)ioremap(addr_org , 4);
		PMT_CHECK_CODE(addr_reg==NULL, return, "ioremap failed\n");
	
		if (regType == O18_REG_WRITE_NO_CHECK)
			reg_wr_no_check(addr_reg, *data++, addr_org);
		else
			reg_wr(addr_reg, *data++, addr_org);
		
		if (addr_reg)
			iounmap(addr_reg);
	}
}

void pmt_vsync_start(UINT32 vsync_intr, UINT32 scale)
{
	int i;
	int o20_bus_vsync_intr = 0;
	PMT_DEBUG("[PMT] ______________________ %s ______________________\n", __F__);

	//BUS Timer
	if (vsync_intr == 0xFFFFFFFF)
	{
		change_scale(scale);
		bEnableVsyncBUSMode = 1;
	}
	else
	{
		bEnableVsyncBUSMode = 0;
		if(pmt_ctrl.chipVer == IDX_E60_VER)
		{
			change_scale(scale);
		}
		else if(pmt_ctrl.chipVer == IDX_O20_VER)
		{
			if (vsync_intr == 3)
				o20_bus_vsync_intr = 2;
			else if (vsync_intr == 2)
				o20_bus_vsync_intr = 3;

			//LBUS
			reg_wr(pmt_ctrl.cmn_reg_base[0] + MNT_VSYNC_INTR, o20_bus_vsync_intr, (unsigned long)common_reg[pmt_ctrl.chipVer][i] + MNT_VSYNC_INTR);
			//GBU
			reg_wr(pmt_ctrl.cmn_reg_base[1] + MNT_VSYNC_INTR, o20_bus_vsync_intr, (unsigned long)common_reg[pmt_ctrl.chipVer][i] + MNT_VSYNC_INTR);

			//CPU
			reg_wr(pmt_ctrl.cmn_reg_base[2] + MNT_VSYNC_INTR, vsync_intr, (unsigned long)common_reg[pmt_ctrl.chipVer][i] + MNT_VSYNC_INTR);
		}
		else
		{
			//enable vsync, disable timer
			//MNT_VSYNC_INTR -> 0, 1 : timer, 2 : vsync source(vdec), 3 : vsync destination(pqe)
			for(i = 0; i < QOS_MAX_IDX; i++)
			{
				reg_wr(pmt_ctrl.cmn_reg_base[i] + MNT_VSYNC_INTR, vsync_intr, (unsigned long)common_reg[pmt_ctrl.chipVer][i] + MNT_VSYNC_INTR);
			}
		}
	}

	mdelay(1000);
}

void pmt_vsync_stop(void)
{
	int i;
	PMT_DEBUG("[PMT] ______________________ %s ______________________\n", __F__);

	if (bEnableVsyncBUSMode == 1)
	{
		change_scale(1);
	}
	else
	{
		if(pmt_ctrl.chipVer == IDX_E60_VER)
		{
			change_scale(1);
		}
		else
		{
			for(i = 0; i < QOS_MAX_IDX; i++)
			{
				reg_wr(pmt_ctrl.cmn_reg_base[i] + MNT_VSYNC_INTR, 0, (unsigned long)common_reg[pmt_ctrl.chipVer][i] + MNT_VSYNC_INTR);
			}
		}
	}

	mdelay(1000);
}

void pmt_vsync_end(void)
{
	PMT_DEBUG("[PMT] ______________________ %s ______________________\n", __F__);

	reg_wr(pmt_ctrl.cmn_reg_base[pmt_ctrl.irqDomain] + MNT_INTR_EN, 0x1, (unsigned long)common_reg[pmt_ctrl.chipVer][pmt_ctrl.irqDomain] + MNT_INTR_EN);
	
	if (request_irq(bus_irq[pmt_ctrl.chipVer][pmt_ctrl.irqDomain], pmt_irq, IRQF_SHARED | IRQF_TRIGGER_HIGH, "BUS", (void*)&pmt_ctrl))
		printk(" [PMT] request_irq %sBUS in %s is failed\n", (pmt_ctrl.irqDomain==L_QOS_IDX)?"L":"G", __F__);
}

void pmt_fast_start(UINT32 *data)
{
	//[data]=> 0 : type, 1 : Burst_Len, 2 : Start Addr, 3 : End Addr, 4 : Base Addr, 7 : Data Width
	UINT32 rw_sel = (data[0]==2)?1:0;
	UINT32 burst_len = data[1];
	UINT32 start_addr = data[2];
	UINT32 end_addr = data[3];
	UINT32 data_width = data[5];
	UINT32 step_addr;

	volatile void* base_addr = (volatile void*)ioremap(data[4], 0x200);
	PMT_CHECK_CODE(base_addr==NULL, return, "ioremap failed\n");

	PMT_REG_WR(base_addr+0x130, 1<<4|1);    				// IP GATING ENABLE
    PMT_REG_WR(base_addr+0x100, 1);    						// FAST ENABLE
    PMT_REG_WR(base_addr+0x104, (0<<16)|(rw_sel<<4)|1); 	// INF_OP_CTRL INF_CNT/INF_MODE/INF_SW
    //PMT_REG_WR(base_addr+0x104, 0<<16|1<<4|0);    		// INF_OP_CTRL INF_CNT/INF_MODE/INF_SW
    PMT_REG_WR(base_addr+0x108, 0);    						// ID_INC_MODE
    PMT_REG_WR(base_addr+0x10C, 0);    						// SW_RESET
    PMT_REG_WR(base_addr+0x110, 0<<8|0<<4|1);    			// PATTERN CTRL RDATA_CHECK/INV/WDATA<-AWADDR : READ-> RDATA_CHECK 1, WRITE->RDATA_CHECK 0 , FULL INF1 mode -> RDATA_CHECK 0
    PMT_REG_WR(base_addr+0x114, 1<<28|0);    				// DELAY ZERO/SINGLE/CMD_SET

    PMT_REG_WR(base_addr+0x140, start_addr);    			// CMD0 START ADDR
    PMT_REG_WR(base_addr+0x144, end_addr);         			// MEM SIZE ALLOC?
    PMT_REG_WR(base_addr+0x148, start_addr+0x8);    		// CMD1 START ADDR
    PMT_REG_WR(base_addr+0x14C, end_addr+0x8);    			// MEM SIZE ALLOC?

    // FAST (Full)
    // 31 : R/W
    // 30:28 : Size
    // 27:24 : Length
    // 23 : Reserved
    // 22:21 : DDR row/column change
    // 20:16 : Multiple outstanding
    // 15:8 : User bit
    // 7:0 : ID bit

    // FAST (Lite)
    // 17:16 : Length (3:F / 2:7 / 1:3 / 0:0)
    // 12 : ID (0: all 0, 1: all 1)
    // 9:8 : DDR row/column change
    // 7:0 : User bit

    // FAST (Lite) TBD
    // 25:24 : Length (3:F / 2:7 / 1:3 / 0:0)
    // 23 : Reserved
    // 22:21 : DDR row/column change
    // 15:8 : User bit
    // 0 : ID (0: all 0, 1: all 1)

    if(data_width == 128)
    {
        PMT_REG_WR(base_addr+0x180,burst_len<<24|0xC01F0000);
        PMT_REG_WR(base_addr+0x184,burst_len<<24|0x401F0000);
        //PMT_REG_WR(base_addr+0x180,burst_len<<24|0xC01F0000|0x2<<21);
        //PMT_REG_WR(base_addr+0x184,burst_len<<24|0x401F0000|0x2<<21);
        step_addr = 16*(burst_len+1)/16;
        PMT_REG_WR(base_addr+0x150,step_addr<<8|step_addr);
    }
    else if(data_width == 64)
    {
        //PMT_REG_WR(base_addr+0x180,burst_len<<24|0xB0000000);
        //PMT_REG_WR(base_addr+0x184,burst_len<<24|0x30000000);
        PMT_REG_WR(base_addr+0x180,burst_len<<24|0xB09F0000);
        PMT_REG_WR(base_addr+0x184,burst_len<<24|0x309F0000);
        step_addr = 8*(burst_len+1)/16;
        PMT_REG_WR(base_addr+0x150,step_addr<<8|step_addr);
    }
    else if(data_width == 32)
    {
        PMT_REG_WR(base_addr+0x180,burst_len<<24|0xA09F0000);
        PMT_REG_WR(base_addr+0x184,burst_len<<24|0x209F0000);
        step_addr = 4*(burst_len+1)/16;
        PMT_REG_WR(base_addr+0x150,step_addr<<8|step_addr);
    }

	//WRITE
	if(data[0] == 0)
		PMT_REG_WR(base_addr, 0);
	//READ
	else
		PMT_REG_RD(base_addr);

	if (base_addr)
		iounmap(base_addr);
}

void pmt_fast_stop(UINT32 *data)
{
	//[data]=> 0 : type, 1 : Burst_Len, 2 : Start Addr, 3 : End Addr, 4 : Base Addr, 7 : Data Width
	volatile void* base_addr = (volatile void*)ioremap(data[4] , 0x200);
	PMT_CHECK_CODE(base_addr==NULL, return, "ioremap failed\n");

	//RW
	if(data[0] == 2)
    	PMT_REG_WR(base_addr+0x104, 0x10);
	else
    	PMT_REG_WR(base_addr+0x104, 0);

	if (base_addr)
		iounmap(base_addr);
}

void pmt_end(void)
{
	int i;

	PMT_DEBUG(" [PMT] ______________________ %s ______________________\n", __F__);

	free_irq(bus_irq[pmt_ctrl.chipVer][pmt_ctrl.irqDomain],(void*)&pmt_ctrl);
	reg_wr(pmt_ctrl.cmn_reg_base[pmt_ctrl.irqDomain] + MNT_INTR_EN, 0x0, (unsigned long)common_reg[pmt_ctrl.chipVer][pmt_ctrl.irqDomain] + MNT_INTR_EN);

	for(i = 0; i < QOS_MAX_IDX; i++)
	{
		if (pmt_ctrl.bus_reg_base[i])
			iounmap(pmt_ctrl.bus_reg_base[i]);
	}

	for(i = 0; i < addrIP.nData; i++)
	{
		if(addrIP.Data[i])
			iounmap(addrIP.Data[i]);
	}
	
	vfree(addrIP.Data);
	vfree(valueIP.Data);
}

#ifdef CONFIG_COMPAT
static long pmt_compat_ioctl (struct file* filp, unsigned int cmd, unsigned long arg)
{
	switch(cmd)
	{
		case IOCTL_PMT_INIT_TBL:
		case IOCTL_PMT_WRITE_REG:
		case IOCTL_PMT_VSYNC_START:
		case IOCTL_PMT_FAST_START:
		case IOCTL_PMT_FAST_STOP:
		case IOCTL_PMT_WRITE_REG_FORCE:
		{
			REG_MULTIPLE_T arg_buf;

			PMT_DEBUG("[PMT] compat_ioctl pointer pre-processing..\n");

			PMT_CHECK_CODE(copy_from_user((void *)&arg_buf, (void __user *)arg, sizeof(REG_MULTIPLE_T)),
					return -EFAULT, "copy_from_user error\n");

			arg_buf.Data = (UINT32*)(uintptr_t)arg_buf.compat_Data;

			PMT_CHECK_CODE(copy_to_user((void __user *)arg, (void *)&arg_buf, sizeof(REG_MULTIPLE_T)),
					return -EFAULT, "copy_to_user error\n");
		}
		break;

		default:
		{
			/* do nothing */
		}
		break;
	}

	return pmt_ioctl(filp, cmd, arg);
}
#endif

static long pmt_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	int i = 0;
	UINT32 regType = 0;
	UINT32 nData;
	UINT32 packetCmd;
	UINT32 *buf;
	PMT_DEBUG("ioctl : cmd 0x%08x, cmd_idx %d\n", cmd, (int)_IOC_NR(cmd));

	switch(cmd)
	{
		case IOCTL_PMT_INIT_VER:
			{
				int *version = (int *)vmalloc(sizeof(int));
				PMT_CHECK_CODE(version==NULL, return -EFAULT, "out of memory\n");
				
				PMT_CHECK_CODE(copy_from_user((void *)version, (void __user*)arg, sizeof(int)),
						return -EFAULT, "copy_from_user error\n");

				pmt_ctrl.chipVer = *version;
                vfree(version);
	
				if(pmt_ctrl.chipVer < 0)
					pmt_init_version();
				
				PMT_CHECK_CODE(copy_to_user((void __user*)arg, (void *)&pmt_ctrl.chipVer, sizeof(int)),
						return -EFAULT, "copy_to_user error\n");

				if(pmt_ctrl.chipVer == IDX_O18_VER)
				{
					apb_fail_addr = (volatile void*)ioremap((unsigned long)O18_APB_ERR_ADDR, 0x4);
					PMT_CHECK_CODE(apb_fail_addr==NULL, return -EFAULT, "ioremap failed\n");
				}
			}
			break;
		case IOCTL_PMT_INIT_MODE:
			{
				pmt_init_mode();
				PMT_CHECK_CODE(copy_to_user((void __user*)arg, (void*)&pmt_ctrl.bType, sizeof(UINT32)),
					return -EFAULT, "copy_to_user error\n");
			}
			break;
		case IOCTL_PMT_INIT_FREQ:
			{
				UINT32 *freqDomain = (UINT32 *)vmalloc(sizeof(UINT32));
				PMT_CHECK_CODE(freqDomain==NULL, return -EFAULT, "out of memory\n");
				
				PMT_CHECK_CODE(copy_from_user((void *)freqDomain, (void *)arg, sizeof(UINT32)),
						return -EFAULT, "copy_from_user error\n");

				pmt_ctrl.freqDomain = *freqDomain;
				//E60 : only LBUS
				if(pmt_ctrl.chipVer == IDX_E60_VER)
					pmt_ctrl.freqDomain = 0x1;
				
				if((pmt_ctrl.freqDomain & 0x1) == 0x1)
					pmt_ctrl.irqDomain = L_QOS_IDX;
				else
					pmt_ctrl.irqDomain = G_QOS_IDX;

                vfree(freqDomain);
			}
			break;
		case IOCTL_PMT_INIT_CONF:
			{
				UINT32 *bType = (UINT32 *)vmalloc(sizeof(UINT32));
				PMT_CHECK_CODE(bType==NULL, return -EFAULT, "out of memory\n");
				
				PMT_CHECK_CODE(copy_from_user((void *)bType, (void __user*)arg, sizeof(UINT32)),
						return -EFAULT, "copy_from_user error\n");
				
				pmt_ctrl.func.init_conf(*bType);
                vfree(bType);
			}
			break;
		case IOCTL_PMT_INIT_TBL:
			{
				REG_MULTIPLE_T init;
				PMT_CHECK_CODE(copy_from_user((void *)&init, (void __user *)arg, sizeof(REG_MULTIPLE_T)),
						return -EFAULT, "copy_from_user error\n");

				nData 		= init.nData;
				packetCmd	= init.cmd;
				buf			= (UINT32*)vmalloc((sizeof(UINT32)*nData));
				PMT_CHECK_CODE(buf==NULL, return -EFAULT, "out of memory\n");

				PMT_CHECK_CODE(copy_from_user(buf, (void __user *)init.Data, sizeof(UINT32)*init.nData),
						return -EFAULT, "copy_from_user error\n");

				init.Data = (UINT32*)vmalloc(sizeof(UINT32)*nData);
				PMT_CHECK_CODE(init.Data==NULL, return -EFAULT, "out of memory\n");

				memcpy(init.Data, buf,sizeof(UINT32)*nData);

				if((packetCmd == CMD_INIT_FPGA) || (packetCmd == CMD_INIT_ASIC))
				{
					pmt_ctrl.func.init_tbl(&addrIP, &valueIP, &init, nData);
				}
				else //CMD_READ_REG
				{
					pmt_ctrl.func.init_tbl(&addrReg, &valueReg, &init, nData);
					vfree(init.Data);
				}
				vfree(buf);
			}
			break;
		case IOCTL_PMT_READ_REG:
			{
				pmt_ctrl.func.read(&addrReg, &valueReg);
	
				PMT_CHECK_CODE(copy_to_user((void __user*)arg, (void*)valueReg.Data, sizeof(UINT32)* valueReg.nData),
						return -EFAULT, "copy_to_user error\n");
	
				for(i = 0; i < addrReg.nData; i++)
				{
					if(addrReg.Data[i])
						iounmap(addrReg.Data[i]);
				}
	
				vfree(addrReg.Data);
				//vfree(addrReg.reg);
				vfree(valueReg.Data);
			}
			break;
		case IOCTL_PMT_SCALE:
			{
				UINT32 *scale = (UINT32 *)vmalloc(sizeof(UINT32));
				PMT_CHECK_CODE(scale==NULL, return -EFAULT, "out of memory\n");
				
				PMT_CHECK_CODE(copy_from_user((void *)scale, (void __user*)arg, sizeof(UINT32)),
						return -EFAULT, "copy_from_user error\n");
				
				pmt_ctrl.func.scale(*scale);
                vfree(scale);
			}
			break;
		case IOCTL_PMT_READ:
			{
				pmt_ctrl.func.read(&addrIP, &valueIP);
				
				PMT_CHECK_CODE(copy_to_user((void __user*)arg, (void*)valueIP.Data, sizeof(UINT32)*valueIP.nData),
						return -EFAULT, "copy_to_user error\n");
			}
			break;
		case IOCTL_PMT_WRITE_REG_FORCE:
			regType = O18_REG_WRITE_NO_CHECK;
			/*break; <-- go on*/
		case IOCTL_PMT_WRITE_REG:
			{
				REG_MULTIPLE_T reg;

				PMT_CHECK_CODE(copy_from_user((void *)&reg, (void __user *)arg, sizeof(REG_MULTIPLE_T)),
						return -EFAULT, "copy_from_user error\n");

				nData = reg.nData;
				buf = (UINT32*)vmalloc(sizeof(UINT32)*nData);

				PMT_CHECK_CODE(copy_from_user(buf, (void __user *)reg.Data, sizeof(UINT32) * nData),
						return -EFAULT, "copy_from_user error\n");

				reg.Data = (UINT32 *)vmalloc(sizeof(UINT32)*nData);
				memcpy(reg.Data, buf,sizeof(UINT32)*nData);

				pmt_ctrl.func.write_reg(reg.Data, nData, regType);

				vfree(reg.Data);
				vfree(buf);
			}
			break;
		case IOCTL_PMT_VSYNC_START:
			{
				REG_MULTIPLE_T vsync;

				PMT_CHECK_CODE(copy_from_user((void *)&vsync, (void __user *)arg, sizeof(REG_MULTIPLE_T)),
						return -EFAULT, "copy_from_user error\n");

				nData = vsync.nData;
				packetCmd = vsync.cmd;
				buf = (UINT32*)vmalloc(sizeof(UINT32)*nData);
				PMT_CHECK_CODE(buf==NULL, return -EFAULT, "out of memory\n");

				PMT_CHECK_CODE(copy_from_user(buf, (void __user *)vsync.Data, sizeof(UINT32)*vsync.nData),
						return -EFAULT, "copy_from_user error\n");

				vsync.Data = (UINT32 *)vmalloc(sizeof(UINT32)*nData);
				PMT_CHECK_CODE(vsync.Data==NULL, return -EFAULT, "out of memory\n");

				memcpy(vsync.Data,buf,sizeof(UINT32)*nData);
				pmt_ctrl.func.vsync_start(vsync.Data[1], vsync.Data[2]);

				vfree(vsync.Data);
				vfree(buf);
			}
			break;
		case IOCTL_PMT_VSYNC_STOP:
			{
				pmt_ctrl.func.vsync_stop();
			}
			break;
		case IOCTL_PMT_VSYNC_END:
			{
				pmt_ctrl.func.vsync_end();
			}
			break;
		case IOCTL_PMT_PQE_SPEED:
			{
				UINT32 data;
				volatile void* reg_base;
				UINT32 *reg = (UINT32 *)vmalloc(sizeof(UINT32));
				PMT_CHECK_CODE(reg==NULL, return -EFAULT, "out of memory\n");

				PMT_CHECK_CODE(copy_from_user((void *)reg, (void *)arg, sizeof(UINT32)),
						return -EFAULT, "copy_from_user error\n");

				reg_base = (volatile void*)ioremap(*reg, 0x4);
				PMT_CHECK_CODE(reg_base==NULL, return -EFAULT, "ioremap failed\n");
				data = PMT_REG_RD(reg_base);

				vfree(reg);
				if(reg_base)
					iounmap(reg_base);

				PMT_CHECK_CODE(copy_to_user((void __user*)arg, (void *)&data, sizeof(UINT32)),
						return -EFAULT, "copy_to_user error\n");
			}
			break;
		case IOCTL_PMT_BUS_CLOCK:
			{
				UINT32 data;
				//1. LBUS
				data = PMT_REG_RD(pmt_ctrl.cmn_reg_base[0] + rf_timer_init[pmt_ctrl.chipVer]);
				//2. if (LBUS = 0) GBUS
				if (data == 0)
					data = PMT_REG_RD(pmt_ctrl.cmn_reg_base[1] + rf_timer_init[pmt_ctrl.chipVer]);

				PMT_CHECK_CODE(copy_to_user((void __user*)arg, (void *)&data, sizeof(UINT32)),
						return -EFAULT, "copy_to_user error\n");
			}
			break;
		case IOCTL_PMT_FAST_START:
			{
				REG_MULTIPLE_T reg;

				PMT_CHECK_CODE(copy_from_user((void *)&reg, (void __user *)arg, sizeof(REG_MULTIPLE_T)),
						return -EFAULT, "copy_from_user error\n");

				nData = reg.nData;
				buf = (UINT32*)vmalloc(sizeof(UINT32)*nData);
				PMT_CHECK_CODE(buf==NULL, return -EFAULT, "out of memory\n");

				PMT_CHECK_CODE(copy_from_user(buf, (void __user *)reg.Data, sizeof(UINT32) * nData),
						return -EFAULT, "copy_from_user error\n");

				reg.Data = (UINT32 *)vmalloc(sizeof(UINT32)*nData);
				PMT_CHECK_CODE(reg.Data==NULL, return -EFAULT, "out of memory\n");

				memcpy(reg.Data,buf,sizeof(UINT32)*nData);
				pmt_fast_start(reg.Data);
				vfree(reg.Data);
				vfree(buf);
			}
			break;
		case IOCTL_PMT_APB_ERROR:
			{
				pmt_apb_error_clear();
			}
			break;
		case IOCTL_PMT_FAST_STOP:
			{
				REG_MULTIPLE_T reg;


				PMT_CHECK_CODE(copy_from_user((void *)&reg, (void __user *)arg, sizeof(REG_MULTIPLE_T)),
						return -EFAULT, "copy_from_user error\n");

				nData = reg.nData;
				buf = (UINT32*)vmalloc(sizeof(UINT32)*nData);
				PMT_CHECK_CODE(buf==NULL, return -EFAULT, "out of memory\n");

				PMT_CHECK_CODE(copy_from_user(buf, (void __user *)reg.Data, sizeof(UINT32) * nData),
						return -EFAULT, "copy_from_user error\n");

				reg.Data = (UINT32 *)vmalloc(sizeof(UINT32)*nData);
				PMT_CHECK_CODE(reg.Data==NULL, return -EFAULT, "out of memory\n");

				memcpy(reg.Data,buf,sizeof(UINT32)*nData);
				pmt_fast_stop(reg.Data);

				vfree(reg.Data);
				vfree(buf);
			}
			break;
		case IOCTL_PMT_END:
			{
				pmt_ctrl.func.end();
			}
			break;
		case IOCTL_PMT_EXIT:
			{
				if((pmt_ctrl.chipVer == IDX_O18_VER) && (apb_fail_addr != 0))
					iounmap(apb_fail_addr);
			}
			break;

		default:
		{
			PMT_ERROR("unknown ioctl\n");
			return -EFAULT;
		}
		break;
	}

	return 0;
}
#endif /*_PERF_MON_TARGET_DRV_C_*/
