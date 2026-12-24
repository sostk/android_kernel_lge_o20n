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
 *  Brief description.
 *  Detailed description starts here.
 *
 *  @author     won.hur
 *  @version    1.0
 *  @date       2019-03-25
 *  @note       Additional information.
 */

#ifndef	_HDMI21_RX_MISC_H_
#define	_HDMI21_RX_MISC_H_

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------------------*/


#ifdef	__cplusplus
extern "C"
{
#endif /* __cplusplus */

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/
/**
 * Bit field mask
 * @param m	width
 * @param n shift
 */
#ifndef MSK
#define MSK(m, n)		(((1 << (m)) - 1) << (n))
#endif

/**
 * Bit mask
 * @param n shift
 */
#ifndef BIT
#define BIT(n)			MSK(1, (n))
#endif


#define HDMI21_RX_MISC_APB_MASK_TOP			BIT(0)
#define HDMI21_RX_MISC_APB_MASK_LINK		BIT(1)
#define HDMI21_RX_MISC_APB_MASK_ALED		BIT(2)
#define HDMI21_RX_MISC_APB_MASK_PHYPDC		BIT(3)
#define HDMI21_RX_MISC_APB_MASK_PHYPOSTDR	BIT(4)

#define HDMI21_MISC_CTA861G_IDX_CNT	(154)
/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    Type Definitions
----------------------------------------------------------------------------------------*/
typedef struct
{
	UINT32 vic;
	UINT32 Hactive;
	UINT32 Vactive;
	UINT32 isInterlaced;
	UINT32 Htotal;
	UINT32 Hblank;
	UINT32 Vtotal;
	UINT32 Vblank;
	UINT32 Vfreq;
	UINT32 Hfront;
	UINT32 Hsync;
	UINT32 Hback;
	UINT32 Vfront;
	UINT32 Vsync;
	UINT32 Vback;
} HDMI21_MISC_VIC_TABLE_T;
/*----------------------------------------------------------------------------------------
	Extern Function Prototype Declaration
----------------------------------------------------------------------------------------*/
/* IRQ handler for 5V detector */
irqreturn_t HDMI21_HAL_RX0_Top_IRQ_Handler(int irq, void *dev_id, struct pt_regs *regs);
irqreturn_t HDMI21_HAL_RX1_Top_IRQ_Handler(int irq, void *dev_id, struct pt_regs *regs);
irqreturn_t HDMI21_HAL_RX2_Top_IRQ_Handler(int irq, void *dev_id, struct pt_regs *regs);
irqreturn_t HDMI21_HAL_RX3_Top_IRQ_Handler(int irq, void *dev_id, struct pt_regs *regs);
irqreturn_t HDMI21_HAL_RX4_Top_IRQ_Handler(int irq, void *dev_id, struct pt_regs *regs);

irqreturn_t HDMI21_HAL_RX0_Link_IRQ_Handler(int irq, void *dev_id, struct pt_regs *regs);
irqreturn_t HDMI21_HAL_RX1_Link_IRQ_Handler(int irq, void *dev_id, struct pt_regs *regs);
irqreturn_t HDMI21_HAL_RX2_Link_IRQ_Handler(int irq, void *dev_id, struct pt_regs *regs);
irqreturn_t HDMI21_HAL_RX3_Link_IRQ_Handler(int irq, void *dev_id, struct pt_regs *regs);
irqreturn_t HDMI21_HAL_RX4_Link_IRQ_Handler(int irq, void *dev_id, struct pt_regs *regs);

void HDMI21_HAL_RX0_Enable_Top_IRQ(int bOnOff);
void HDMI21_HAL_RX1_Enable_Top_IRQ(int bOnOff);
void HDMI21_HAL_RX2_Enable_Top_IRQ(int bOnOff);
void HDMI21_HAL_RX3_Enable_Top_IRQ(int bOnOff);
void HDMI21_HAL_RX4_Enable_Top_IRQ(int bOnOff);

void HDMI21_HAL_RX0_Enable_Link_IRQ(int bOnOff);
void HDMI21_HAL_RX1_Enable_Link_IRQ(int bOnOff);
void HDMI21_HAL_RX2_Enable_Link_IRQ(int bOnOff);
void HDMI21_HAL_RX3_Enable_Link_IRQ(int bOnOff);
void HDMI21_HAL_RX4_Enable_Link_IRQ(int bOnOff);


/* TOP ctrl read/write reg */
UINT32 HDMI21_HAL_Rx_TOP_Read_Port0(UINT32 addr);
UINT32 HDMI21_HAL_Rx_TOP_Read_Port1(UINT32 addr);
UINT32 HDMI21_HAL_Rx_TOP_Read_Port2(UINT32 addr);
UINT32 HDMI21_HAL_Rx_TOP_Read_Port3(UINT32 addr);
UINT32 HDMI21_HAL_Rx_TOP_Read_Port4(UINT32 addr);

void   HDMI21_HAL_Rx_TOP_Write_Port0(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_TOP_Write_Port1(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_TOP_Write_Port2(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_TOP_Write_Port3(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_TOP_Write_Port4(UINT32 addr, UINT32 data);

/* Always On EDID read/write/reg */
UINT32 HDMI21_HAL_Rx_ALED_Read_Port0(UINT32 addr);
UINT32 HDMI21_HAL_Rx_ALED_Read_Port1(UINT32 addr);
UINT32 HDMI21_HAL_Rx_ALED_Read_Port2(UINT32 addr);
UINT32 HDMI21_HAL_Rx_ALED_Read_Port3(UINT32 addr);
UINT32 HDMI21_HAL_Rx_ALED_Read_Port4(UINT32 addr);

void   HDMI21_HAL_Rx_ALED_Write_Port0(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_ALED_Write_Port1(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_ALED_Write_Port2(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_ALED_Write_Port3(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_ALED_Write_Port4(UINT32 addr, UINT32 data);

/* Link CTRL read/write reg */
UINT32 HDMI21_HAL_Rx_LINK_Read_Port0(UINT32 addr);
UINT32 HDMI21_HAL_Rx_LINK_Read_Port1(UINT32 addr);
UINT32 HDMI21_HAL_Rx_LINK_Read_Port2(UINT32 addr);
UINT32 HDMI21_HAL_Rx_LINK_Read_Port3(UINT32 addr);
UINT32 HDMI21_HAL_Rx_LINK_Read_Port4(UINT32 addr);

void HDMI21_HAL_Rx_LINK_Write_Port0(UINT32 addr, UINT32 data);
void HDMI21_HAL_Rx_LINK_Write_Port1(UINT32 addr, UINT32 data);
void HDMI21_HAL_Rx_LINK_Write_Port2(UINT32 addr, UINT32 data);
void HDMI21_HAL_Rx_LINK_Write_Port3(UINT32 addr, UINT32 data);
void HDMI21_HAL_Rx_LINK_Write_Port4(UINT32 addr, UINT32 data);



UINT32 HDMI21_HAL_Rx_PhyPDC_Read_Port0(UINT32 addr);
UINT32 HDMI21_HAL_Rx_PhyPDC_Read_Port1(UINT32 addr);
UINT32 HDMI21_HAL_Rx_PhyPDC_Read_Port2(UINT32 addr);
UINT32 HDMI21_HAL_Rx_PhyPDC_Read_Port3(UINT32 addr);
UINT32 HDMI21_HAL_Rx_PhyPDC_Read_Port4(UINT32 addr);

void   HDMI21_HAL_Rx_PhyPDC_Write_Port0(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_PhyPDC_Write_Port1(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_PhyPDC_Write_Port2(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_PhyPDC_Write_Port3(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_PhyPDC_Write_Port4(UINT32 addr, UINT32 data);

UINT32 HDMI21_HAL_Rx_PhyDR_Read_Port0(UINT32 addr);
UINT32 HDMI21_HAL_Rx_PhyDR_Read_Port1(UINT32 addr);
UINT32 HDMI21_HAL_Rx_PhyDR_Read_Port2(UINT32 addr);
UINT32 HDMI21_HAL_Rx_PhyDR_Read_Port3(UINT32 addr);
UINT32 HDMI21_HAL_Rx_PhyDR_Read_Port4(UINT32 addr);

void   HDMI21_HAL_Rx_PhyDR_Write_Port0(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_PhyDR_Write_Port1(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_PhyDR_Write_Port2(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_PhyDR_Write_Port3(UINT32 addr, UINT32 data);
void   HDMI21_HAL_Rx_PhyDR_Write_Port4(UINT32 addr, UINT32 data);

/*----------------------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------------------*/
static const UINT32 gHdmi21TestEDID_FRL8G_Jang[] =
{
	0xFFFFFF00,
	0x00FFFFFF,
	0x00016D1E,
	0x01010101,
	0x03011E01,
	0x785AA080,
	0xA391EE0A,
	0x26994C54,
	0xA154500F,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101C0D1,
	0xE8080101,
	0x70F23000,
	0x58B0805A,
	0x8440008A,
	0x1E000063,
	0xB0502166,
	0x301B0051,
	0x00367040,
	0x00638440,
	0x00001E00,
	0x1800FD00,
	0x77FF1E78,
	0x20200A00,
	0x20202020,
	0xFC000000,
	0x20474C00,
	0x200A5654,
	0x20202020,
	0xEC012020,
	0xF16A0302,
	0x7660615E,
	0xDB656675,
	0x041F10DA,
	0x03140513,
	0x21201202,
	0x5D011522,
	0x63625F5E,
	0x32403F64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x5FC01E3D,
	0x036E017E,
	0x0010000C,
	0x00203CB8,
	0x03020180,
	0x5DD86A04,
	0x807801C4,
	0x78282243,
	0xE3CF00E2,
	0xE300C005,
	0xE2010D06,
	0x01EBFF0F,
	0x2A00D046,
	0x87451919,
	0xC26FA361,
	0xA0A0A000,
	0x20305055,
	0x84400035,
	0x1E000063,
	0x20000000
};


static const UINT32 gHdmi21TestEDID_FRL10G_Jang[] =
{
	0xFFFFFF00,
	0x00FFFFFF,
	0x00016D1E,
	0x01010101,
	0x03011E01,
	0x785AA080,
	0xA391EE0A,
	0x26994C54,
	0xA154500F,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101C0D1,
	0xE8080101,
	0x70F23000,
	0x58B0805A,
	0x8440008A,
	0x1E000063,
	0xB0502166,
	0x301B0051,
	0x00367040,
	0x00638440,
	0x00001E00,
	0x1800FD00,
	0x77FF1E78,
	0x20200A00,
	0x20202020,
	0xFC000000,
	0x20474C00,
	0x200A5654,
	0x20202020,
	0xEC012020,
	0xF16A0302,
	0x7660615E,
	0xDB656675,
	0x041F10DA,
	0x03140513,
	0x21201202,
	0x5D011522,
	0x63625F5E,
	0x32403F64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x5FC01E3D,
	0x036E017E,
	0x0010000C,
	0x00203CB8,
	0x03020180,
	0x5DD86A04,
	0x807801C4,
	0x78282253,
	0xE3CF00E2,
	0xE300C005,
	0xE2010D06,
	0x01EBFF0F,
	0x2A00D046,
	0x87451919,
	0xC26FA361,
	0xA0A0A000,
	0x20305055,
	0x84400035,
	0x1E000063,
	0x10000000
};


static const UINT32 gHdmi21TestEDID_FRL12G_Jang[] =
{
	0xFFFFFF00,
	0x00FFFFFF,
	0x00016D1E,
	0x01010101,
	0x03011E01,
	0x785AA080,
	0xA391EE0A,
	0x26994C54,
	0xA154500F,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101C0D1,
	0xE8080101,
	0x70F23000,
	0x58B0805A,
	0x8440008A,
	0x1E000063,
	0xB0502166,
	0x301B0051,
	0x00367040,
	0x00638440,
	0x00001E00,
	0x1800FD00,
	0x77FF1E78,
	0x20200A00,
	0x20202020,
	0xFC000000,
	0x20474C00,
	0x200A5654,
	0x20202020,
	0xEC012020,
	0xF16A0302,
	0x7660615E,
	0xDB656675,
	0x041F10DA,
	0x03140513,
	0x21201202,
	0x5D011522,
	0x63625F5E,
	0x32403F64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x5FC01E3D,
	0x036E017E,
	0x0010000C,
	0x00203CB8,
	0x03020180,
	0x5DD86A04,
	0x807801C4,
	0x78282263,
	0xE3CF00E2,
	0xE300C005,
	0xE2010D06,
	0x01EBFF0F,
	0x2A00D046,
	0x87451919,
	0xC26FA361,
	0xA0A0A000,
	0x20305055,
	0x84400035,
	0x1E000063,
	0x00000000
};

static const UINT32 gHdmi21TestEDID_o18webos[] =
{
	0xffffff00,
	0x00ffffff,
	0x00016d1e,
	0x01010101,
	0x03011c01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x01010101,
	0xe8080101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0x18803a02,
	0x402d3871,
	0x00452c58,
	0x00638440,
	0x00001e00,
	0x3a00fd00,
	0x3c881e79,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x200a5654,
	0x20202020,
	0x62012020,
	0xf1660302,
	0x1060615a,
	0x0465661f,
	0x03140513,
	0x21201202,
	0x5d011522,
	0x63625f5e,
	0x32403f64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x5fc01e3d,
	0x036e017e,
	0x0010000c,
	0x00203cb8,
	0x03020180,
	0x5dd86a04,
	0x907801c4,
	0x78282263,
	0xe3cf00e2,
	0xe300c005,
	0xe2010d06,
	0x01eb330f,
	0x2600d046,
	0x82910318,
	0x21667c69,
	0x0051b050,
	0x7040301b,
	0x84400036,
	0x1e000063,
	0x00000000,
	0x89000000
};

static const UINT32 gHdmi21TestEDID_o20webos[] =
{
	0xffffff00,
	0x00ffffff,
	0x00016d1e,
	0x01010101,
	0x03011d01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101c0d1,
	0xe8080101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0xb0502166,
	0x301b0051,
	0x00367040,
	0x00638440,
	0x00001e00,
	0x1800fd00,
	0x3c871e78,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x200a5654,
	0x20202020,
	0xa0012020,
	0xf1640302,
	0x1060615a,
	0x0465661f,
	0x03140513,
	0x21201202,
	0x5d011522,
	0x63625f5e,
	0x32403f64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x5fc01e3d,
	0x036e017e,
	0x0040000c,
	0x00203cb8,
	0x03020180,
	0x5dd86804,
	0x807801c4,
	0x00e20203,
	0xc005e3cf,
	0x0d06e300,
	0x330fe201,
	0xd04601eb,
	0x03182a00,
	0xaa995951,
	0xa000c26f,
	0x5055a0a0,
	0x00352030,
	0x00638440,
	0x00001e00,
	0x00000000,
	0x62000000

};

static const UINT32 gHdmi21TestEDID_Frl3L3G[] =
{
	0xffffff00,
	0x00ffffff,
	0x00016d1e,
	0x01010101,
	0x03011d01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101c0d1,
	0xe8080101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0xb0502166,
	0x301b0051,
	0x00367040,
	0x00638440,
	0x00001e00,
	0x1800fd00,
	0x3c871e78,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x200a5654,
	0x20202020,
	0xa0012020,
	0xf1640302,
	0x1060615a,
	0x0465661f,
	0x03140513,
	0x21201202,
	0x5d011522,
	0x63625f5e,
	0x32403f64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x5fc01e3d,
	0x036e017e,
	0x0010000c,
	0x00203cb8,
	0x03020180,
	0x5dd86804,
	0x907801c4,
	0x00e20213,		// 0x13 is for 3L/3G
	0xc005e3cf,
	0x0d06e300,
	0x330fe201,
	0xd04601eb,
	0x09202600,
	0xa35e8a45,
	0xa0005e56,
	0x5029a0a0,
	0x00352030,
	0x00638440,
	0x00001e00,
	0x00000000,
	0x2e000000		// beware checksum
};

static const UINT32 gHdmi21TestEDID_Frl3L6G[] =
{
	0xffffff00,
	0x00ffffff,
	0x00016d1e,
	0x01010101,
	0x03011d01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101c0d1,
	0xe8080101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0xb0502166,
	0x301b0051,
	0x00367040,
	0x00638440,
	0x00001e00,
	0x1800fd00,
	0x3c871e78,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x200a5654,
	0x20202020,
	0xa0012020,
	0xf1640302,
	0x1060615a,
	0x0465661f,
	0x03140513,
	0x21201202,
	0x5d011522,
	0x63625f5e,
	0x32403f64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x5fc01e3d,
	0x036e017e,
	0x0010000c,
	0x00203cb8,
	0x03020180,
	0x5dd86804,
	0x907801c4,
	0x00e20233,		// 0x23 is for 3L/6G
	0xc005e3cf,
	0x0d06e300,
	0x330fe201,
	0xd04601eb,
	0x09202600,
	0xa35e8a45,
	0xa0005e56,
	0x5029a0a0,
	0x00352030,
	0x00638440,
	0x00001e00,
	0x00000000,
	0x1e000000		// beware checksum
};

static const UINT32 gHdmi21TestEDID_Frl6G[] =
{
	0xffffff00,
	0x00ffffff,
	0x00016d1e,
	0x01010101,
	0x03011d01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101c0d1,
	0xe8080101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0xb0502166,
	0x301b0051,
	0x00367040,
	0x00638440,
	0x00001e00,
	0x1800fd00,
	0x3c871e78,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x200a5654,
	0x20202020,
	0xa0012020,
	0xf1640302,
	0x1060615a,
	0x0465661f,
	0x03140513,
	0x21201202,
	0x5d011522,
	0x63625f5e,
	0x32403f64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x5fc01e3d,
	0x036e017e,
	0x0010000c,
	0x00203cb8,
	0x03020180,
	0x5dd86804,
	0x907801c4,
	0x00e20233,		// 0x33 is for 6G
	0xc005e3cf,
	0x0d06e300,
	0x330fe201,
	0xd04601eb,
	0x09202600,
	0xa35e8a45,
	0xa0005e56,
	0x5029a0a0,
	0x00352030,
	0x00638440,
	0x00001e00,
	0x00000000,
	0x0e000000		// beware checksum
};



static const UINT32 gHdmi21TestEDID_Frl8G[] =
{
	0xffffff00,
	0x00ffffff,
	0x00016d1e,
	0x01010101,
	0x03011d01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101c0d1,
	0xe8080101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0xb0502166,
	0x301b0051,
	0x00367040,
	0x00638440,
	0x00001e00,
	0x1800fd00,
	0x3c871e78,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x200a5654,
	0x20202020,
	0xa0012020,
	0xf1640302,
	0x1060615a,
	0x0465661f,
	0x03140513,
	0x21201202,
	0x5d011522,
	0x63625f5e,
	0x32403f64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x5fc01e3d,
	0x036e017e,
	0x0010000c,
	0x00203cb8,
	0x03020180,
	0x5dd86804,
	0x907801c4,
	0x00e20243,		// 0x43 is for 8G
	0xc005e3cf,
	0x0d06e300,
	0x330fe201,
	0xd04601eb,
	0x09202600,
	0xa35e8a45,
	0xa0005e56,
	0x5029a0a0,
	0x00352030,
	0x00638440,
	0x00001e00,
	0x00000000,
	0xfe000000		// beware checksum
};



static const UINT32 gHdmi21TestEDID_Frl10G[] =
{
	0xffffff00,
	0x00ffffff,
	0x00016d1e,
	0x01010101,
	0x03011d01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101c0d1,
	0xe8080101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0xb0502166,
	0x301b0051,
	0x00367040,
	0x00638440,
	0x00001e00,
	0x1800fd00,
	0x3c871e78,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x200a5654,
	0x20202020,
	0xa0012020,
	0xf1640302,
	0x1060615a,
	0x0465661f,
	0x03140513,
	0x21201202,
	0x5d011522,
	0x63625f5e,
	0x32403f64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x5fc01e3d,
	0x036e017e,
	0x0010000c,
	0x00203cb8,
	0x03020180,
	0x5dd86804,
	0x907801c4,
	0x00e20253,
	0xc005e3cf,
	0x0d06e300,
	0x330fe201,
	0xd04601eb,
	0x09202600,
	0xa35e8a45,
	0xa0005e56,
	0x5029a0a0,
	0x00352030,
	0x00638440,
	0x00001e00,
	0x00000000,
	0xee000000
};


static const UINT32 gHdmi21TestEDID_Frl12G[] =
{
	0xffffff00,
	0x00ffffff,
	0x00016d1e,
	0x01010101,
	0x03011d01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101c0d1,
	0xe8080101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0xb0502166,
	0x301b0051,
	0x00367040,
	0x00638440,
	0x00001e00,
	0x1800fd00,
	0x3c871e78,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x200a5654,
	0x20202020,
	0xa0012020,
	0xf1640302,
	0x1060615a,
	0x0465661f,
	0x03140513,
	0x21201202,
	0x5d011522,
	0x63625f5e,
	0x32403f64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x5fc01e3d,
	0x036e017e,
	0x0010000c,
	0x00203cb8,
	0x03020180,
	0x5dd86804,
	0x907801c4,
	0x00e20263,		// 0x63 is for 12G
	0xc005e3cf,
	0x0d06e300,
	0x330fe201,
	0xd04601eb,
	0x09202600,
	0xa35e8a45,
	0xa0005e56,
	0x5029a0a0,
	0x00352030,
	0x00638440,
	0x00001e00,
	0x00000000,
	0xde000000		// beware checksum
};



static const UINT32 gHdmi21TestEDID_FreeSync[] =
{
	0xffffff00,
	0x00ffffff,
	0x00016d1e,
	0x01010101,
	0x03011d01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101c0d1,
	0xe8080101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0xb0502166,
	0x301b0051,
	0x00367040,
	0x00638440,
	0x00001e00,
	0x1800fd00,
	0x77ff1e78,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x200a5654,
	0x20202020,
	0xed012020,
	0xf1670302,
	0x7660615e,
	0xdb656675,
	0x041f10da,
	0x03140513,
	0x21201202,
	0x5d011522,
	0x63625f5e,
	0x32403f64,
	0x15075709,
	0x07575007,
	0x03046700,
	0x5fc01e3d,
	0x036e017e,
	0x0040000c,
	0x00203cb8,
	0x03020180,
	0x5dd86a04,
	0x807801c4,
	0x78282263,
	0xe3cf00e2,
	0xe300c005,
	0xe2010d06,
	0x1a68ff0f,
	0x01010000,
	0x6f007828,
	0xa0a000c2,
	0x305055a0,
	0x40003520,
	0x00006384,
	0x0000001e,
	0xde000000 
};

static const UINT32 gHdmi21TestEDID_FreeSync_old[] =
{
	0xffffff00,
	0x00ffffff,
	0x00016d1e,
	0x01010101,
	0x03011d01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101c0d1,
	0xe8080101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0xb0502166,
	0x301b0051,
	0x00367040,
	0x00638440,
	0x00001e00,
	0x1800fd00,
	0x77ff1e78,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x200a5654,
	0x20202020,
	0xed012020,
	0xf16a0302,
	0x7660615e,
	0xdb656675,
	0x041f10da,
	0x03140513,
	0x21201202,
	0x5d011522,
	0x63625f5e,
	0x32403f64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x5fc01e3d,
	0x036e017e,
	0x0010000c,
	0x00203cb8,
	0x03020180,
	0x5dd86a04,
	0x807801c4,
	0x78282263,
	0xe3cf00e2,
	0xe300c005,
	0xe2010d06,
	0x01ebff0f,
	0x2a00d046,
	0x88010931,
	0xc26fb163,
	0xa0a0a000,
	0x20305055,
	0x84400035,
	0x1e000063,
	0x2b000000
};

static const UINT32 gHdmi21TestEDID_Jang_4kVrrOffFreeOff[] =
{
	0xffffff00,
	0x00ffffff,
	0xc0c86d1e,
	0x01010101,
	0x03011f01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101c0d1,
	0xe8080101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0xa000c26f,
	0x5055a0a0,
	0x00352030,
	0x00638440,
	0x00001e00,
	0x1800fd00,
	0x77ff1e78,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x53205654,
	0x0a524353,
	0x77012020,
	0xf0620302,
	0x7660615e,
	0xdb656675,
	0x041f10da,
	0x03140513,
	0x21201202,
	0x5d011522,
	0x63625f5e,
	0x2c403f64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x000c036e,
	0x3cb80010,
	0x0180002c,
	0x68040302,
	0x01c45dd8,
	0x025b8078,
	0xe3cf00e2,
	0xe300c005,
	0xe2010d06,
	0x01ebff0f,
	0x4800d046,
	0x5e827203,
	0x0000956d,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000,
	0xd3000000
};

static const UINT32 gHdmi21TestEDID_Jang_4kVrrOffFreeOn[] =
{
	0xffffff00,
	0x00ffffff,
	0xc0c86d1e,
	0x01010101,
	0x03011f01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101c0d1,
	0xe8080101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0xa000c26f,
	0x5055a0a0,
	0x00352030,
	0x00638440,
	0x00001e00,
	0x1800fd00,
	0x77ff1e78,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x53205654,
	0x0a524353,
	0x77012020,
	0xf0700302,
	0x7660615e,
	0xdb656675,
	0x041f10da,
	0x03140513,
	0x21201202,
	0x5d011522,
	0x63625f5e,
	0x2c403f64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x000c036e,
	0x3cb80010,
	0x0180002c,
	0x68040302,
	0x01c45dd8,
	0x025b8078,
	0xe3cf00e2,
	0xe300c005,
	0xe2010d06,
	0x1a6dff0f,
	0x01020000,
	0x00007828,
	0x00000000,
	0xd04601eb,
	0x72034800,
	0x956d5e82,
	0x00000000,
	0x00000000,
	0x00000000,
	0x9b000000
};

static const UINT32 gHdmi21TestEDID_Jang_4kVrrOnFreeOff[] =
{
	0xffffff00,
	0x00ffffff,
	0xc0c86d1e,
	0x01010101,
	0x03011f01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101c0d1,
	0xe8080101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0xa000c26f,
	0x5055a0a0,
	0x00352030,
	0x00638440,
	0x00001e00,
	0x1800fd00,
	0x77ff1e78,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x53205654,
	0x0a524353,
	0x77012020,
	0xf0640302,
	0x7660615e,
	0xdb656675,
	0x041f10da,
	0x03140513,
	0x21201202,
	0x5d011522,
	0x63625f5e,
	0x2c403f64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x000c036e,
	0x3cb80010,
	0x0180002c,
	0x6a040302,
	0x01c45dd8,
	0x025b8078,
	0x00e27828,
	0xc005e3cf,
	0x0d06e300,
	0xff0fe201,
	0xd04601eb,
	0x72034800,
	0x956d5e82,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000,
	0x2f000000
};

static const UINT32 gHdmi21TestEDID_Jang_4kVrrOnFreeOn[] =
{
	0xffffff00,
	0x00ffffff,
	0xc0c86d1e,
	0x01010101,
	0x03011f01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101c0d1,
	0xe8080101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0xa000c26f,
	0x5055a0a0,
	0x00352030,
	0x00638440,
	0x00001e00,
	0x1800fd00,
	0x77ff1e78,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x53205654,
	0x0a524353,
	0x77012020,
	0xf0720302,
	0x7660615e,
	0xdb656675,
	0x041f10da,
	0x03140513,
	0x21201202,
	0x5d011522,
	0x63625f5e,
	0x2c403f64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x000c036e,
	0x3cb80010,
	0x0180002c,
	0x6a040302,
	0x01c45dd8,
	0x025b8078,
	0x00e27828,
	0xc005e3cf,
	0x0d06e300,
	0xff0fe201,
	0x00001a6d,
	0x78280102,
	0x00000000,
	0x01eb0000,
	0x4800d046,
	0x5e827203,
	0x0000956d,
	0x00000000,
	0x00000000,
	0xf7000000
};


static const UINT32 gHdmi21TestEDID_Jang_EDIDOff[] =
{
	0xffffff00,
	0x00ffffff,
	0xc0c86d1e,
	0x01010101,
	0x03011f01,
	0x785aa080,
	0xa391ee0a,
	0x26994c54,
	0xa154500f,
	0x40310008,
	0x40614045,
	0x80814071,
	0x0101c0d1,
	0x74040101,
	0x70f23000,
	0x58b0805a,
	0x8440008a,
	0x1e000063,
	0x18803a02,
	0x402d3871,
	0x00452c58,
	0x00638440,
	0x00001e00,
	0x1800fd00,
	0x1e871e78,
	0x20200a00,
	0x20202020,
	0xfc000000,
	0x20474c00,
	0x53205654,
	0x0a524353,
	0x48012020,
	0xf1540302,
	0x1f105f56,
	0x14051304,
	0x20120203,
	0x01152221,
	0x63625e5d,
	0x2c403f64,
	0x15075709,
	0x07575007,
	0x03046701,
	0x000c036e,
	0x3cb80010,
	0x0180002c,
	0xe2040302,
	0x05e3cf00,
	0x0ee500c0,
	0x66656160,
	0xd04601eb,
	0x72034800,
	0x956d5e82,
	0x010d06e3,
	0xb0502166,
	0x301b0051,
	0x00367040,
	0x00638440,
	0x00001e00,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000,
	0xee000000
};

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif /* _PROTOS_H_ */

