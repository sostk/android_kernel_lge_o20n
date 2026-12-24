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
 * Register access for hdmi20 phy 
 *
 * author     Won Hur (won.hur@lge.com)
 * version    1.0
 * date       2016.05.02
 * note       Additional information.
 *
 * @addtogroup lg11xxx_sys
 * @{
 */
#ifndef __HDMI20_RX_PHY_M19A0_H__
#define __HDMI20_RX_PHY_M19A0_H__


/*----------------------------------------------------------------------------------------
 *   File Inclusions
 *---------------------------------------------------------------------------------------*/
#include "base_types.h"
#include "reg_ctrl.h"
#include "sys_reg_base.h"

#include "hdmi20_kapi.h"
#include "hdmi_kapi.h"
#include "hdmi20_rx_phy_reg_m19a0.h"
#include "hdmi20_rx_phy_b1_reg_m19a0.h"

/*----------------------------------------------------------------------------------------
 *   Macro Definitions
 *---------------------------------------------------------------------------------------*/
#define PHY_REG_M19A0_I2C_IDX			(1)

#define PHY_REG_M19A0_SHDW(_port)		(phyReg_m19a0[_port].shdw.M19)
#define PHY_REG_B1_M19A0_SHDW(_port)	(phyReg_B1_m19a0[_port].shdw.M19)


/* M19 COMMON */
/* PHY_REG_RdFL reads from I2C */
#define PHY_M19A0_REG_RdFL(_chip, _port, _r)						\
	do{ 												\
		_REG_I2C_RdFL(PHY_REG_M19A0_I2C_IDX,				\
					  (gHDMI20RxHandler[_port].phyI2CSlaveAddr)<<1, 	\
					  _r##_##_chip##_REG_ADDR, 			\
					  PHY_REG_##_chip##_SHDW(_port)->_r);		\
	} while(0)

#define PHY_M19A0_REG_B1_RdFL(_chip, _port, _r)						\
	do{ 												\
		_REG_I2C_RdFL(PHY_REG_M19A0_I2C_IDX,				\
					  (gHDMI20RxHandler[_port].phyI2CSlaveAddr_B1)<<1, 	\
					  _r##_B1_##_chip##_REG_ADDR, 			\
					  PHY_REG_B1_##_chip##_SHDW(_port)->_r);		\
	} while(0)


#define PHY_M19A0_REG_WrFL(_chip,_port, _r)						\
	do{ 												\
		_REG_I2C_WrFL(PHY_REG_M19A0_I2C_IDX,				\
					  (gHDMI20RxHandler[_port].phyI2CSlaveAddr)<<1,	\
					  _r##_##_chip##_REG_ADDR,			\
					  PHY_REG_##_chip##_SHDW(_port)->_r);		\
	} while(0)

#define PHY_M19A0_REG_B1_WrFL(_chip,_port, _r)						\
	do{ 												\
		_REG_I2C_WrFL(PHY_REG_M19A0_I2C_IDX,				\
					  (gHDMI20RxHandler[_port].phyI2CSlaveAddr_B1)<<1,	\
					  _r##_B1_##_chip##_REG_ADDR,			\
					  PHY_REG_B1_##_chip##_SHDW(_port)->_r);		\
	} while(0)


/* Below Macro's do not use I2C, it just access the shadow's */
#define PHY_M19A0_REG_Rd01(_chip,_port,_r,_f01,_v01) \
	_REG_Rd01(PHY_REG_##_chip##_SHDW(_port),_r,_f01,_v01)

#define PHY_M19A0_REG_Rd02(_chip,_port,_r,_f01,_v01,_f02,_v02) \
	_REG_Rd02(PHY_REG_##_chip##_SHDW(_port),_r,_f01,_v01,_f02,_v02)


#define PHY_M19A0_REG_B1_Rd01(_chip,_port,_r,_f01,_v01) \
	_REG_Rd01(PHY_REG_B1_##_chip##_SHDW(_port),_r,_f01,_v01)

#define PHY_M19A0_REG_B1_Rd02(_chip,_port,_r,_f01,_v01,_f02,_v02) \
	_REG_Rd02(PHY_REG_B1_##_chip##_SHDW(_port),_r,_f01,_v01,_f02,_v02)



#define PHY_M19A0_REG_Wr01(_chip,_port,_r,_f01,_v01) \
	_REG_Wr01(PHY_REG_##_chip##_SHDW(_port),_r,_f01,_v01)

#define PHY_M19A0_REG_Wr02(_chip,_port,_r,_f01,_v01,_f02,_v02) \
	_REG_Wr02(PHY_REG_##_chip##_SHDW(_port),_r,_f01,_v01,_f02,_v02)

#define PHY_M19A0_REG_B1_Wr01(_chip,_port,_r,_f01,_v01) \
	_REG_Wr01(PHY_REG_B1_##_chip##_SHDW(_port),_r,_f01,_v01)

#define PHY_M19A0_REG_B1_Wr02(_chip,_port,_r,_f01,_v01,_f02,_v02) \
	_REG_Wr02(PHY_REG_B1_##_chip##_SHDW(_port),_r,_f01,_v01,_f02,_v02)


/* M19:A0 */
#define PHY_REG_M19A0_RdFL(_port,_r)		{PHY_M19A0_REG_RdFL(M19A0,_port,_r);}
#define PHY_REG_M19A0_WrFL(_port,_r)		{PHY_M19A0_REG_WrFL(M19A0,_port,_r);}

#define PHY_REG_B1_M19A0_RdFL(_port,_r)		{PHY_M19A0_REG_B1_RdFL(M19A0,_port,_r);}
#define PHY_REG_B1_M19A0_WrFL(_port,_r)		{PHY_M19A0_REG_B1_WrFL(M19A0,_port,_r);}


#define PHY_REG_M19A0_Rd01(_port,_r,_f01,_v01)			{PHY_M19A0_REG_Rd01(M19A0,_port,_r,_f01,_v01);}
#define PHY_REG_M19A0_Rd02(_port,_r,_f01,_v01,_f02,_v02)	{PHY_M19A0_REG_Rd02(M19A0,_port,_r,_f01,_v01,_f02,_v02);}

#define PHY_REG_B1_M19A0_Rd01(_port,_r,_f01,_v01)			{PHY_M19A0_REG_B1_Rd01(M19A0,_port,_r,_f01,_v01);}
#define PHY_REG_B1_M19A0_Rd02(_port,_r,_f01,_v01,_f02,_v02)	{PHY_M19A0_REG_B1_Rd02(M19A0,_port,_r,_f01,_v01,_f02,_v02);}


#define PHY_REG_M19A0_Wr01(_port,_r,_f01,_v01)			{PHY_M19A0_REG_Wr01(M19A0,_port,_r,_f01,_v01);}
#define PHY_REG_M19A0_Wr02(_port,_r,_f01,_v01,_f02,_v02)	{PHY_M19A0_REG_Wr02(M19A0,_port,_r,_f01,_v01,_f02,_v02);}

#define PHY_REG_B1_M19A0_Wr01(_port,_r,_f01,_v01)			{PHY_M19A0_REG_B1_Wr01(M19A0,_port,_r,_f01,_v01);}
#define PHY_REG_B1_M19A0_Wr02(_port,_r,_f01,_v01,_f02,_v02)	{PHY_M19A0_REG_B1_Wr02(M19A0,_port,_r,_f01,_v01,_f02,_v02);}


/*----------------------------------------------------------------------------------------
 *   Type Definitions
 *---------------------------------------------------------------------------------------*/
typedef struct
{
	union {
		UINT32          *addr;
		HDMI20_PHY_REG_M19A0_T	*M19;
	} shdw;
} HDMI20_PHY_REG_CTRL_M19A0_T;

typedef struct
{
	union {
		UINT32          *addr;
		HDMI20_PHY_REG_B1_M19A0_T	*M19;
	} shdw;
} HDMI20_PHY_REG_CTRL_B1_M19A0_T;
/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/
/* IOCTL */
int HDMI20_PHY_M19A0_Rx_Get_PHYStatus(LX_HDMI_PHY_INFORM_T *pData, int size, int updatePhyI2C, int isInternalCall);

int HDMI20_PHY_M19A0_InitiatePhySystemCtrl(UINT8 port);
void HDMI20_PHY_M19A0_UpdatePhyLockFlag(UINT8 port);
int HDMI20_PHY_M19A0_Rx_AccessPhy(UINT8 port, LX_HDMI20_PHY_ACCESS_T *pPhyCtrl, int size);
int HDMI20_PHY_M19A0_ControlPhyPDB(UINT8 port, BOOLEAN bOnOff);
int HDMI20_PHY_M19A0_Set_3G6G_Mode(UINT8 port, UINT8 isAuto, UINT8 is6G, UINT8 isScrambling, UINT8 lowfreqGain);
int HDMI20_PHY_M19A0_Reset_ModeSel(UINT8 port, UINT8 isReset, UINT32 callerId);
int HDMI20_PHY_M19A0_Check_TCSDone(UINT8 port);
int HDMI20_PHY_M19A0_IsPhyTCSStable(UINT8 port);
int HDMI20_PHY_M19A0_Update_TMDS_TCS_Value(UINT8 port, int isClear);
int HDMI20_PHY_M19A0_CheckLinkPhyLock(UINT8 port, int isClear);
int HDMI20_PHY_M19A0_Reset_EqOffsetCalibration(UINT8 port, UINT8 isReset, UINT32 callerId);

int HDMI20_PHY_M19A0_Rx_SetTCSAddVal(int port, UINT8 tcsAddVal);
int HDMI20_PHY_M19A0_Rx_Initiate_Phy(int port, int isUD);
UINT8 HDMI20_PHY_M19A0_Get_TMDS_FREQ(UINT8 port, int isMSB);
void HDMI20_PHY_M19A0_UpdatePhyTMDSclock(UINT8 port);
int HDMI20_PHY_M19A0_Reset_PLLPDB(UINT8 port, UINT8 isReset, UINT32 callerId);
int HDMI20_PHY_M19A0_PowerControl_PLLPDB(UINT8 port, UINT8 isDown, UINT32 callerId);
int HDMI20_PHY_M19A0_Restart_TCS(UINT8 port, UINT8 isRestart, UINT32 callerId);
int HDMI20_PHY_M19A0_CheckTcsHist(UINT8 port);
void HDMI20_PHY_M19A0_InitiateTCSHist(UINT8 port);
void HDMI20_PHY_M19A0_UpdateModeSelStatus(UINT8 port);
int HDMI20_PHY_M19A0_IsPhyPdbPowerOn(UINT8 port);
int HDMI20_PHY_M19A0_Rx_SetNewTCSAddVal(int port, UINT8 tcsAddVal);
int HDMI20_PHY_M19A0_Check_TCSRecovery(UINT8 port);
int HDMI20_PHY_M19A0_Check_TCSError(UINT8 port);

/*----------------------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------------------*/



#endif
