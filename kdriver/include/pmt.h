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

/*
    @code
    ASD Group, SystemIC Center, LG Electronics
    @endcode
    @file	pmt.h

    @author	hyunsoo0802.lim@lge.com
    @date	2015/01/01
    @brief
    		LG SoC performance monitoring target header file.

*/
#ifndef _PERF_MON_TARGET_H_
#define _PERF_MON_TARGET_H_

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/
#undef	USE_BASE_TYPES_H

#define	O18_REG_WRITE_NO_CHECK		1

/*----------------------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------------------*/
#ifdef CONFIG_COMPAT
#include <linux/compat.h>
#endif

#ifdef USE_BASE_TYPES_H
#include "base_types.h"
#endif

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/
#define	PMT_MODULE_NAME			"perfmon"
#define	PMT_MAJOR_NUM			1261
#define	PMT_DEV_NAME			"/dev/perfmon"

//Max APB based on E60	: 2917
/*
Bandwidth 	: 864
Latency 	: 816
Pending 	: 164
PQE 		: 16
MPROT 		: 402
PRIORITY 	: 67
ARBITER		: 580
LOWPOWER	:8
*/

//Max DDRC APB based on E60	: 462
/*
DDRC_MON		: 204
DDRC_MON_CONF	: 45
DDRC_MON_LP		: 57
DDRC_MON_DRAM	: 156
*/

//14336 > 13516(=(2917 + 462) * 4)
#define MAXPKTSIZE			14336	//14KBytes
#define MAXBUFSIZE			1460

#define CLIENT_MAX				2

#define MHz						1000000

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/
#ifndef TRUE
#define TRUE					1
#endif

#ifndef FALSE
#define FALSE					0
#endif

#ifndef RET_OK
#define RET_OK					0
#endif

#ifndef RET_ERROR
#define RET_ERROR				-1
#endif

#ifndef __F__
#define __F__					__FUNCTION__
#endif
#ifndef __L__
#define __L__					__LINE__
#endif
#ifndef __FL__
#define __FL__					__FILE__
#endif

/** simple form of aligned(v) attribute. __aligned(x) is defined at kernel/incldue/linux/compiler-gcc.h */
#ifdef  __aligned
#undef  __aligned
#endif

#define __aligned(x)            __attribute__((aligned(x)))


#ifndef __CHECK_IF_ERROR
#define __CHECK_IF_ERROR(__checker,__if_output,__if_action,fmt,args...) \
{ \
	if (unlikely(__checker)) { \
		__if_output(fmt,##args); \
		__if_action; \
	} \
}
#endif

#define PMT_REG_RD(addr)		(*(volatile UINT32*)(addr))
#define PMT_REG_WR(addr,value)	(*(volatile UINT32*)(addr)) = (UINT32)(value)

#define MHz						1000000

#define	PMT_IOC_MAGIC				'p'
#define IOCTL_PMT_INIT_VER			_IOWR(PMT_IOC_MAGIC, 0, int)
#define IOCTL_PMT_INIT_FREQ			_IOW(PMT_IOC_MAGIC, 1, UINT32)
#define IOCTL_PMT_INIT_MODE			_IOR(PMT_IOC_MAGIC, 2, UINT32)
#define IOCTL_PMT_INIT_CONF			_IOW(PMT_IOC_MAGIC, 3, UINT32)
#define IOCTL_PMT_INIT_TBL			_IOW(PMT_IOC_MAGIC, 4, REG_MULTIPLE_T)
#define IOCTL_PMT_READ				_IOR(PMT_IOC_MAGIC, 5, UINT64)			// change U32 to U64 to hold pointer to array in both aarch32 and aarch64
#define IOCTL_PMT_READ_REG			_IOR(PMT_IOC_MAGIC, 6, UINT64)			// change U32 to U64 to hold pointer to array in both aarch32 and aarch64
#define IOCTL_PMT_WRITE_REG			_IOW(PMT_IOC_MAGIC, 7, REG_MULTIPLE_T)
#define IOCTL_PMT_WRITE_REG_FORCE	_IOW(PMT_IOC_MAGIC, 8, REG_MULTIPLE_T)
#define IOCTL_PMT_SCALE		    	_IOW(PMT_IOC_MAGIC, 9, UINT32)
#define IOCTL_PMT_VSYNC_START    	_IOW(PMT_IOC_MAGIC, 10, REG_MULTIPLE_T)
#define IOCTL_PMT_VSYNC_STOP    	_IO(PMT_IOC_MAGIC, 11)
#define IOCTL_PMT_VSYNC_END	    	_IO(PMT_IOC_MAGIC, 12)
#define IOCTL_PMT_STOP				_IO(PMT_IOC_MAGIC, 13)
#define IOCTL_PMT_FAST_START		_IOW(PMT_IOC_MAGIC, 14, REG_MULTIPLE_T)
#define IOCTL_PMT_FAST_STOP			_IOW(PMT_IOC_MAGIC, 15, REG_MULTIPLE_T)
#define IOCTL_PMT_END		    	_IO(PMT_IOC_MAGIC, 16)
#define IOCTL_PMT_PQE_SPEED		   	_IOWR(PMT_IOC_MAGIC, 17, UINT32)
#define IOCTL_PMT_APB_ERROR		   	_IO(PMT_IOC_MAGIC, 18)
#define IOCTL_PMT_BUS_CLOCK		   	_IOR(PMT_IOC_MAGIC, 19, UINT32)
#define IOCTL_PMT_EXIT			   	_IO(PMT_IOC_MAGIC, 20)

#define STX						0xFD
#define ETX						0xFE

#define PKT_RECV_CONTINUE		0
#define PKT_RECV_COMPLETE		1

#define PKT_RECV_ERR_STX		-1
#define PKT_RECV_ERR_PSIZE		-2
#define PKT_RECV_ERR_CHKSUM		-3
#define PKT_RECV_ERR_ETX		-4

/*
; Interrupt information for lgbus
*/
#define IRQ_GIC_START			32
#define M16_IRQ_CCI400_TIMER	89
#define M16_IRQ_LBUS_TIMER		90
#define M16_IRQ_GBUS_TIMER		91

#define IRQ_CCI_TIMER			(M16_IRQ_CCI400_TIMER + IRQ_GIC_START)
#define IRQ_LBUS_TIMER			(M16_IRQ_LBUS_TIMER + IRQ_GIC_START)
#define IRQ_GBUS_TIMER			(M16_IRQ_GBUS_TIMER + IRQ_GIC_START)

#define M16_PQE_BASE			0xC800C000
#define	O18_APB_ERR_ADDR		0xC9861404		//TCON Warning Address [31:16]

#define MNT_RF_TIMER_SELECTION     	0x2
#define MNT_CPU_TIMER_INIT_VALUE    0x244
#define MNT_PERI_TIMER_INIT_VALUE   0x24C

#define MNT_INTR_EN       		0x14
#define MNT_INTR_CLR 	      	0x1C

#define MNT_VSYNC_INTR 	   		0x28

#define CHIP_ID_REG				0xFD301000
#define REVISION_REG			0xFD301004

#define COLOR_RED				"\x1b[1;31m"
#define COLOR_BLUE				"\x1b[1;34m"
#define COLOR_NONE				"\x1b[0m"

#ifndef BOOLEAN
typedef unsigned char			BOOLEAN;
#endif
#ifndef UINT8
typedef unsigned char			UINT8;
#endif
#ifndef UINT16
typedef unsigned short			UINT16;
#endif
#ifndef UINT32
typedef unsigned int			UINT32;
#endif
#ifndef UINT64
typedef unsigned long long		UINT64;
#endif

/*----------------------------------------------------------------------------------------
    Type Definitions
----------------------------------------------------------------------------------------*/
typedef enum
{
	IDX_M16_VER = 0,
	IDX_M16P_VER,
	IDX_L18F_VER,
	IDX_O18_VER,
	IDX_M16P3_VER,
	IDX_O20_VER,
	IDX_F20_VER,
	IDX_E60_VER,
	IDX_MAX_VER
}
CHIP_VER_E;

char chip_name[IDX_MAX_VER][10] =
{
	"m16",
	"m16p",
	"l18f",
	"o18",
	"m16p3",
	"o20",
	"f20",		//Companion Chip
	"e60",
};

unsigned int chip_id[IDX_MAX_VER] =
{
	0x1312,
	0x1313,
	0x1411,	
	0x1211,
	0x1314,
	0x1212,
	0x1125,		//Companion Chip
	0x1811,
};

typedef enum
{
	BUS_FREQ_IDX,
	CPU_FREQ_IDX,
	PERI_FREQ_IDX,
	FREQ_MAX_IDX
}
FREQ_IDX_E;

unsigned int common_reg[IDX_MAX_VER][3] =
{
	{	//M16
		0xC8820000,		//LBUS
		0xC8100000,		//GBUS
		0xFD300000		//CCI
	},
	{	//M16P
		0xC9820000,		//LBUS
		0xC9100000,	    //GBUS
		0xC9231600		//CPU
	},
	{	//L18F
		0xC9820000,		//LBUS
		0xC9820000,	    //Fake
		0xC9231620		//CPU
	},
	{	//O18
		0xC9860000,		//LBUS
		0xC97F0000,	    //GBUS
		0xC7FF1000		//CPU
	},
	{	//M16P3
		0xC9820000,		//LBUS
		0xC9100000,	    //GBUS
		0xC9231000		//CPU
	},
	{	//O20
		0xC9820000,		//LBUS
		0xC9210000,	    //GBUS
		0xC9231000		//CPU
	},
	{	//F20 : Fake
		0xC9820000,		//LBUS
		0xC9210000,	    //GBUS
		0xC9231000		//CPU
	},
	{	//E60
		0xC9820000,		//LBUS_N
		0xC9820400,	    //LBUS_S
		0xC3032000		//CPU
	},
};

unsigned int freq[IDX_MAX_VER][3][2] =
{
	{	//M16
		{ 8, 396 },	//BUS_FREQ
		{ 8, 468 }, //CPU_FREQ
		{ 8, 198 }	//PERI_FREQ
	},
	{	//M16P
		{ 8, 396 },	//L BUS_FREQ
		{ 8, 396 },	//G BUS_FREQ
		{ 8, 198 }	//CPU_FREQ
	},
	{	//L18F
		{ 5, 264 },	//L BUS_FREQ
		{ 5, 264 }, //FAKE
		{ 5, 198 }	//CPU_FREQ
	},
	{	//O18
		{ 5, 396 },	//L BUS_FREQ
		{ 5, 396 },	//G BUS_FREQ
		{ 5, 198 }	//CPU_FREQ
	},
	{	//M16P3
		{ 8, 396 },	//L BUS_FREQ
		{ 8, 396 },	//G BUS_FREQ
		{ 8, 198 }	//CPU_FREQ
	},
	{	//O20
		{ 5, 400 },	//L BUS_FREQ
		{ 5, 400 },	//G BUS_FREQ
		{ 5, 200 }	//CPU_FREQ
	},
	{	//F20 : Fake
		{ 5, 400 },	//L BUS_FREQ
		{ 5, 400 },	//G BUS_FREQ
		{ 5, 200 }	//CPU_FREQ
	},
	{	//E60
		{ 5, 400 },	//L BUS_FREQ
		{ 5, 400 },	//L BUS_FREQ
		{ 5, 200 },	//CPU_FREQ
	},

};

unsigned int fpga_ratio[IDX_MAX_VER] =
{
	50, 	//M16
	50, 	//M16P
	50, 	//L18F
	80,		//O18
	50,		//M16P3
	80,		//O20
	80,		//F20 : Fake
	80,		//E60
};

unsigned int rf_timer_init[IDX_MAX_VER]	= 
{
	0x08, 	//M16
	0x20,	//M16P
	0x20,	//L18F
	0x20,	//O18
	0x20,	//M16P3
	0x20,	//O20
	0x20,	//F20 : Fake
	0x20,	//E60
};

unsigned int bus_irq[IDX_MAX_VER][2]	= 
{
//  LBUS  GBUS
	{122, 123}, 	//M16
	{122, 123},		//M16P
	{122,	0},		//L18F
	{103, 111},		//O18
	{139, 121},		//M16P3
	{139, 121},		//O20
	{139, 121},		//F20 : Fake
	{150, 150},		//E60 (LBUS, LBUS)
};

typedef enum
{
	SZ_STX = 		1,
	SZ_PSIZE = 		2,
	SZ_CMD = 		1,
	SZ_HEADER =     SZ_STX + SZ_PSIZE + SZ_CMD,
	SZ_CHKSUM = 	1,
	SZ_ETX = 		1,
	SZ_TAIL =		SZ_CHKSUM + SZ_ETX,
	SZ_METADATA =	SZ_HEADER + SZ_TAIL
}
PACKET_SIZEBYTE_T;

typedef enum
{
	IDX_STX = 0,
	IDX_PSIZE = SZ_STX,
	IDX_CMD = SZ_STX + SZ_PSIZE,
	IDX_PAYLOAD = SZ_STX + SZ_PSIZE + SZ_CMD
}
PACKET_IDX_E;

typedef enum
{
	CMD_INIT_FPGA = 		0x00,
	CMD_INIT_ASIC = 		0x01,
	CMD_CHIP_SET =	 		0x02,
	CMD_INIT_BW =	 		0x03,
	CMD_START =     		0x04,
	CMD_STOP =      		0x05,
	CMD_APB_ERROR =    		0x06,
	CMD_WRITE_REG = 		0x10,
	CMD_WRITE_ONLY = 		0x11,
	CMD_WRITE_FORCE = 		0x12,
	CMD_READ =      		0x20,
	CMD_READ_REG =  		0x21,
	CMD_READ_PORT = 		0x22,
	CMD_READ_SLOT = 		0x23,
	CMD_READ_LIMIT = 		0x24,
	CMD_READ_LOWP = 		0x25,
	CMD_READ_ARB = 			0x26,
	CMD_READ_PND_LIMIT= 	0x27,
	CMD_READ_PRT= 			0x28,
	CMD_READ_REGL= 			0x29,
	CMD_READ_DDRC_PERIOD=	0x2A,
	CMD_READ_DDRC_PERF=		0x2B,
	CMD_SCALE =    			0x30,
	CMD_VSYNC_START =		0x40,
	CMD_VSYNC_END =			0x41,
	CMD_VSYNC_DATA =		0x42,
	CMD_VSYNC_PQE =	    	0x43,
	CMD_VSYNC_VDEC =		0x44,
	CMD_FAST_START =		0x50,
	CMD_FAST_STOP =			0x51,
	CMD_ADDR_SWITCH =		0x52,
	CMD_MEM_PROT_SET =		0x53,
	CMD_MEM_PROT_DATA =		0x54,
	CMD_BW_BALANCER =		0x55,
	CMD_DDRC_PERF_START =	0x60,
	CMD_DDRC_PERF_END =		0x6F,
	CMD_END =	    		0xF0,
	CMD_FAIL =      		0xFF
}
PACKET_CMD_E;

typedef struct
{
	UINT8	Stx;
	UINT16	Psize;
	UINT8	Cmd;
	UINT32*	Data;
	UINT32	Addr;
	UINT8	ChkSum;
	UINT8	Etx;
	UINT32 	DataSize;
	UINT32	nData;
}
PACKET_RECV_INFO_T;

typedef enum {
	L_QOS_IDX,
	G_QOS_IDX,
	CCI_QOS_IDX,
	QOS_MAX_IDX
}
QOS_IDX_E;

typedef enum {
	L_MEM_IDX,
	G_MEM_IDX,
	MEM_MAX_IDX
}
MEM_IDX_E;

typedef enum
{
	READ_IP_IDX,
	READ_PORT_IDX
}
READ_TYPE_IDX_E;

typedef struct
{
	UINT32 addr;
	UINT32 value;
}
REG_SINGLE_T;


typedef struct
{
	UINT32 cmd;
	UINT32 nData;
	union
	{
		UINT32*	Data;			// 32bit array to hold register list or register value
		UINT32	compat_Data;
		UINT64	sizer;			// 64bit sizer for aarch64 kernel
	};
}
REG_MULTIPLE_T;

typedef struct
{
	UINT32			xxx;		// dummy
	UINT32			nData;
	volatile void** Data; 		// array to hold ioremapped register list (pointer to volatile void*)
}
REG_LIST_T;

typedef struct {
	void (*init_conf)(UINT32 bType);
	void (*scale)(UINT32 data);
	void (*init_tbl)(REG_LIST_T* addr_tbl, REG_MULTIPLE_T* value_tbl, REG_MULTIPLE_T* addr, UINT32 nData);
	void (*read)(REG_LIST_T* addr, REG_MULTIPLE_T* value);
	void (*write_reg)(UINT32 *data, UINT32 nData, UINT32 regType);
	void (*vsync_start)(UINT32 vsync_intr, UINT32 scale);
	void (*vsync_stop)(void);
	void (*vsync_end)(void);
	void (*end)(void);
}
pmt_ops_t;

#endif /*_PERF_MON_TARGET_H_*/
