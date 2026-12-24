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
 *  @author		won.hur
 *  @version	1.0 
 *  @date		2016-05-02
 *  @note		Additional information. 
 */

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/delay.h>

#include "hdmi20_rx_phy_m17a0.h"

#include "../../../core/hdmi20/hdmi20_engine/hdmi20_hal_driver.h"
#include "../../../core/hdmi20/hdmi20_engine/synopsys_api/hdmi_rx_ctrl.h"
#include "hdmi20_drv.h"

#include "os_util.h"
/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/
extern volatile HDMI20_HAL_RX_DEVICE_DATA gHDMI20RxHandler[HDMI20_NUM_OF_RX_PORTS];
extern volatile HDMI20_DEV_CONTROL_T	gHDMI20RxDevControler[HDMI20__DEV_CONTROL_LIST_MAXNUM];
extern volatile HDMI20_THREAD_CONTROLLER_T gHDMI20Thread;
/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/
int gPhyCounter_M17A0[HDMI20_NUM_OF_RX_PORTS] = {0,};
HDMI20_PHY_REG_CTRL_M17A0_T phyReg_m17a0[HDMI20_NUM_OF_RX_PORTS];

/*----------------------------------------------------------------------------------------
    Implementation
----------------------------------------------------------------------------------------*/
static void __HDMI20_PHY_M17A0_CheckPhyExceptionCase(UINT8 port, int resetClear);
static void __HDMI20_PHY_M17A0_SetPhyExceptionCase(UINT8 port, HDMI20_HAL_PHY_EXCEPTION_CASE_T phyCase, int isReverse);


/* IOCTL */
int HDMI20_PHY_M17A0_Rx_Get_PHYStatus(LX_HDMI_PHY_INFORM_T *pData, int size, int updatePhyI2C, int isInternalCall )
{
	int ret = RET_ERROR;
	LX_HDMI_PHY_INFORM_T userdata;
	UINT32 tempData;
	UINT32 valuefor5V[HDMI20_NUM_OF_RX_PORTS] = {0,};
	int i;

	int tcsRecovery = 0;
	int tcsError = 0;
	int updateTcsValue = 0;

	do{
		if(pData == NULL){
			HDMI20_ERROR("Error! Null pointer recieved from USER!\n");
			break;
		}

		if(size != sizeof(LX_HDMI_PHY_INFORM_T)){
			HDMI20_ERROR("Error! Abnormal data size!([%d] != [%d]) \n", sizeof(LX_HDMI_PHY_INFORM_T), size);
			break;
		}

		/* Step 1. Initiate Data */
		memset((void *)&userdata, 0, sizeof(LX_HDMI_PHY_INFORM_T));

		/* Step 2. Insert data */
		/* Step 2-1. HDMI/DVI Mode */
		for(i=0; i<HDMI20_NUM_OF_RX_PORTS; i++){
			userdata.hdmi_mode[i] = gHDMI20RxHandler[i].timing_info.dvi;		// < hdmi/dvi mode
		}

		/* Step 2-2. 5V Info */
		/* SW W/A for webos Popup sign for SONY EXPERIA Z2*/
		if(gHDMI20RxDevControler[HDMI20__HOLD_TIME_5V_DETECTION].value == 0){
			for(i=0; i<HDMI20_NUM_OF_RX_PORTS; i++){
				HDMI20_HAL_Check5VLevelInfo(i, &valuefor5V[i], 1);
				if(valuefor5V[i] != 0) userdata.hdmi5v[i] = 1;
				else userdata.hdmi5v[i] = 0;
			}
		}
		else{
			for(i=0; i<HDMI20_NUM_OF_RX_PORTS; i++){
				if(gHDMI20RxHandler[i].connected5Vtime >= gHDMI20RxDevControler[HDMI20__HOLD_TIME_5V_DETECTION].value) userdata.hdmi5v[i] = 1;		//	< HDMI 5V detection on each ports
				else userdata.hdmi5v[i] = 0;
			}
		}

		if(updatePhyI2C > 0){
			for(i=0; i<HDMI20_NUM_OF_RX_PORTS; i++){
				if(userdata.hdmi5v[i] > 0){
					tcsError = HDMI20_PHY_M17A0_Check_TCSError(i);
					tcsRecovery = HDMI20_PHY_M17A0_Check_TCSRecovery(i);

					updateTcsValue = HDMI20_PHY_M17A0_Update_TMDS_TCS_Value(i, 0);
				}
			}
		}

		for(i=0; i<HDMI20_NUM_OF_RX_PORTS; i++){
			/* Step 2-3. HPD Info */
			userdata.hpd_out[i] = gHDMI20RxHandler[i].isHPD;		//	< HPD out status on each ports

			/* Step 2-4. TMDS Clk Info */	
			userdata.tmds_clock[i] = gHDMI20RxHandler[i].real_tmds_clk;				// Phy TMDS Clock

			/* Step 2-5. HPD Polarity Info */
			userdata.hpd_pol[i] = gHDMI20RxHandler[i].isHPDInverseMode;	

		}

		/* Step 2-6. PHY PDB */
		for(i=0; i<HDMI20_NUM_OF_RX_PORTS; i++){
			tempData = gHDMI20RxHandler[i].top_read(HDMI20_RX_MAIN_PHY_CTRL);
			if((tempData & HDMI20_RX_MAIN_PHY_CTRL_PHYPDB) != 0) userdata.phy_pdb[i] = 1;
			else userdata.phy_pdb[i] = 0;
		}

		/* Step 2-7. PHY RSTN */
		for(i=0; i<HDMI20_NUM_OF_RX_PORTS; i++){
			tempData = gHDMI20RxHandler[i].top_read(HDMI20_RX_PHY_I2C);
			if((tempData & HDMI20_RX_PHY_I2C_I2C_RSTN) != 0) userdata.phy_rstn[i] = 1;
			else userdata.phy_rstn[i] = 0;
		}

		for(i=0; i<HDMI20_NUM_OF_RX_PORTS; i++){
			/* Step 2-8. TCS Done */
			userdata.tcs_done[i] = gHDMI20RxHandler[i].phyTCSDone;

			/* Step 2-9. TCS Min */
			userdata.tcs_min[i][0] = gHDMI20RxHandler[i].phyTCSMin[0];	
			userdata.tcs_min[i][1] = gHDMI20RxHandler[i].phyTCSMin[1];	
			userdata.tcs_min[i][2] = gHDMI20RxHandler[i].phyTCSMin[2];	


			/* Step 2-10. TCS max */
			userdata.tcs_max[i][0] = gHDMI20RxHandler[i].phyTCSMax[0];	
			userdata.tcs_max[i][1] = gHDMI20RxHandler[i].phyTCSMax[1];	
			userdata.tcs_max[i][2] = gHDMI20RxHandler[i].phyTCSMax[2];	

			/* Step 2-11. TCS result */
			userdata.tcs_result[i][0] = gHDMI20RxHandler[i].phyTCSResult[0];	
			userdata.tcs_result[i][1] = gHDMI20RxHandler[i].phyTCSResult[1];	
			userdata.tcs_result[i][2] = gHDMI20RxHandler[i].phyTCSResult[2];	

			userdata.tcs_error[i][0] = gHDMI20RxHandler[i].phyTCSError[0];
			userdata.tcs_error[i][1] = gHDMI20RxHandler[i].phyTCSError[1];
			userdata.tcs_error[i][2] = gHDMI20RxHandler[i].phyTCSError[2];

			userdata.tcs_sync_recover[i][0] = gHDMI20RxHandler[i].phyTCSRecovery[0];
			userdata.tcs_sync_recover[i][1] = gHDMI20RxHandler[i].phyTCSRecovery[1];
			userdata.tcs_sync_recover[i][2] = gHDMI20RxHandler[i].phyTCSRecovery[2];
		}

		if(isInternalCall > 0){
			memcpy((LX_HDMI_PHY_INFORM_T *)pData, &userdata, sizeof(LX_HDMI_PHY_INFORM_T));
		}
		else{
			/* Step 3. Copy data to user layer */
			ret = copy_to_user((LX_HDMI_PHY_INFORM_T *)pData, &userdata, sizeof(LX_HDMI_PHY_INFORM_T));
			if(ret) {
				HDMI20_ERROR("Copy Error to USER space for [PHY STATUS] data.\n");
				break;
			}
		}

		ret = RET_OK;
	} while(0);

	return ret;

}

int HDMI20_PHY_M17A0_InitiatePhySystemCtrl(UINT8 port)
{
	int ret = RET_ERROR;

	do{
		HDMI20_PHY("[%s] Entered for port[%d]\n", __F__, port);

		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		/* Mem allocate Phy SHDW space */
		if((phyReg_m17a0[port].shdw.addr == NULL)){
			phyReg_m17a0[port].shdw.addr = (UINT32 *)OS_KMalloc((size_t)sizeof(HDMI20_PHY_REG_M17A0_T));

		}
		else {
			OS_Free((void *)phyReg_m17a0[port].shdw.addr);
			phyReg_m17a0[port].shdw.addr = (UINT32 *)OS_KMalloc((size_t)sizeof(HDMI20_PHY_REG_M17A0_T));
		}

		ret = RET_OK;
	} while(0);

	return ret;
}



void HDMI20_PHY_M17A0_InitiateTCSHist(UINT8 port)
{
	int i,y;

	for(i=0; i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){
		for(y=0; y<(gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value-1); y++){
			gHDMI20RxHandler[port].phyTCSMinHist[i][y] = 0xFF;
			gHDMI20RxHandler[port].phyTCSMaxHist[i][y] = 0;
		}
	}

	gHDMI20RxHandler[port].phy_stable_cnt = 0;
}

void HDMI20_PHY_M17A0_UpdatePhyLockFlag(UINT8 port)
{
	int i;
	int tcsDone = 0;
	int updateTcsValue = 0;
	int isTcsStable = 0;
	int linkPhyLock = 0;
	int phyTcsHistPointer = 0;
	bool isPhyLocked = false;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		if(HDMI20_HAL_IsHPD_Up(port) <= 0){
			break;
		}

		if(gHDMI20RxHandler[port].isHPD == false){
			break;
		}

		/* Update Data */
		tcsDone = HDMI20_PHY_M17A0_Check_TCSDone(port);
		
		if((tcsDone == RET_OK)&&(gHDMI20RxHandler[port].ctrl.stable_cnt <= gHDMI20RxDevControler[HDMI20__STABLE_CHECK_CNT].value)){ 
			updateTcsValue = HDMI20_PHY_M17A0_Update_TMDS_TCS_Value(port, 0);
		}
		
		isTcsStable = HDMI20_PHY_M17A0_IsPhyTCSStable(port);
		linkPhyLock = HDMI20_PHY_M17A0_CheckLinkPhyLock(port, 0);
		

		/* Check Phy Lock */
		if(tcsDone >= 0){
			if(isTcsStable >= 0){
				/* Insert TCS results in buffer */
				phyTcsHistPointer = gPhyCounter_M17A0[port] % (gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value);
				gPhyCounter_M17A0[port]++;
		
				if(gPhyCounter_M17A0[port] >= gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value){
					gPhyCounter_M17A0[port] = 0;
				}


				for(i=0;i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){ 
					gHDMI20RxHandler[port].phyTCSMinHist[i][phyTcsHistPointer] = gHDMI20RxHandler[port].phyTCSMin[i];
					gHDMI20RxHandler[port].phyTCSMaxHist[i][phyTcsHistPointer] = gHDMI20RxHandler[port].phyTCSMax[i];
				}


				if(HDMI20_PHY_M17A0_CheckTcsHist(port) == RET_OK){

					if(gHDMI20RxHandler[port].phy_stable_cnt ==  gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value){
						HDMI20_PHY("Notice %d : Phy TCS MIN/MAX Average was stable within [%d] for [%d]msec.\n", port, \
								gHDMI20RxHandler[port].phy_stable_cnt, (gHDMI20RxHandler[port].phy_stable_cnt * gHDMI20Thread.mSleep));
						gHDMI20RxHandler[port].phy_stable_cnt++;
					}

					isPhyLocked = true;

					/* Reset TCS Min/Max Zero Accum Count */
					gHDMI20RxHandler[port].phyTCSMinMaxDiffZeroAccumCount = 0;

					/* Execute any Phy Exception Case */
					__HDMI20_PHY_M17A0_CheckPhyExceptionCase(port, 0);
				}
				else{
					HDMI20_PHY("Notice %d : Restart TCS for stability. 0xFC[0x%08x] Stability Check Cnt[%d]\n", port,  gHDMI20RxHandler[port].ctrl.bsp_read(0xFC),gHDMI20RxHandler[port].phy_stable_cnt);
				
					gHDMI20RxHandler[port].phy_rst_request = 1;
					HDMI20_PHY_M17A0_Reset_ModeSel(port, 1, __L__);
					HDMI20_PHY_M17A0_Reset_ModeSel(port, 0, __L__);
				}

				if(gHDMI20RxHandler[port].phy_stable_cnt < gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value){
					gHDMI20RxHandler[port].phy_stable_cnt++;
			
				
					if(gHDMI20RxHandler[port].phy_stable_cnt ==  gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value){
						gHDMI20RxHandler[port].phy_stable_cnt--;
					}
				}
			}
			else{
				//if(gHDMI20RxHandler[port].phyInitiatedMode > 0){
					/* Exeception Case */
					/* Case #1. Restart TCS when TCS MIN/MAX is not valid : Only for 6G status */
					for(i=0;i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){ 
						if(abs(gHDMI20RxHandler[port].phyTCSMin[i] - gHDMI20RxHandler[port].phyTCSMax[i]) <= gHDMI20RxDevControler[HDMI20__PHY_TCS_THRESHOLD].value){
							HDMI20_PHY("Notice %d : Found WEIRD TCS MIN/MAX after TCS Done! CH[%d]. Accum[%d]\n", port, i, gHDMI20RxHandler[port].phyTCSMinMaxDiffZeroAccumCount);
							HDMI20_PHY_M17A0_Reset_ModeSel(port, 1, __L__);
							HDMI20_PHY_M17A0_Reset_ModeSel(port, 0, __L__);

							/* Increase CH0~2 MIN/MAX abnormal count*/ 
							gHDMI20RxHandler[port].phyTCSMinMaxDiffZeroAccumCount++;
							if(gHDMI20RxHandler[port].phyTCSMinMaxDiffZeroAccumCount >= gHDMI20RxDevControler[HDMI20__PHY_MINMAX_ERROR_THRES].value){
								HDMI20_PHY("Notice %d : Continous TCS MIN/MAX	error reached threshold!!\n", port);
								HDMI20_PHY("Notice %d : Set TCS_ERR_SEL 0x1\n", port);
								/* 0x80 : 0xX1 (TCS_ERROR_SEL = 1) */
								PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_80);
								PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_80, tcs_err_sel, 1);
								PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_80);

								/* Reset TCS Min/Max Zero Accum Count */
								gHDMI20RxHandler[port].phyTCSMinMaxDiffZeroAccumCount = 0;
							}
							break;
						}
					}
				//}
				break;
			}
		}

		/* NVidia Geforece 1080 4K 60Hz 4:4:4 DC balance issue */
		if(tcsDone < 0){
			if((gHDMI20RxHandler[port].phy_tmds_clk > 0)&&(gHDMI20RxHandler[port].phyInitiatedMode > 0)) {
				if(gHDMI20RxHandler[port].phyDcBalanceCounter > gHDMI20RxDevControler[HDMI20__THRESHOLD_OF_DC_BALANCE_OVERRUN].value) {

					HDMI20_PHY("Notice %d : Continous TCS Down, with TMDS Clock has reached threshold!!\n", port);
					HDMI20_PHY("Notice %d : Set TCS_ERR_SEL 0x1, to overrun DC balance condition for TCS match\n", port);
					/* 0x80 : 0xX1 (TCS_ERROR_SEL = 1) */
					PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_80);
					PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_80, tcs_err_sel, 1);
					PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_80);

					gHDMI20RxHandler[port].phyDcBalanceCounter = 0;
				}
				gHDMI20RxHandler[port].phyDcBalanceCounter++;
			}
			/* Do nothing on else case */
		}
		else{
			gHDMI20RxHandler[port].phyDcBalanceCounter = 0;
		}

	}while(0);

	if(port < HDMI20_NUM_OF_RX_PORTS){
		gHDMI20RxHandler[port].isPhyLocked = isPhyLocked;
	}

	/* Reset Phy Exception case history when PHY LOCK is toggled to FALSE */
	if(port < HDMI20_NUM_OF_RX_PORTS){
		if( gHDMI20RxHandler[port].isPhyLocked != true ){
			__HDMI20_PHY_M17A0_CheckPhyExceptionCase(port, 1);
		}
	}

	/* DBG PRINT */
	if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 4242){
		HDMI20_DBG("DBG %d : tcsDone[%d] / updateTcsValue[%d] / isTcsStable[%d]\n", port, tcsDone,updateTcsValue,isTcsStable);
	}

}


/* IOCTL */
int HDMI20_PHY_M17A0_Rx_AccessPhy(UINT8 port, LX_HDMI20_PHY_ACCESS_T *pPhyCtrl, int size)
{
	int ret = RET_ERROR;

	LX_HDMI20_PHY_ACCESS_T data;

	do{
		if(gHDMI20RxHandler[port].initiated == 0){
			HDMI20_ERROR("Device handler was not initiated.\n");
			break;
		}

		if(pPhyCtrl == NULL){
			HDMI20_ERROR("Error! Null pointer recieved from USER!\n");
			break;
		}

		if(size != sizeof(LX_HDMI20_PHY_ACCESS_T) ){
			HDMI20_ERROR("Error! Abnormal data size!([%d] != [%d]) \n", sizeof(LX_HDMI20_PHY_ACCESS_T) , size);
			break;
		}

		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		memset((void *)&data, 0, sizeof(LX_HDMI20_PHY_ACCESS_T));

		if( copy_from_user(&data, (void __user *)pPhyCtrl, sizeof(LX_HDMI20_PHY_ACCESS_T))){
			HDMI20_ERROR("Cannot copy HDMI20 phy data structure from user\n");
			break;
		}

		if(data.isWrite){
			REG_WriteI2C(PHY_REG_M17A0_I2C_IDX, gHDMI20RxHandler[port].phyI2CSlaveAddr<<1, data.regAddr, data.data);
		}
		else{
			REG_ReadI2C(PHY_REG_M17A0_I2C_IDX, gHDMI20RxHandler[port].phyI2CSlaveAddr<<1, data.regAddr, (UINT8 *)&data.data);
		}

		ret = copy_to_user((LX_HDMI20_PHY_ACCESS_T *)pPhyCtrl, (void *)&data, sizeof(LX_HDMI20_PHY_ACCESS_T));
		if(ret) {
			HDMI20_ERROR("Copy Error to USER space for [%s] data on Port[%d].\n", "PHY" ,port);
			break;
		}


		ret = RET_OK;
	} while(0);

	return ret;
}



int HDMI20_PHY_M17A0_Set_3G6G_Mode(UINT8 port, UINT8 isAuto, UINT8 is6G, UINT8 isScrambling, UINT8 lowfreqGain)
{
	int ret = RET_ERROR;
	int wasEQmodeChanged = 0;
	UINT8 tcsAddVal = 0;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		/* Clear Phy Exception case history */
		__HDMI20_PHY_M17A0_CheckPhyExceptionCase(port, 1);

		/* Reset CH0~2 MIN/MAX abnormal count*/ 
		gHDMI20RxHandler[port].phyTCSMinMaxDiffZeroAccumCount = 0;


		/* TCS EOM ADD VAL */
		if(is6G){
			tcsAddVal = gHDMI20RxDevControler[HDMI20__PHY_6G_TCS_ADD_VAL].value;
		}
		else{
			tcsAddVal = gHDMI20RxDevControler[HDMI20__PHY_3G_TCS_ADD_VAL].value;
		}

		HDMI20_PHY("Notice %d : Phy Mode Set(3G/6G) =>Sel[%s]/is6G[%d]/isScrambling[%d]/RSGain[0x%x]/TCSAddVal[0x%x]\n",\
				port, isAuto?"Auto":"Manual", is6G, isScrambling, lowfreqGain, tcsAddVal);

		/* Check 3G/6G change */
		if(gHDMI20RxHandler[port].phyInitiatedMode != is6G){
			HDMI20_PHY("Notice %d : Phy mode change detected 3G<->6G! Prev[%s]->Current[%s]\n", port, gHDMI20RxHandler[port].phyInitiatedMode?"6G":"3G", is6G?"6G":"3G");	
			wasEQmodeChanged = 1;
		}
		else{
			HDMI20_PHY("Warning %d : Phy mode set called even SCDC status not changed! Current[%s]\n", port, gHDMI20RxHandler[port].phyInitiatedMode?"6G":"3G");
		}

		/* Flag for 3G/6G */
		gHDMI20RxHandler[port].phyInitiatedMode = is6G;

		/* 0x20 : CR_I2C_HDMI20_MODE Set */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_20);

		if(isAuto)	{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_20, cr_i2c_hdmi20_mode, 0x0);}
		else 		{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_20, cr_i2c_hdmi20_mode, 0x1);}
		if(is6G)	{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_20, cr_man_hdmi20, 0x1);}
		else 		{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_20, cr_man_hdmi20, 0x0);}
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_20);

		/* 0xAB : SCR_EN_MODE */
		if(gHDMI20RxDevControler[HDMI20__PHY_SCRAMBLE_MANUAL_DETECT].value > 0){
			PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_ab);
			if(isScrambling)	{PHY_REG_M17A0_Wr02(port, hdmi_phy_addr_ab, scr_man_mode, 0x1, scr_man_val, 0x1);}
			else 				{PHY_REG_M17A0_Wr02(port, hdmi_phy_addr_ab, scr_man_mode, 0x1, scr_man_val, 0x0);}
			PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_ab);
		}
		else{
			PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_ab);
			PHY_REG_M17A0_Wr02(port, hdmi_phy_addr_ab, scr_man_mode, 0x0, scr_man_val, 0x0);
			PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_ab);
		}


		/* 0x5D : EQ_RS_MAN (EQ_RS_MAN = 3G:6/6G:12)  */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_5d);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_5d, eq_rs_man, lowfreqGain);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_5d);

		/* 0x93 : 0x10 (DR_N2 = 1) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_93);
		if(is6G)	{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_93, dr_n2, 0x1);}
		else 		{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_93, dr_n2, 0x0);}
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_93);

		HDMI20_PHY_M17A0_Rx_SetTCSAddVal(port, tcsAddVal);

		/* 0x7D : 0xF3 (TCS_REPEAT_OFF = 1, TCS_DIVIDE_METHOD = 3) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_7d);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_7d, tcs_repeat_off, gHDMI20RxDevControler[HDMI20__PHY_TCS_REPEAT_OFF].value);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_7d, tcs_divide_method, 0x3);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_7d, diff_advantage, 7);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_7d);


		/* 0x39 : EQ_CAL_MODE_VAL 0->1 : Redo EQ offset calibration when lowfreqGain(RS) value changes */
		if(wasEQmodeChanged){
			HDMI20_PHY_M17A0_Reset_EqOffsetCalibration(port, 1, __L__);
			HDMI20_PHY_M17A0_Reset_EqOffsetCalibration(port, 0, __L__);
		}

		/* 2016/07/21 : Audio Issue for 6G */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_3c);
		if(is6G){
			PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_3c, pll_aud_man_val, 0x3);
			PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_3c, pll_aud_man_mode, 0x1);	
		}
		else{
			PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_3c, pll_aud_man_val, 0x0);
			PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_3c, pll_aud_man_mode, 0x0);	
		}
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_3c);

		ret = RET_OK;
	}while(0);

	return ret;
}

int HDMI20_PHY_M17A0_IsPhyPdbPowerOn(UINT8 port)
{
	UINT32 data;
	int ret = RET_ERROR;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		/* Phy PDB Control */
		data = gHDMI20RxHandler[port].top_read(HDMI20_RX_MAIN_PHY_CTRL);
		data &= HDMI20_RX_MAIN_PHY_CTRL_PHYPDB;
		
		if(data)
		{
			if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 1515){
				HDMI20_DBG("DBG %d : PDB is ON\n", port);
			}
			ret = RET_OK;
		}
		else{
			if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 1515){
				HDMI20_DBG("DBG %d : PDB is OFF", port);
			}
			ret = RET_ERROR;
		}

	}while(0);

	return ret;
}

int HDMI20_PHY_M17A0_ControlPhyPDB(UINT8 port, BOOLEAN bOnOff)
{
	UINT32 data;
	int ret = RET_ERROR;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;;
		}

		HDMI20_PHY("Notice %d : Phy PDB Control[%d]\n", port, (int)bOnOff);

		/* Phy PDB Control */
		data = gHDMI20RxHandler[port].top_read(HDMI20_RX_MAIN_PHY_CTRL);
		if(bOnOff)	data |= HDMI20_RX_MAIN_PHY_CTRL_PHYPDB;
		else		data &= (~HDMI20_RX_MAIN_PHY_CTRL_PHYPDB);
		gHDMI20RxHandler[port].top_write(HDMI20_RX_MAIN_PHY_CTRL, data);

		if(bOnOff){
			/* For only ON operation : To use OFF situation inside of ISR */
			msleep(1);	// Required 1msec after PHY PDB UP to SET I2C RSTN
		}

		/* Phy I2C Ctrl */
		data = gHDMI20RxHandler[port].top_read(HDMI20_RX_PHY_I2C);
		if(bOnOff)	data |= HDMI20_RX_PHY_I2C_I2C_RSTN;
		else		data &= (~HDMI20_RX_PHY_I2C_I2C_RSTN);
		gHDMI20RxHandler[port].top_write(HDMI20_RX_PHY_I2C, data);

		ret = RET_OK;
	}while(0);

	return ret;
}


int HDMI20_PHY_M17A0_CheckLinkPhyLock(UINT8 port, int isClear)
{
	int ret = RET_ERROR;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;;
		}

		if(isClear){
			gHDMI20RxHandler[port].linkPhyLocked = 0;
			ret = RET_OK;
		}
		else{
			if(gHDMI20RxHandler[port].ctrl.bsp_read(0x30) & 0x00000001){
				gHDMI20RxHandler[port].linkPhyLocked  = 1;
				ret = RET_OK;
			}
			else{
				gHDMI20RxHandler[port].linkPhyLocked  = 0;
				ret = RET_ERROR;
			}
		}
	}while(0);

	return ret;
}

int HDMI20_PHY_M17A0_Reset_EqOffsetCalibration(UINT8 port, UINT8 isReset, UINT32 callerId)
{
	int ret = RET_ERROR;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;;
		}

		HDMI20_PHY("Notice %d : Phy EQ Offset Calibration Reset : [%s]. Caller[%d]\n", port, isReset?"Reset Activate":"Reset Clear", callerId); 

		/* 0x39 (hdmi_phy_addr_39) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_39);
		if(isReset)	{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_39, eq_cal_mode_val, 0x0);}
		else 		{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_39, eq_cal_mode_val, 0x1);}
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_39);

		ret = RET_OK;
	}while(0);

	return ret;
}

int HDMI20_PHY_M17A0_PowerControl_PLLPDB(UINT8 port, UINT8 isDown, UINT32 callerId)
{
	int ret = RET_ERROR;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;;
		}

		HDMI20_PHY("Notice %d : Phy PLL PDB Power Control : [%s]. Caller[%d]\n", port, isDown?"Down":"Up", callerId); 

		/* hdmi_phy_addr_03 */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_03);
		if(isDown)	{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_03, cr_pll_pdb, 0x0);}
		else 		{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_03, cr_pll_pdb, 0x1);}
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_03);

		ret = RET_OK;
	}while(0);

	return ret;
}


int HDMI20_PHY_M17A0_Reset_PLLPDB(UINT8 port, UINT8 isReset, UINT32 callerId)
{
	int ret = RET_ERROR;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;;
		}

		HDMI20_PHY("Notice %d : Phy PLL PDB Reset : [%s]. Caller[%d]\n", port, isReset?"Reset Activate":"Reset Clear", callerId); 

		/* CR_PLL_RESETB_PDB */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_03);
		if(isReset)	{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_03, cr_pll_resetb, 0x0);}
		else 		{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_03, cr_pll_resetb, 0x1);}
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_03);

		ret = RET_OK;
	}while(0);

	return ret;
}

int HDMI20_PHY_M17A0_Restart_TCS(UINT8 port, UINT8 isRestart, UINT32 callerId)
{
	int ret = RET_ERROR;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;;
		}

		HDMI20_PHY("Notice %d : Phy TCS Restart : [%s]. Caller[%d]\n", port, isRestart?"Restart Activate":"Restart Clear", callerId); 

		/* CR_I2C_HDMI20_MODE Set */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_83);
		if(isRestart)	{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_83, tcs_en, 0x0);}
		else 		{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_83, tcs_en, 0x1);}
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_83);

		ret = RET_OK;
	}while(0);

	return ret;
}

int HDMI20_PHY_M17A0_Reset_ModeSel(UINT8 port, UINT8 isReset, UINT32 callerId)
{
	int ret = RET_ERROR;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;;
		}

		HDMI20_PHY("Notice %d : Phy mode Reset : [%s]. Caller[%d]\n", port, isReset?"Reset Activate":"Reset Clear", callerId); 

		/* CR_I2C_HDMI20_MODE Set */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_05);
		if(isReset)	{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_05, cr_mode_sel_resetb, 0x0);}
		else 		{PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_05, cr_mode_sel_resetb, 0x1);}
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_05);

		gHDMI20RxHandler[port].tmds_change = false;

		ret = RET_OK;
	}while(0);

	return ret;
}

int HDMI20_PHY_M17A0_Check_TCSDone(UINT8 port)
{

	int ret = RET_ERROR;
	int isTcsDone= 0;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		/* Step 1. Check TCS Done */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_63);
		PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_63, tcs_done, isTcsDone);

		/* DBG Print */
		if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 4242){
			if(!isTcsDone) HDMI20_DBG("DBG %d : TCS not done. TCS_Done[0x%x]\n", port, isTcsDone);
			else HDMI20_DBG("DBG %d : TCS done! TCS_Done[0x%x]\n", port, isTcsDone);
		}
		
		if(isTcsDone)	{ gHDMI20RxHandler[port].phyTCSDone = TRUE; ret = RET_OK; }
		else 			{ gHDMI20RxHandler[port].phyTCSDone = FALSE; ret = RET_ERROR; }

	} while(0);

	return ret;
}

int HDMI20_PHY_M17A0_CheckTcsHist(UINT8 port)
{
	int ret = RET_ERROR;
	int tcsHistCheckResult = 0;
	int tcsMinVariation[HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY];
	int tcsMaxVariation[HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY];
	int i,y;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		if(gHDMI20RxHandler[port].phy_stable_cnt > gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value){
			if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 4246){
				HDMI20_DBG("DBG %d : Phy Already in Stable State[%d]\n", port, gHDMI20RxHandler[port].phy_stable_cnt);
			}
			
			ret = RET_OK;
			break;
		}

		/* Stop on Encrypted Video */
		if((gHDMI20RxHandler[port].ctrl.bsp_read(0xFC) & 0x00000300) != 0x0){
			if(gHDMI20RxHandler[port].phy_stable_cnt <= gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value){
				HDMI20_PHY("DBG %d : Checking Stopped Due to Encrypted Data[0x%08x]\n", port, gHDMI20RxHandler[port].ctrl.bsp_read(0xFC));

				gHDMI20RxHandler[port].phy_stable_cnt = gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value;
			}
			ret = RET_OK;
		}

		if((gHDMI20RxHandler[port].stopedBetweenStablize)||((gHDMI20RxHandler[port].ctrl.bsp_read(0x360) & 0x10000000) != 0)){
			gHDMI20RxHandler[port].stopedBetweenStablize = false;
			if(gHDMI20RxHandler[port].phy_stable_cnt <= gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value){
				HDMI20_PHY("DBG %d : Checking Stopped Due to AKSV or DVI status\n", port);
				gHDMI20RxHandler[port].phy_stable_cnt = gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value;
			
			
			}
			ret = RET_OK;
		}

		if(gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value == 0){
			/* Defence code for when this value is zero.. it will crash the linux system by dividing by zero */
			if(gHDMI20RxHandler[port].phy_stable_cnt <= gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value){
				HDMI20_PHY("DBG %d : Checking Stopped Due to TMDS-Range-ZERO\n", port);
				gHDMI20RxHandler[port].phy_stable_cnt = gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value;
			}
			ret = RET_OK;
			break;
		}

		if(gHDMI20RxHandler[port].phy_tmds_clk <= gHDMI20RxDevControler[HDMI20__PHY_TCS_RERUN_TMDS_THRESHOLD].value){
			if(gHDMI20RxHandler[port].phy_stable_cnt <= gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value){
				HDMI20_PHY("DBG %d : Checking Stopped Due to TMDS-Non-Range\n", port);
				gHDMI20RxHandler[port].phy_stable_cnt = gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value;
			}
			/* Do Not perform on low TMDS CLocks */
			ret = RET_OK;
		}

		/* Get variation */
		tcsHistCheckResult = 0;

		for(i=0; i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){
			tcsMinVariation[i] = 0;	
			tcsMaxVariation[i] = 0;

			for(y=0; y<(gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value-1); y++){
				if(abs(gHDMI20RxHandler[port].phyTCSMinHist[i][y] -  gHDMI20RxHandler[port].phyTCSMinHist[i][y+1]) >= tcsMinVariation[i]){
					tcsMinVariation[i] = abs(gHDMI20RxHandler[port].phyTCSMinHist[i][y] -  gHDMI20RxHandler[port].phyTCSMinHist[i][y+1]);
				}

				if( abs(gHDMI20RxHandler[port].phyTCSMaxHist[i][y] -  gHDMI20RxHandler[port].phyTCSMaxHist[i][y+1]) >= tcsMaxVariation[i]){
					tcsMaxVariation[i] = abs(gHDMI20RxHandler[port].phyTCSMaxHist[i][y] -  gHDMI20RxHandler[port].phyTCSMaxHist[i][y+1]);
				}
	
			}

			if((tcsMinVariation[i] > gHDMI20RxDevControler[HDMI20__PHY_PDB_TCS_HIST_THRESHOLD].value)||(tcsMaxVariation[i] > gHDMI20RxDevControler[HDMI20__PHY_PDB_TCS_HIST_THRESHOLD].value)){
				tcsHistCheckResult++;
			}
		}


		if(tcsHistCheckResult == 0){
			if(gHDMI20RxHandler[port].phy_stable_cnt <= gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value){
				//gHDMI20RxHandler[port].phy_stable_cnt = gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value;
			}
			ret = RET_OK;
		}

		if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 4245){
			for(i=0; i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){
				HDMI20_DBG("DBG %d : Channel[%d]->TCSMin maxVar[%d], TCSMax maxVar[%d]\n", port, i, tcsMinVariation[i], tcsMaxVariation[i]);
				for(y=0; y<(gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value-1); y++){
					HDMI20_DBG("DBG %d : HIST[%d-%d]==>  ABS(MIN[%d] - MIN[%d])  ABS(MAX[%d] - MAX[%d])\n", port, y, y+1, gHDMI20RxHandler[port].phyTCSMinHist[i][y], gHDMI20RxHandler[port].phyTCSMinHist[i][y+1], gHDMI20RxHandler[port].phyTCSMaxHist[i][y], gHDMI20RxHandler[port].phyTCSMaxHist[i][y+1]);
				}
			}
		}

	} while(0);

	return ret;
}

int HDMI20_PHY_M17A0_IsPhyTCSStable(UINT8 port)
{
	int ret = RET_ERROR;
	int tcs_unstable = 0;
	int i;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		/* Step 1. Check TCS Done */
		if(gHDMI20RxHandler[port].phyTCSDone == FALSE){
			break;
		}

		for(i=0;i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY;i++){
			if(gHDMI20RxHandler[port].phyTCSDiff[i] <= gHDMI20RxDevControler[HDMI20__PHY_TCS_THRESHOLD].value){
				tcs_unstable++;
			}
		}

		if(tcs_unstable == 0){
			ret = RET_OK;
		}

	} while(0);

	return ret;
}

UINT8 HDMI20_PHY_M17A0_Get_TMDS_FREQ(UINT8 port, int isMSB)
{
	UINT8 tmds_value = 0;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		if(isMSB){
			PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_31); 
			PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_31, tmds_freq_15_8, tmds_value);
		}
		else{
			PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_32); 
			PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_32, tmds_freq_7_0, tmds_value);
		}

	} while(0);

	return tmds_value;
}

void HDMI20_PHY_M17A0_UpdateModeSelStatus(UINT8 port)
{
	UINT32 modeSelStatus = 0;

	/* Port defence */
	if(port >= HDMI20_NUM_OF_RX_PORTS){
		HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
		return;
	}

	PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_36); 
	PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_36, mode_sel_st, modeSelStatus);

	gHDMI20RxHandler[port].phyModeSelStatus = modeSelStatus;

	return;
}

void HDMI20_PHY_M17A0_UpdatePhyTMDSclock(UINT8 port)
{
	UINT32 tmdsVal;

	/* Port defence */
	if(port >= HDMI20_NUM_OF_RX_PORTS){
		HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
		return;
	}
	
	/* Calculate */
	tmdsVal = ((((UINT32)HDMI20_PHY_M17A0_Get_TMDS_FREQ(port, 1) & 0x000000FF)<<8) | ((UINT32)HDMI20_PHY_M17A0_Get_TMDS_FREQ(port, 0) & 0x000000FF));

	/* Range Detector for exception case */
	if((tmdsVal >= gHDMI20RxDevControler[HDMI20__PHY_TMDS_EXCEPTIONRANGE_LOW].value) &&(tmdsVal <= gHDMI20RxDevControler[HDMI20__PHY_TMDS_EXCEPTIONRANGE_HIGH].value)\
			&&(gHDMI20RxHandler[port].phyInitiatedMode == 0)){
		gHDMI20RxHandler[port].phyCurrentTMDSExceptionRange = 1;
	}
	else{
		gHDMI20RxHandler[port].phyCurrentTMDSExceptionRange = 0;
	}


	if(gHDMI20RxDevControler[HDMI20__PHY_TCS_ENABLE_RANGE_EQ].value > 0){
		if(gHDMI20RxHandler[port].phyCurrentTMDSExceptionRange != (gHDMI20RxHandler[port].phyPrevTMDSExceptionRange)){

			if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 4243){
				HDMI20_DBG(" Notice [%d] TMDS Range Changed from [%d]->[%d]\n", port, gHDMI20RxHandler[port].phyPrevTMDSExceptionRange, gHDMI20RxHandler[port].phyCurrentTMDSExceptionRange);

				HDMI20_DBG(" Notice [%d] Change TCS [%s] mode!. [25~40Mhz]=>[%d] / [40~80Mhz]=>[%d]\n", port, gHDMI20RxHandler[port].phyCurrentTMDSExceptionRange?"AUTO":"MANUAL",\
						gHDMI20RxDevControler[HDMI20__PHY_TCS_MANUAL_EQ_MODE_0].value, gHDMI20RxDevControler[HDMI20__PHY_TCS_MANUAL_EQ_MODE_1].value);
			}

			if(gHDMI20RxHandler[port].phyCurrentTMDSExceptionRange > 0){

				PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_61);
				PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_61, tcs_mode_sel, 1);
				PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_61);
			}
			else{

				PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_61);
				PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_61, tcs_mode_sel, 0);
				PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_61);
			}
		}


		/* Update TMDS Range Flag */
		gHDMI20RxHandler[port].phyPrevTMDSExceptionRange = gHDMI20RxHandler[port].phyCurrentTMDSExceptionRange;
	}

	if((tmdsVal == 0) && (tmdsVal != gHDMI20RxHandler[port].phy_tmds_clk)){
		HDMI20_PHY(" Notice [%d] : TMDS went to ZERO![%d]->[%d]\n", port, gHDMI20RxHandler[port].phy_tmds_clk, tmdsVal);

		/* Reset HDCP1.4 flag status */
		gHDMI20RxHandler[port].isHDCP14 = 0;
		
		gHDMI20RxHandler[port].tmds_change = 1;
		HDMI20_PHY_M17A0_InitiateTCSHist(port);
	}
	else if((abs(tmdsVal -  gHDMI20RxHandler[port].phy_tmds_clk) >= gHDMI20RxDevControler[HDMI20__PHY_TMDS_CHANGE_TRESHOLD].value )&&(gHDMI20RxDevControler[HDMI20__RESET_PHY_STABLE_ON_TMDS_CHANGE].value >0 )){
		if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 1757){
			HDMI20_DBG(" Notice [%d] : PHY TMDS changed detected[%d]->[%d]\n", port, 	gHDMI20RxHandler[port].phy_tmds_clk, tmdsVal);
		}
		HDMI20_PHY_M17A0_InitiateTCSHist(port);
	}

	gHDMI20RxHandler[port].phy_tmds_clk = tmdsVal;

	return;
}

int HDMI20_PHY_M17A0_Update_TMDS_TCS_Value(UINT8 port, int isClear)
{

	int ret = RET_ERROR;
	int i;
	int tcs_min[HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY] = {0,};
	int tcs_max[HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY] = {0xff, 0xff, 0xff};
	int tcs_diff[HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY] = {0,};
	int tcs_result[HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY] = {0,};

	do{
		/* Port defence */
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		if(isClear){
			/* Step 1. Memset TCS value */
			memset((void *)&gHDMI20RxHandler[port].phyTCSDiff, 0, (sizeof(int) * HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY));
			memset((void *)&gHDMI20RxHandler[port].phyTCSMin,  0, (sizeof(int) * HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY));
			memset((void *)&gHDMI20RxHandler[port].phyTCSMax,  0, (sizeof(int) * HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY));
			memset((void *)&gHDMI20RxHandler[port].phyTCSResult,  0, (sizeof(int) * HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY));
		}
		else{
			/* Step 1. Check TCS min for every TMDS channel */
			PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_6c); PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_6c, cs_min_ch0, tcs_min[0]);
			PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_6e); PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_6e, cs_min_ch1, tcs_min[1]);
			PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_70); PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_70, cs_min_ch2, tcs_min[2]);

			/* Step 2. Check TCS Max for every TMDS channel */
			PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_6d); PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_6d, cs_max_ch0, tcs_max[0]);
			PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_6f); PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_6f, cs_max_ch1, tcs_max[1]);
			PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_71); PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_71, cs_max_ch2, tcs_max[2]);

			/* Step 3. Check TCS Result */
			PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_69); PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_69, cs_ch0, tcs_result[0]);
			PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_6a); PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_6a, cs_ch1, tcs_result[1]);
			PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_6b); PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_6b, cs_ch2, tcs_result[2]);


			/* Calculate TCS MIN/MAX differnce for all TDMS channel */
			for(i=0; i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){ 
				tcs_diff[i] = abs(tcs_max[i] - tcs_min[i]);
			}

			/* DBG Print */
			if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 4242){
				HDMI20_DBG("DBG %d : PHY TCS Min[%d/%d/%d]/Max[%d/%d/%d]/diff[%d/%d/%d]\n", port,\
						tcs_min[0], tcs_min[1], tcs_min[2], tcs_max[0], tcs_max[1], tcs_max[2],\
						tcs_diff[0], tcs_diff[1], tcs_diff[2]);
			}

			/* Update TCS value */
			for(i=0;i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){ 
				gHDMI20RxHandler[port].phyTCSDiff[i] 	= tcs_diff[i];
				gHDMI20RxHandler[port].phyTCSMin[i] 		= tcs_min[i];
				gHDMI20RxHandler[port].phyTCSMax[i] 		= tcs_max[i];
				gHDMI20RxHandler[port].phyTCSResult[i] 	= tcs_result[i];
			}

		}
		ret = RET_OK;
	} while(0);

	return ret;
}

int HDMI20_PHY_M17A0_Rx_SetTCSAddVal(int port, UINT8 tcsAddVal)
{
	/* TCS_EOM_ADD_VAL */

	/* TCS EOM ADD VAL */
	/* 0x8A : 0x05 (TCS_EOM_ADD_VAL = 5) */
	PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_8a);
	PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_8a, tcs_eom_add_val, tcsAddVal);
	PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_8a);

	if(gHDMI20RxHandler[port].phyInitiatedMode > 0){
		/* 0x8B : 0x05 (TCS_ADD_VAL1 = 5) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_8b);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_8b, tcs_add_val1, tcsAddVal+1);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_8b);

		/* 0x8C : 0x05 (TCS_ADD_VAL2 = 5) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_8c);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_8c, tcs_add_val2, tcsAddVal+1);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_8c);

		/* 0x8D : 0x05 (TCS_ADD_VAL3 = 5) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_8d);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_8d, tcs_add_val3, tcsAddVal+1);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_8d);

		/* 0x8E : 0x05 (TCS_ADD_VAL4 = 5) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_8e);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_8e, tcs_add_val4, tcsAddVal+1);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_8e);
	}
	else{
		/* 0x8B : 0x05 (TCS_ADD_VAL1 = 5) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_8b);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_8b, tcs_add_val1, tcsAddVal);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_8b);

		/* 0x8C : 0x05 (TCS_ADD_VAL2 = 5) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_8c);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_8c, tcs_add_val2, tcsAddVal);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_8c);

		/* 0x8D : 0x05 (TCS_ADD_VAL3 = 5) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_8d);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_8d, tcs_add_val3, tcsAddVal);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_8d);

		/* 0x8E : 0x05 (TCS_ADD_VAL4 = 5) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_8e);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_8e, tcs_add_val4, tcsAddVal);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_8e);

	}

	return RET_OK;
}

int HDMI20_PHY_M17A0_Rx_Initiate_Phy(int port, int isUD)
{
	int ret = RET_ERROR;
	UINT8 lowfreqGain = 0;
	UINT8 tcsAddVal = 0;
	UINT32 regData;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		if(gHDMI20RxHandler[port].initiated == 0){
			HDMI20_ERROR("Device handler was not initiated.\n");
			break;
		}

		/* Step 1 : PHY PDB=1, PHY_I2C_RSNT = 1 */
		if(HDMI20_PHY_M17A0_IsPhyPdbPowerOn(port) < 0){
			HDMI20_PHY("Notice %d : Phy PDB was Low but 5V High. Set PHY PDB to HIGH\n", port);
			HDMI20_PHY_M17A0_ControlPhyPDB(port, 1);
		}

		/* Reset PDB Reset Counter */
		gHDMI20RxHandler[port].phyPDBResetCounter = 0;
		HDMI20_PHY_M17A0_InitiateTCSHist(port);

		/* Important to clear ManualSYnc value */
		HDMI20_HAL_ClearManualSyncSetting(port);

		/* Reset CH0~2 MIN/MAX abnormal count*/ 
		gHDMI20RxHandler[port].phyTCSMinMaxDiffZeroAccumCount = 0;

		/* DBG : Always SCDC scrambling enable */
		if(gHDMI20RxDevControler[HDMI20__FORCE_SCDC_INSERTION].value > 0){ isUD = 1;}

		/* Flag for 3G/6G */
		gHDMI20RxHandler[port].phyInitiatedMode = isUD;

		if(isUD){
			tcsAddVal = gHDMI20RxDevControler[HDMI20__PHY_6G_TCS_ADD_VAL].value;
			lowfreqGain = gHDMI20RxDevControler[HDMI20__PHY_RS_GAIN_FOR_6G].value;
		}
		else{
			tcsAddVal = gHDMI20RxDevControler[HDMI20__PHY_3G_TCS_ADD_VAL].value;
			lowfreqGain = gHDMI20RxDevControler[HDMI20__PHY_RS_GAIN_FOR_3G].value;
		}

		/* Reset DCM */
		gHDMI20RxHandler[port].ctrl.previous_video.deep_color_mode = 24;

		HDMI20_HAL_ClearChangeFlags(port);

		HDMI20_PHY("Notice [%d] : Initate Phy called with [%d](0:FHD/1:UHD). RS Gain[0x%x]. TcsAddVal[0x%x]\n",port, isUD, lowfreqGain, tcsAddVal);

		/* Set local mute on PHy initiate */
		HDMI20_HAL_Rx_SetLocalVideoMute(port, 1, 0, __L__);

		/* H15B0 New HDMI Phy Register Settings : Below values are updated based on 2015/07/07 phy document*/
		/* 0x44 : 0x1B(ODT Impedence : 90 Ohm) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_44);
		PHY_REG_M17A0_Wr02(port, hdmi_phy_addr_44, man_odt50, 0x1, i2c_odt_hdmi50, 0x1d);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_44);

		/* 0x42 : [2:0]<= 0x5 */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_42);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_42, odt_val_adj, 0x5);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_42);


		/* 0x2F : 0x30(MAN_CON_SEL = 1) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_2f);
		PHY_REG_M17A0_Wr02(port, hdmi_phy_addr_2f, man_con_sel, 0x1, i2c_con_sel_mode, 0x1);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_2f);

		/* 0x61 : 0x01 (RS_MAN_SEL = 1) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_61);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_61, eq_rs_mode_sel, 0x1);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_61);

		/* 0x18 : 0x5 (VBGR = 5) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_18);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_18, cr_vbgr_ctrl, 0x5);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_18);

		/* 0x30 : 0x10 (EQ_DOHG = 1) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_30);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_30, eq_dohg, 0x1);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_30);

		/* 0x20 : 0x02 (MANUAL HDMI20_MODE = 0) / 0xAB : 0x02 (SCR_MAN_OFF) / 0x5D : 0x06(EQ_RS_MAN=6)... */
		HDMI20_PHY_M17A0_Set_3G6G_Mode(port, 0, isUD, isUD, lowfreqGain);
		HDMI20_PHY_M17A0_Reset_ModeSel(port, 1, __L__);
		HDMI20_PHY_M17A0_Reset_ModeSel(port, 0, __L__);

		/* 0x11 : 0x34 (CR_ICP_ADJ2 = 3) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_11);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_11, cr_icp_adj2, 0x3);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_11);

		/* 0x53 : 0x01 (EQ_EVAL_TIME2) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_53);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_53, eq_eval_time_7_0, 0x1);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_53);

		/* 0x7B : 0x10 ( TCS_SCDT = 1) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_7b);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_7b, tcs_scdt, 0x1);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_7b);

		/* 0x7D : 0x13 (TCS_REPEAT_OFF = 1, TCS_DIVIDE_METHOD = 3) */
		// Removed this part due to the fact that it is already inside of 3G6G_mode_set function.

		/* TCS_EOM_ADD_VAL */
		HDMI20_PHY_M17A0_Rx_SetTCSAddVal(port, tcsAddVal);

		/* 0x8F : 0x86 (Bound0, 1) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_8f);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_8f, min_bound0, 0x8);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_8f, min_bound1, 0x6);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_8f);


		/* 0x90 : 0x64 (Bound1, 2) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_90);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_90, min_bound2, 0x6);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_90, min_bound3, 0x4);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_90);


		/* 0xDB : 0x23 (FIFO_MODE = 2) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_db);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_db, fifo_mode, 0x2);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_db);

		/* 0xF7 : 0x06 (EQ_FREQ_DIV_CH0 = 6) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_f7);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_f7, eq_freq_div, 0x6);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_f7);

		/* 0x59 : 0x08 (CK_MODE_CS_MAN_00 = 8) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_59);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_59, ck_mode_cs_man_00, gHDMI20RxDevControler[HDMI20__PHY_TCS_MANUAL_EQ_MODE_0].value);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_59);

		/* 0x5A : 0x08 (CK_MODE_CS_MAN_01 = 8) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_5a);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_5a, ck_mode_cs_man_01, gHDMI20RxDevControler[HDMI20__PHY_TCS_MANUAL_EQ_MODE_1].value);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_5a);

		/* 0x5B : 0x08 (CK_MODE_CS_MAN_10 = 8) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_5b);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_5b, ck_mode_cs_man_10, gHDMI20RxDevControler[HDMI20__PHY_TCS_MANUAL_EQ_MODE_2].value);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_5b);

		/* 0x5C : 0x08 (CK_MODE_CS_MAN_11 = 8) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_5c);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_5c, ck_mode_cs_man_11, gHDMI20RxDevControler[HDMI20__PHY_TCS_MANUAL_EQ_MODE_3].value);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_5c);

		/* 0x5E : 0x04 (CS_MAN_CH0 = 4) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_5e);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_5e, eq_cs_man_ch0, 0x4);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_5e);

		/* 0x5F : 0x04 (CS_MAN_CH1 = 4) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_5f);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_5f, eq_cs_man_ch1, 0x4);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_5f);

		/* 0x60 : 0x04 (CS_MAN_CH2 = 4) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_60);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_60, eq_cs_man_ch2, 0x4);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_60);

		/* 0x84 : 0x21 (TCS_SCOPE = 1) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_84);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_84, tcs_scope, 0x1);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_84);
		
		/* 0x7C : 0x88 (MAIN_PRE_OPTION = 2) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_7c);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_7c, man_pre_option, 0x2);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_7c, tcs_boundary, 0x10);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_7c);

		/* 0x82 : 0x81 (ERROR_UNIT = 10^3) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_82);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_82, tot_error_unit_sel , 0x1);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_82);

		/* 0x96 : 0x83 (PHASE_REPEAT_NUM = 3) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_96);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_96, phase_repeat_num, 0x3);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_96);
		
	
		/* 0x95 : 0x01 (PHANTOM_MAN_VAL = 1) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_95);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_95, phantom_man_val, 0x1);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_95);


		/* 0x80 : 0x30 (TCS_PERIOD_SEL = 2) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_80);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_80, tcs_period_sel, gHDMI20RxDevControler[HDMI20__USE_PHY_TCS_PERIOD_SEL].value);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_80);

		if(gHDMI20RxDevControler[HDMI20__TCS_ERR_SELECT].value > 0) {
			/* 0x80 : 0x30 (TCS_PERIOD_SEL = 3) */
			PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_80);
			PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_80, tcs_err_sel, gHDMI20RxDevControler[HDMI20__TCS_ERR_SELECT].value);
			PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_80);
		}

		/* 0x85 : 0x0A (REG_TCS_MAN_PRE = A) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_85);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_85, reg_tcs_man_pre, 0xA);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_85);

		/* 0x86 : 0x00 (REG_TCS_MAN_MEA_1 = 0) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_86);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_86, reg_tcs_man_mea_14_8, 0x0);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_86);

		/* 0x87 : 0x0A (REG_TCS_MAN_MEA_2 = A) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_87);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_87, reg_tcs_man_mea_7_0, 0xA);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_87);


		/* 0x01 : 0x10 (RESETB_ALL = 1) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_01);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_01, resetb_all, 0x1);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_01);

		/* 0x3A : 0x30 (ODT_PDB = 1) */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_3a);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_3a, eq_man_odt_pdb, 0x1);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_3a);

		/* 0x1C : 0x10 */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_1c);
		PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_1c, freq_error_man, 0x0);
		PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_1c);

		/* ARC */
		if(gHDMI20RxHandler[port].isAudioARCMode){
			regData = gHDMI20RxHandler[port].top_read(0xC);
			regData |= 0x00000001;

			gHDMI20RxHandler[port].top_write(0xC, regData);
		}
		else{
			regData = gHDMI20RxHandler[port].top_read(0xC);
			regData &= (~0x00000001);
			gHDMI20RxHandler[port].top_write(0xC, regData);
		}

		HDMI20_AUDIO("Init Phy : port(%d) ARCmode(%d)", port, gHDMI20RxHandler[port].isAudioARCMode);

		ret = RET_OK;
	} while(0);

	return ret;
}

static void __HDMI20_PHY_M17A0_SetPhyExceptionCase(UINT8 port, HDMI20_HAL_PHY_EXCEPTION_CASE_T phyCase, int isReverse)
{
	UINT8 tcsAddVal = 0;	// For reverse set

	do{
		/* Port Defence */
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		if((phyCase == HDMI20_HAL_PHY_EXCEPTION_CASE_NONE)||(phyCase >= HDMI20_HAL_PHY_EXCEPTION_CASE_MAXNUM)){
			break;
		}

		if(isReverse){
			//HDMI20_PHY("Notice %d : Reset Phy Exception Case[0x%08x]\n", port, phyCase);	
		}
		else{
			HDMI20_SWWA("Notice %d : Execute Phy Exception Case[0x%08x]\n", port, phyCase);	
		}

		switch(phyCase)
		{
			case HDMI20_HAL_PHY_EXCEPTION_CTS22_23_FIX:
				{
					/* 0x7D : 0xX3 (TCS_DIVIDE_METHOD = 3) */
					PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_7d);
					PHY_REG_M17A0_Wr01(port, hdmi_phy_addr_7d, tcs_divide_method, 0x1);
					PHY_REG_M17A0_WrFL(port, hdmi_phy_addr_7d);
				}break;

			case HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_HIGH:
				{
					if(isReverse){
						if(gHDMI20RxHandler[port].phyInitiatedMode){
							tcsAddVal = gHDMI20RxDevControler[HDMI20__PHY_6G_TCS_ADD_VAL].value;
						}
						else{
							tcsAddVal = gHDMI20RxDevControler[HDMI20__PHY_3G_TCS_ADD_VAL].value;
						}

						HDMI20_PHY_M17A0_Rx_SetTCSAddVal(port, tcsAddVal);
						gHDMI20RxHandler[port].phyExceptionState &= (~HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_HIGH);

					}
					else{
						HDMI20_PHY_M17A0_Rx_SetTCSAddVal(port, gHDMI20RxDevControler[HDMI20__PHY_MIN_HIGH_TCSVAL].value);
						gHDMI20RxHandler[port].phyExceptionState |= HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_HIGH;
					}
				}
				break;
			case HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_ALLZERO:
				{
					if(isReverse){
						tcsAddVal = gHDMI20RxDevControler[HDMI20__PHY_3G_TCS_ADD_VAL].value;
						HDMI20_PHY_M17A0_Rx_SetTCSAddVal(port, tcsAddVal);

						gHDMI20RxHandler[port].phyExceptionState &= (~HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_ALLZERO);
					}
					else{
						HDMI20_PHY_M17A0_Rx_SetTCSAddVal(port, gHDMI20RxDevControler[HDMI20__PHY_TCS_ALLMIN_ADDVAL].value);

						gHDMI20RxHandler[port].phyExceptionState |= HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_ALLZERO;
					}
				}
				break;
			case HDMI20_HAL_PHY_EXCEPTION_TCS_6G_MIN_LOW:
				{
					if(isReverse){
						if(gHDMI20RxHandler[port].phyInitiatedMode){
							tcsAddVal = gHDMI20RxDevControler[HDMI20__PHY_6G_TCS_ADD_VAL].value;
						}
						else{
							tcsAddVal = gHDMI20RxDevControler[HDMI20__PHY_3G_TCS_ADD_VAL].value;
						}

						HDMI20_PHY_M17A0_Rx_SetTCSAddVal(port, tcsAddVal);
						gHDMI20RxHandler[port].phyExceptionState &= (~HDMI20_HAL_PHY_EXCEPTION_TCS_6G_MIN_LOW);
					}
					else{
						HDMI20_PHY_M17C0_Rx_SetTCSAddVal(port, gHDMI20RxDevControler[HDMI20__PHY_TCS_6G_ALLMIN_ADDVAL].value);
						/* Set Flag Up */
						gHDMI20RxHandler[port].phyExceptionState |= HDMI20_HAL_PHY_EXCEPTION_TCS_6G_MIN_LOW;
					}
				}
				break;
			default :
				{
					/* Do none */	
				}break;
		}

	} while(0);
}


static void __HDMI20_PHY_M17A0_CheckPhyExceptionCase(UINT8 port, int resetClear)
{
	/* This function should only be called once there is a TCS Done, and phy is in a good state */
	int i;
	UINT8 tcsDiff = 0; 	/* For HDMI20_PHY_M17A0_EXCEPTION_CTS22_23_FIX condition check */
	int isAllTCSMinOverThres = 0;
	int isAllTCSMinUnderThres = 0;
	int isAll6GTCSMinUnderThres = 0;
	int isAll6GTCSMax1F=0;

	do{
		/* Port Defence */
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		if(resetClear){
			gHDMI20RxHandler[port].phyExceptionState = HDMI20_HAL_PHY_EXCEPTION_CASE_NONE;

			/* Exception Case #1 Reverse */
			// No need due to cable detection case 

			/* Exception Case #2 Reverse */	
			if((gHDMI20RxHandler[port].phyExceptionState & HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_HIGH) != 0x0){
				__HDMI20_PHY_M17A0_SetPhyExceptionCase(port, HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_HIGH, 1); // Same as MINMAX Low reverse exception case
			}

			/* Exception Case #3 Reverse */	
			if((gHDMI20RxHandler[port].phyExceptionState & HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_ALLZERO) != 0x0){
				__HDMI20_PHY_M17A0_SetPhyExceptionCase(port, HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_ALLZERO, 1); // Same as MINMAX Low reverse exception case
			}

			/* Exception Case #4 Reverse */	
			if((gHDMI20RxHandler[port].phyExceptionState & HDMI20_HAL_PHY_EXCEPTION_TCS_6G_MIN_LOW) != 0x0){
				__HDMI20_PHY_M17A0_SetPhyExceptionCase(port, HDMI20_HAL_PHY_EXCEPTION_TCS_6G_MIN_LOW, 1); // Same as MINMAX Low reverse exception case
			}

		}
		else{

			/* Exception Case #1 : 2015/08/27 => CTS 2-2/2-3 Test improvment
			 *                   : For any channel, IF(4 < CS_MAX - CS_MIN < 7), TCS Divide Method to 1/2 mode(1)*/
			if((gHDMI20RxHandler[port].phyExceptionState & HDMI20_HAL_PHY_EXCEPTION_CTS22_23_FIX) == 0x0){
				for(i=0;i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){ 
					tcsDiff = abs(gHDMI20RxHandler[port].phyTCSMax[i] - gHDMI20RxHandler[port].phyTCSMin[i]);
					if((tcsDiff > 4) && (tcsDiff < 7)){
						HDMI20_SWWA("Warning %d : Detected 4<(TCS DIFF)<7 on CH[%d].\n", port, i);

						/* Execute Exception case */
						/* 2016.08.30 : Do not operate this WA because phy does this on-itself */
						//__HDMI20_PHY_M17A0_SetPhyExceptionCase(port, HDMI20_PHY_M17A0_EXCEPTION_CTS22_23_FIX, 0);
						break;
					}
					else{
						if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 323){

						}
					}
				}

				if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 323){
					if((gHDMI20RxHandler[port].phyExceptionState & HDMI20_HAL_PHY_EXCEPTION_CTS22_23_FIX) == 0x0){
						HDMI20_DBG("DBG %d : Do not match for Exception case[0x%08x]\n", port, HDMI20_HAL_PHY_EXCEPTION_CTS22_23_FIX);
					}
				}
			}
			else{
				if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 323){
					HDMI20_DBG("DBG %d : Exception case already Set for [%d]\n", port, gHDMI20RxHandler[port].phyExceptionState);
				}
			}
			/* End of Exception Case #1 */

			/* Exception Case #2 : 2015/09/14 => IF TCS MIN >=0x8, TMDS CLock > 200Mhz TCS min add val => 0x4 */
			if((gHDMI20RxHandler[port].phyExceptionState & HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_HIGH) == 0x0) {
				for(i=0;i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){ 

					if(gHDMI20RxHandler[port].phyTCSMin[i] >= gHDMI20RxDevControler[HDMI20__PHY_TCSMIN_HIGH_THRES].value){
						isAllTCSMinOverThres+= 1;
					}

				}

				if((isAllTCSMinOverThres >= 1)\
						&&(gHDMI20RxHandler[port].phy_tmds_clk >= gHDMI20RxDevControler[HDMI20__PHY_TCSMIN_LOW_TMDS_CLK].value)){
					HDMI20_SWWA("Warning %d : At least one TCS MIN>=[%d], TMDS Clk>[%d] detected\n",\
							port, gHDMI20RxDevControler[HDMI20__PHY_TCSMIN_HIGH_THRES].value, gHDMI20RxDevControler[HDMI20__PHY_TCSMIN_LOW_TMDS_CLK].value);
					/* Execute Exception case */
					__HDMI20_PHY_M17A0_SetPhyExceptionCase(port, HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_HIGH, 0);

				}
				else{
					if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 323){
						HDMI20_DBG("DBG %d : No Exception case. TCSMinOverAccum[%d], TMDS Clk[%d]\n", port, isAllTCSMinOverThres, gHDMI20RxHandler[port].phy_tmds_clk);
					}
				}
			}
			/* Exception Case #3 : 2016/12/13 => IF TCS MIN = 0x0, TMDS CLock > 200Mhz TCS min add val => 0xC */
			if((gHDMI20RxHandler[port].phyExceptionState & HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_ALLZERO) == 0x0) {
				for(i=0;i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){ 

					if(gHDMI20RxHandler[port].phyTCSMin[i] <= gHDMI20RxDevControler[HDMI20__PHY_TCS_ALLMIN_THRES].value){
						isAllTCSMinUnderThres += 1;
					}

				}

				if((isAllTCSMinUnderThres>= 3)\
						&&(gHDMI20RxHandler[port].phy_tmds_clk >= gHDMI20RxDevControler[HDMI20__PHY_TCS_ALLMIN_TMDS_THRES].value)\
						&&(gHDMI20RxHandler[port].phyInitiatedMode == 0)){
					HDMI20_SWWA("Warning %d : All TCS MIN is below [%d], TMDS Clk >= [%d] detected\n",\
							port, gHDMI20RxDevControler[HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_ALLZERO].value, gHDMI20RxDevControler[HDMI20__PHY_TCS_ALLMIN_TMDS_THRES].value);
					/* Execute Exception case */
					__HDMI20_PHY_M17A0_SetPhyExceptionCase(port, HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_ALLZERO, 0);

				}
				else{
					if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 323){
						HDMI20_DBG("DBG %d : No Exception case. TCSMinUnderCount[%d], TMDS Clk[%d]. UD[%d]\n", port, isAllTCSMinUnderThres, gHDMI20RxHandler[port].phy_tmds_clk, gHDMI20RxHandler[port].phyInitiatedMode);
					}
				}
			}
			else{
				if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 323){
					HDMI20_DBG("DBG %d : Exception case already Set for [0x%08x]\n", port, gHDMI20RxHandler[port].phyExceptionState);
				}
			}
			
			/* Exception Case #4 : 2017/09/07 => IF 6G Mode, ALL TCS MIN <=0x1 then  add val => 0x8 */
			if((gHDMI20RxHandler[port].phyExceptionState & HDMI20_HAL_PHY_EXCEPTION_TCS_6G_MIN_LOW) == 0x0) {
				for(i=0;i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){ 

					if(gHDMI20RxHandler[port].phyTCSMin[i] <= gHDMI20RxDevControler[HDMI20__PHY_TCS_6G_ALLMIN_THRES].value){
						isAll6GTCSMinUnderThres += 1;
					}

					if(gHDMI20RxHandler[port].phyTCSMax[i] >= gHDMI20RxDevControler[HDMI20__PHY_TCS_6G_ALLMAX_THRES].value){
						isAll6GTCSMax1F += 1;
					}
				}

				if((isAll6GTCSMinUnderThres >= HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY) &&\
						(isAll6GTCSMax1F >=  HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY) && (gHDMI20RxHandler[port].phyInitiatedMode > 0)){
					HDMI20_PHY("Warning %d : All 6G TCS MIN <= [%d] && TCS MAX >= [%d] detected\n", port,\
							gHDMI20RxDevControler[HDMI20__PHY_TCS_6G_ALLMIN_THRES].value, gHDMI20RxDevControler[HDMI20__PHY_TCS_6G_ALLMAX_THRES].value);
					/* Execute Exception case */
					__HDMI20_PHY_M17A0_SetPhyExceptionCase(port, HDMI20_HAL_PHY_EXCEPTION_TCS_6G_MIN_LOW, 0);
				}
				else{
					if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 323){
						HDMI20_DBG("DBG %d : No Exception case. 6G TCSMinUnderAccum[%d], TCSMaxOverAccum[%d]\n", port, isAll6GTCSMinUnderThres, isAll6GTCSMax1F);
					}
				}
			}

		}
	} while(0);
}

int HDMI20_PHY_M17A0_Check_TCSRecovery(UINT8 port)
{

	int ret = RET_ERROR;
	int phyTCSRecovery[HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY] = {0,};

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		/* Step 1. Check TCS Done */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_76);
		PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_76, tot_sync_recover_ch0, phyTCSRecovery[0]);

		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_77);
		PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_77, tot_sync_recover_ch1, phyTCSRecovery[1]);

		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_78);
		PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_78, tot_sync_recover_ch2, phyTCSRecovery[2]);

		/* Step 2. Put in data */
		gHDMI20RxHandler[port].phyTCSRecovery[0] = phyTCSRecovery[0];
		gHDMI20RxHandler[port].phyTCSRecovery[1] = phyTCSRecovery[1];
		gHDMI20RxHandler[port].phyTCSRecovery[2] = phyTCSRecovery[2];

		ret = RET_OK;
	} while(0);

	return ret;
}


int HDMI20_PHY_M17A0_Check_TCSError(UINT8 port)
{

	int ret = RET_ERROR;
	int phyTCSError[HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY] = {0,};

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		/* Step 1. Check TCS Done */
		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_76);
		PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_76, tot_tmds_error_ch0, phyTCSError[0]);

		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_77);
		PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_77, tot_tmds_error_ch1, phyTCSError[1]);

		PHY_REG_M17A0_RdFL(port, hdmi_phy_addr_78);
		PHY_REG_M17A0_Rd01(port, hdmi_phy_addr_78, tot_tmds_error_ch2, phyTCSError[2]);

		/* Step 2. Put in data */
		gHDMI20RxHandler[port].phyTCSError[0] = phyTCSError[0];
		gHDMI20RxHandler[port].phyTCSError[1] = phyTCSError[1];
		gHDMI20RxHandler[port].phyTCSError[2] = phyTCSError[2];

		ret = phyTCSError[0] + phyTCSError[1] + phyTCSError[2];
	} while(0);

	return ret;
}


