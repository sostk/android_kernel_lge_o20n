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

#ifndef	_HDMI20_CFG_M17_H_
#define	_HDMI20_CFG_M17_H_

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
#define HDMI20_HAL_M17A0_PHY_SW_VER			0x20170720
#define HDMI20_HAL_M17A0_PHY_SW_VER			0x20170720

/* HW mapped address */
#define HDMI20_HAL_M17A0_ISOL_REG_1			0xC9305410
#define HDMI20_HAL_M17A0_ISOL_REG_2			0xFD440400
#define HDMI20_HAL_M17A0_ISOL_REG_3			0xFD440008

#define HDMI20_HAL_M17A0_ISOL_REG_1_VAL		0x02000000
#define HDMI20_HAL_M17A0_ISOL_REG_2_VAL		0x00000002
#define HDMI20_HAL_M17A0_ISOL_REG_3_VAL		0x00000002


#define HDMI20_HAL_M17C0_ISOL_REG_1			0xC9305410
#define HDMI20_HAL_M17C0_ISOL_REG_2			0xFD440400
#define HDMI20_HAL_M17C0_ISOL_REG_3			0xFD440200

#define HDMI20_HAL_M17C0_ISOL_REG_1_VAL		0x80000000
#define HDMI20_HAL_M17C0_ISOL_REG_2_VAL		0x00000080
#define HDMI20_HAL_M17C0_ISOL_REG_3_VAL		0x00000080

#define HDMI20_HAL_M17_TOP_ALED_ADDR		0xC36C1000
#define HDMI20_HAL_M17_TOP_ALED_SIZE		0x100
	
/* RX : PORT 0 */
#define HDMI20_HAL_M17_RX0_CTRL_ADDR		0xC9216000
#define HDMI20_HAL_M17_RX0_CTRL_SIZE		0x2000

#define HDMI20_HAL_M17_RX0_TOP_ADDR		0xC9210000
#define HDMI20_HAL_M17_RX0_TOP_SIZE		0x2000

#define HDMI20_HAL_M17_RX0_ALED_ADDR		0xC36C0000
#define HDMI20_HAL_M17_RX0_ALED_SIZE		0x400

/* RX : PORT 1 */
#define HDMI20_HAL_M17_RX1_CTRL_ADDR		0xC921E000
#define HDMI20_HAL_M17_RX1_CTRL_SIZE		0x2000

#define HDMI20_HAL_M17_RX1_TOP_ADDR		0xC9218000
#define HDMI20_HAL_M17_RX1_TOP_SIZE		0x2000

#define HDMI20_HAL_M17_RX1_ALED_ADDR		0xC36C0400
#define HDMI20_HAL_M17_RX1_ALED_SIZE		0x400

/* RX : PORT 2 */
#define HDMI20_HAL_M17_RX2_CTRL_ADDR		0xC9226000
#define HDMI20_HAL_M17_RX2_CTRL_SIZE		0x2000

#define HDMI20_HAL_M17_RX2_TOP_ADDR		0xC9220000
#define HDMI20_HAL_M17_RX2_TOP_SIZE		0x2000

#define HDMI20_HAL_M17_RX2_ALED_ADDR		0xC36C0800
#define HDMI20_HAL_M17_RX2_ALED_SIZE		0x400

/* RX : PORT 3 */
#define HDMI20_HAL_M17_RX3_CTRL_ADDR		0xC922E000
#define HDMI20_HAL_M17_RX3_CTRL_SIZE		0x2000

#define HDMI20_HAL_M17_RX3_TOP_ADDR		0xC9228000
#define HDMI20_HAL_M17_RX3_TOP_SIZE		0x2000

#define HDMI20_HAL_M17_RX3_ALED_ADDR		0xC36C0C00
#define HDMI20_HAL_M17_RX3_ALED_SIZE		0x400


/* Interrupt Number */
#define M17_INTERRUPT_GIC_BASE	32

#define HDMI20_RX_M17_IRQ_TOP_PORT0		(M17_INTERRUPT_GIC_BASE + 78)
#define HDMI20_RX_M17_IRQ_LINK_PORT0	(M17_INTERRUPT_GIC_BASE + 79)
#define HDMI20_RX_M17_IRQ_TOP_PORT1		(M17_INTERRUPT_GIC_BASE + 81)
#define HDMI20_RX_M17_IRQ_LINK_PORT1	(M17_INTERRUPT_GIC_BASE + 82)
#define HDMI20_RX_M17_IRQ_TOP_PORT2		(M17_INTERRUPT_GIC_BASE + 84)
#define HDMI20_RX_M17_IRQ_LINK_PORT2	(M17_INTERRUPT_GIC_BASE + 85)
#define HDMI20_RX_M17_IRQ_TOP_PORT3		(M17_INTERRUPT_GIC_BASE + 96)
#define HDMI20_RX_M17_IRQ_LINK_PORT3	(M17_INTERRUPT_GIC_BASE + 97)


/* M17A0/B0 RX PHY : Port 0,1,2,3 */
#define HDMI20_M17A0_PHY_PORT0_SLAVE_ADDR				0x38
#define HDMI20_M17A0_PHY_PORT1_SLAVE_ADDR				0x39
#define HDMI20_M17A0_PHY_PORT2_SLAVE_ADDR				0x3A
#define HDMI20_M17A0_PHY_PORT3_SLAVE_ADDR				0x3B



/* M17C0 RX PHY : Port 0,1,2,3 */
#define HDMI20_M17C0_PHY_PORT0_SLAVE_ADDR				0x28
#define HDMI20_M17C0_PHY_PORT1_SLAVE_ADDR				0x29
#define HDMI20_M17C0_PHY_PORT2_SLAVE_ADDR				0x2A
#define HDMI20_M17C0_PHY_PORT3_SLAVE_ADDR				0x2B

#define HDMI20_M17C0_PHY_PORT0_SLAVE_ADDR_B1				0x38
#define HDMI20_M17C0_PHY_PORT1_SLAVE_ADDR_B1				0x39
#define HDMI20_M17C0_PHY_PORT2_SLAVE_ADDR_B1				0x3A
#define HDMI20_M17C0_PHY_PORT3_SLAVE_ADDR_B1				0x3B

/*----------------------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------------------*/

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif /* _PROTOS_H_ */

