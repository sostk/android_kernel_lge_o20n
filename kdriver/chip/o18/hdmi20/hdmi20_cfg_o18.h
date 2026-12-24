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
 *  @author     won.hur (won.hur@lge.com) 
 *  @version    1.0
 *  @date       2017-06-07
 *  @note       Additional information.
 */

#ifndef	_HDMI20_CFG_O18_H_
#define	_HDMI20_CFG_O18_H_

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
	Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/

/* -------------------------------------------------------------------------------------*/
/* Change below definitions when porting to another chip(H15,M16... )                   */
/* -------------------------------------------------------------------------------------*/
#define HDMI20_HAL_O18A0_PHY_SW_VER			0x20170720
	
/* HW mapped address */
#define HDMI20_HAL_O18_ISOL_REG_1			0xC7FC0094
#define HDMI20_HAL_O18_ISOL_REG_2			0xFD440400
#define HDMI20_HAL_O18_ISOL_REG_3			0xFD440008

#define HDMI20_HAL_O18_ISOL_REG_1_VAL		0x00000200
#define HDMI20_HAL_O18_ISOL_REG_2_VAL		0x00000002
#define HDMI20_HAL_O18_ISOL_REG_3_VAL		0x00000002


#define HDMI20_HAL_O18_TOP_ALED_ADDR		0xC6801000
#define HDMI20_HAL_O18_TOP_ALED_SIZE		0x100

/* RX : PORT 0 */
#define HDMI20_HAL_O18_RX0_CTRL_ADDR		0xC4106000
#define HDMI20_HAL_O18_RX0_CTRL_SIZE		0x2000

#define HDMI20_HAL_O18_RX0_TOP_ADDR		0xC4100000
#define HDMI20_HAL_O18_RX0_TOP_SIZE		0x2000

#define HDMI20_HAL_O18_RX0_ALED_ADDR		0xC6800000
#define HDMI20_HAL_O18_RX0_ALED_SIZE		0x400

/* RX : PORT 1 */
#define HDMI20_HAL_O18_RX1_CTRL_ADDR		0xC410E000
#define HDMI20_HAL_O18_RX1_CTRL_SIZE		0x2000

#define HDMI20_HAL_O18_RX1_TOP_ADDR		0xC4108000
#define HDMI20_HAL_O18_RX1_TOP_SIZE		0x2000

#define HDMI20_HAL_O18_RX1_ALED_ADDR		0xC6800400
#define HDMI20_HAL_O18_RX1_ALED_SIZE		0x400

/* RX : PORT 2 */
#define HDMI20_HAL_O18_RX2_CTRL_ADDR		0xC4116000
#define HDMI20_HAL_O18_RX2_CTRL_SIZE		0x2000

#define HDMI20_HAL_O18_RX2_TOP_ADDR		0xC4110000
#define HDMI20_HAL_O18_RX2_TOP_SIZE		0x2000

#define HDMI20_HAL_O18_RX2_ALED_ADDR		0xC6800800
#define HDMI20_HAL_O18_RX2_ALED_SIZE		0x400

/* RX : PORT 3 */
#define HDMI20_HAL_O18_RX3_CTRL_ADDR		0xC411E000
#define HDMI20_HAL_O18_RX3_CTRL_SIZE		0x2000

#define HDMI20_HAL_O18_RX3_TOP_ADDR		0xC4118000
#define HDMI20_HAL_O18_RX3_TOP_SIZE		0x2000

#define HDMI20_HAL_O18_RX3_ALED_ADDR		0xC6800C00
#define HDMI20_HAL_O18_RX3_ALED_SIZE		0x400


/* Interrupt Number */
#define O18_INTERRUPT_GIC_BASE	32

#define HDMI20_RX_O18_IRQ_TOP_PORT0		(O18_INTERRUPT_GIC_BASE + 101)
#define HDMI20_RX_O18_IRQ_LINK_PORT0	(O18_INTERRUPT_GIC_BASE + 102)
#define HDMI20_RX_O18_IRQ_TOP_PORT1		(O18_INTERRUPT_GIC_BASE + 104)
#define HDMI20_RX_O18_IRQ_LINK_PORT1	(O18_INTERRUPT_GIC_BASE + 105)
#define HDMI20_RX_O18_IRQ_TOP_PORT2		(O18_INTERRUPT_GIC_BASE + 107)
#define HDMI20_RX_O18_IRQ_LINK_PORT2	(O18_INTERRUPT_GIC_BASE + 108)
#define HDMI20_RX_O18_IRQ_TOP_PORT3		(O18_INTERRUPT_GIC_BASE + 110)
#define HDMI20_RX_O18_IRQ_LINK_PORT3	(O18_INTERRUPT_GIC_BASE + 111)


/* RX PHY : Port 0,1,2,3 */
#define HDMI20_O18A0_PHY_PORT0_SLAVE_ADDR				0x28
#define HDMI20_O18A0_PHY_PORT1_SLAVE_ADDR				0x29
#define HDMI20_O18A0_PHY_PORT2_SLAVE_ADDR				0x2A
#define HDMI20_O18A0_PHY_PORT3_SLAVE_ADDR				0x2B

#define HDMI20_O18A0_PHY_PORT0_SLAVE_ADDR_B1				0x38
#define HDMI20_O18A0_PHY_PORT1_SLAVE_ADDR_B1				0x39
#define HDMI20_O18A0_PHY_PORT2_SLAVE_ADDR_B1				0x3A
#define HDMI20_O18A0_PHY_PORT3_SLAVE_ADDR_B1				0x3B


/*----------------------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------------------*/

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif /* _PROTOS_H_ */

