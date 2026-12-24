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

#include "hdmi20_rx_phy_m19a0.h"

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
int gPhyCounter_M19A0[HDMI20_NUM_OF_RX_PORTS] = {0,};

HDMI20_PHY_REG_CTRL_M19A0_T phyReg_m19a0[HDMI20_NUM_OF_RX_PORTS];
HDMI20_PHY_REG_CTRL_B1_M19A0_T phyReg_B1_m19a0[HDMI20_NUM_OF_RX_PORTS];

int gPhyDfeBLevelStatus_M19A0[HDMI20_NUM_OF_RX_PORTS] = {0,};
/*----------------------------------------------------------------------------------------
    Implementation
----------------------------------------------------------------------------------------*/
static void __HDMI20_PHY_M19A0_CheckPhyExceptionCase(UINT8 port, int resetClear);
static void __HDMI20_PHY_M19A0_SetPhyExceptionCase(UINT8 port, HDMI20_HAL_PHY_EXCEPTION_CASE_T phyCase, int isReverse);

static int __HDMI20_PHY_M19A0_CheckSCDT(UINT8 port);
static void __HDMI20_PHY_M19A0_SetPhaseSW(UINT8 port);
static int __HDMI20_PHY_M19A0_Check_CRDone(UINT8 port);

static UINT32 __HDMI20_PHY_M19A0_Get_TMDS_FREQ_APB(UINT8 port);
static void __HDMI20_PHY_M19A0_SetDFE_B1LevelBaseOnTCS(UINT8 port, int isTcsDone, int isForce);
static void __HDMI20_PHY_M19A0_SWWA_SetDeltaScanAddVal(UINT8 port, int isSet);


/* IOCTL */
int HDMI20_PHY_M19A0_Rx_Get_PHYStatus(LX_HDMI_PHY_INFORM_T *pData, int size, int updatePhyI2C, int isInternalCall)
{
	int ret = RET_ERROR;
	LX_HDMI_PHY_INFORM_T userdata;
	UINT32 tempData;
	UINT32 valuefor5V[HDMI20_NUM_OF_RX_PORTS] = {0,};
	int i;

	int tcsRecovery = 0;
	int tcsError = 0;
	int isCrDone = 0;
	int updateTcsValue = 0;

	do{
		if(pData == NULL){
			HDMI20_ERROR("Error! Null pointer recieved from USER!\n");
			break;
		}

		if(size != sizeof(LX_HDMI_PHY_INFORM_T)){
			HDMI20_ERROR("Error! Abnormal data size!([%zu] != [%d]) \n", sizeof(LX_HDMI_PHY_INFORM_T), size);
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
					tcsError = HDMI20_PHY_M19A0_Check_TCSError(i);
					tcsRecovery = HDMI20_PHY_M19A0_Check_TCSRecovery(i);
					isCrDone = __HDMI20_PHY_M19A0_Check_CRDone(i);

					updateTcsValue = HDMI20_PHY_M19A0_Update_TMDS_TCS_Value(i, 0);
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

int HDMI20_PHY_M19A0_InitiatePhySystemCtrl(UINT8 port)
{
	int ret = RET_ERROR;

	do{
		HDMI20_PHY("[%s] Entered for port[%d]\n", __F__, port);

		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		/* Mem allocate Phy Block #0 SHDW space */
		if((phyReg_m19a0[port].shdw.addr == NULL)){
			phyReg_m19a0[port].shdw.addr = (UINT32 *)OS_KMalloc((size_t)sizeof(HDMI20_PHY_REG_M19A0_T));

		}
		else {
			OS_Free((void *)phyReg_m19a0[port].shdw.addr);
			phyReg_m19a0[port].shdw.addr = (UINT32 *)OS_KMalloc((size_t)sizeof(HDMI20_PHY_REG_M19A0_T));
		}

		/* Mem allocate Phy Block #1 SHDW space */
		if((phyReg_B1_m19a0[port].shdw.addr == NULL)){
			phyReg_B1_m19a0[port].shdw.addr = (UINT32 *)OS_KMalloc((size_t)sizeof(HDMI20_PHY_REG_B1_M19A0_T));

		}
		else {
			OS_Free((void *)phyReg_B1_m19a0[port].shdw.addr);
			phyReg_B1_m19a0[port].shdw.addr = (UINT32 *)OS_KMalloc((size_t)sizeof(HDMI20_PHY_REG_B1_M19A0_T));
		}

		ret = RET_OK;
	} while(0);

	return ret;
}



void HDMI20_PHY_M19A0_InitiateTCSHist(UINT8 port)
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

void HDMI20_PHY_M19A0_UpdatePhyLockFlag(UINT8 port)
{
	int i;
	int tcsDone = 0;
	int updateTcsValue = 0;
	int isTcsStable = 0;
	int linkPhyLock = 0;
	int phyTcsHistPointer = 0;
	int isCrDone = 0;
	bool isPhyLocked = false;
	bool wasPhyLocked = false;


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


		wasPhyLocked = gHDMI20RxHandler[port].isPhyLocked;

		/* Update Data */
		tcsDone = HDMI20_PHY_M19A0_Check_TCSDone(port);
		
		if((tcsDone == RET_OK)&&(gHDMI20RxHandler[port].ctrl.stable_cnt <= gHDMI20RxDevControler[HDMI20__STABLE_CHECK_CNT].value)){ 
			updateTcsValue = HDMI20_PHY_M19A0_Update_TMDS_TCS_Value(port, 0);
		}
	
		if(gHDMI20RxDevControler[HDMI20__PHY_SW_WA_FOR_PHASE].value > 0){
			isCrDone = __HDMI20_PHY_M19A0_Check_CRDone(port);
		}

		if(gHDMI20RxDevControler[HDMI20__PHY_DELTA_MODE].value  == 0) {
			isTcsStable = HDMI20_PHY_M19A0_IsPhyTCSStable(port);
		}
		else{
			isTcsStable = 1;
		}

		linkPhyLock = HDMI20_PHY_M19A0_CheckLinkPhyLock(port, 0);

		/* Check Phy Lock */
		if(tcsDone >= 0){
			if(isTcsStable >= 0){
				/* Insert TCS results in buffer */
				phyTcsHistPointer = gPhyCounter_M19A0[port] % (gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value);
				gPhyCounter_M19A0[port]++;
		
				if(gPhyCounter_M19A0[port] >= gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value){
					gPhyCounter_M19A0[port] = 0;
				}


				for(i=0;i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){ 
					gHDMI20RxHandler[port].phyTCSMinHist[i][phyTcsHistPointer] = gHDMI20RxHandler[port].phyTCSMin[i];
					gHDMI20RxHandler[port].phyTCSMaxHist[i][phyTcsHistPointer] = gHDMI20RxHandler[port].phyTCSMax[i];
				}


				if(HDMI20_PHY_M19A0_CheckTcsHist(port) == RET_OK){

					if(gHDMI20RxHandler[port].phy_stable_cnt ==  gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value){
						HDMI20_PHY("Notice %d : Phy TCS MIN/MAX Average was stable within [%d] for [%d]msec.\n", port, \
								gHDMI20RxHandler[port].phy_stable_cnt, (gHDMI20RxHandler[port].phy_stable_cnt * gHDMI20Thread.mSleep));
					
						/* DFE B1 value increase when on TCS Done */


						/* T8 : Cable Connect no-signal issue */
						gHDMI20RxHandler[port].ctrl.bsp_write(0xFF0,  gHDMI20RxDevControler[HDMI20__LINK_REG_0XFF0_RESET_VALUE_0].value);

						gHDMI20RxHandler[port].phy_stable_cnt++;
					}

					isPhyLocked = true;

					/* Reset TCS Min/Max Zero Accum Count */
					gHDMI20RxHandler[port].phyTCSMinMaxDiffZeroAccumCount = 0;

					/* Execute any Phy Exception Case */
					if(gHDMI20RxDevControler[HDMI20__PHY_ENABLE_PHY_EXCEPTION_CASE].value > 0){
						__HDMI20_PHY_M19A0_CheckPhyExceptionCase(port, 0);
					}
				}
				else{
					HDMI20_PHY("Notice %d : Restart TCS for stability. 0xFC[0x%08x] Stability Check Cnt[%d]\n", port,  gHDMI20RxHandler[port].ctrl.bsp_read(0xFC),gHDMI20RxHandler[port].phy_stable_cnt);
				
					gHDMI20RxHandler[port].phy_rst_request = 1;
					HDMI20_PHY_M19A0_Reset_ModeSel(port, 1, __L__);
					HDMI20_PHY_M19A0_Reset_ModeSel(port, 0, __L__);
				}

				if(gHDMI20RxHandler[port].phy_stable_cnt < gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value){
					gHDMI20RxHandler[port].phy_stable_cnt++;
			
				
					if(gHDMI20RxHandler[port].phy_stable_cnt ==  gHDMI20RxDevControler[HDMI20__PHY_STABLE_THRESHOLD].value){
						gHDMI20RxHandler[port].phy_stable_cnt--;
					}
				}
			}
			else{
				/* Exeception Case */
				/* Case #1. Restart TCS when TCS MIN/MAX is not valid : Only for 6G status */
				if(gHDMI20RxDevControler[HDMI20__PHY_TCS_MODESEL_WEIRD].value > 0){
					for(i=0;i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){ 
						if(abs(gHDMI20RxHandler[port].phyTCSMin[i] - gHDMI20RxHandler[port].phyTCSMax[i]) <= gHDMI20RxDevControler[HDMI20__PHY_TCS_THRESHOLD].value){
							HDMI20_SWWA("Notice %d : Found WEIRD TCS MIN/MAX after TCS Done! CH[%d]. Accum[%d]\n", port, i, gHDMI20RxHandler[port].phyTCSMinMaxDiffZeroAccumCount);
							HDMI20_PHY_M19A0_Reset_ModeSel(port, 1, __L__);
							HDMI20_PHY_M19A0_Reset_ModeSel(port, 0, __L__);
							break;
						}
					}
					break;
				}
			}
		}

		if(tcsDone < 0){
			/* O18 A0, M17 C0 Phy Phase bug SW WA */
			if(gHDMI20RxDevControler[HDMI20__PHY_SW_WA_FOR_PHASE].value > 0){
				if(isCrDone >= 0){
					if(__HDMI20_PHY_M19A0_CheckSCDT(port) >= 0){
						HDMI20_SWWA("Notice %d : Detected CR done with SCDT Done\n", port);

						PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_a2);
						PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_a2, dr_n2, 0x7);
						PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_a2);
						/* TCS_EN = 1 */
						HDMI20_PHY_M19A0_Restart_TCS(port, 0, __L__);

						/* 0xB0 : 0xXX (dfe_dig_on = A) */
						PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_b0);
						PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_b0, dfe_dig_on, gHDMI20RxDevControler[HDMI20__PHY_SET_DFE].value);
						PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_b0);
					}
					else{
						//HDMI20_SWWA("Notice %d : Waiting SCDT(CR Done)\n", port);
					}
				}
				else{
					//HDMI20_SWWA("Notice %d : Waiting CR Done\n", port);
				}
			}
		}

	}while(0);

	if(port < HDMI20_NUM_OF_RX_PORTS){
		gHDMI20RxHandler[port].isPhyLocked = isPhyLocked;
	}

	/* Only For O18/M17 C0 : Phy Phase SW WA reset for TCS loss */
	if((gHDMI20RxDevControler[HDMI20__PHY_SW_WA_FOR_PHASE].value > 0) && (port < HDMI20_NUM_OF_RX_PORTS)){
		if((gHDMI20RxHandler[port].isPhyLocked != true)&&(wasPhyLocked == true)){
			HDMI20_SWWA("Notice %d : Detected Reset On Phy PHASE SW WA\n", port);

			__HDMI20_PHY_M19A0_SetPhaseSW(port);
		}
	}	

	/* Reset Phy Exception case history when PHY LOCK is toggled to FALSE */
	if(gHDMI20RxDevControler[HDMI20__PHY_ENABLE_PHY_EXCEPTION_CASE].value > 0){
		if(port < HDMI20_NUM_OF_RX_PORTS){
			if( gHDMI20RxHandler[port].isPhyLocked != true ){
				__HDMI20_PHY_M19A0_CheckPhyExceptionCase(port, 1);
			}
		}
	}

	/* DBG PRINT */
	if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 4242){
		HDMI20_DBG("DBG %d : tcsDone[%d] / updateTcsValue[%d] / isTcsStable[%d]\n", port, tcsDone,updateTcsValue,isTcsStable);
	}

}


/* IOCTL */
int HDMI20_PHY_M19A0_Rx_AccessPhy(UINT8 port, LX_HDMI20_PHY_ACCESS_T *pPhyCtrl, int size)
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
			HDMI20_ERROR("Error! Abnormal data size!([%zu] != [%d]) \n", sizeof(LX_HDMI20_PHY_ACCESS_T) , size);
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

		if(data.regBank){
			if(data.isWrite){
				REG_WriteI2C(PHY_REG_M19A0_I2C_IDX, gHDMI20RxHandler[port].phyI2CSlaveAddr_B1<<1, data.regAddr, data.data);
			}
			else{
				REG_ReadI2C(PHY_REG_M19A0_I2C_IDX, gHDMI20RxHandler[port].phyI2CSlaveAddr_B1<<1, data.regAddr, (UINT8 *)&data.data);
			}

		}
		else{
			if(data.isWrite){
				REG_WriteI2C(PHY_REG_M19A0_I2C_IDX, gHDMI20RxHandler[port].phyI2CSlaveAddr<<1, data.regAddr, data.data);
			}
			else{
				REG_ReadI2C(PHY_REG_M19A0_I2C_IDX, gHDMI20RxHandler[port].phyI2CSlaveAddr<<1, data.regAddr, (UINT8 *)&data.data);
			}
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



int HDMI20_PHY_M19A0_Set_3G6G_Mode(UINT8 port, UINT8 isAuto, UINT8 is6G, UINT8 isScrambling, UINT8 lowfreqGain)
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
		if(gHDMI20RxDevControler[HDMI20__PHY_ENABLE_PHY_EXCEPTION_CASE].value > 0){
			__HDMI20_PHY_M19A0_CheckPhyExceptionCase(port, 1);
		}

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
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_20);

		if(isAuto)	{PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_20, cr_i2c_hdmi20_mode, 0x0);}
		else 		{PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_20, cr_i2c_hdmi20_mode, 0x1);}
		if(is6G)	{PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_20, cr_man_hdmi20, 0x1);}
		else 		{PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_20, cr_man_hdmi20, 0x0);}
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_20);


		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_e8);
		if(is6G) {PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_e8, delta_add_val, 0);}
		else {PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_e8, delta_add_val, gHDMI20RxDevControler[HDMI20__PHY_TMDS_EXCEPTION_2_ADDVAL].value);}
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_e8);

		/* 0xAD : SCR_EN_MODE, Disable Decorder */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_ad);
		if(gHDMI20RxDevControler[HDMI20__PHY_SCRAMBLE_MANUAL_DETECT].value > 0){
			if(isScrambling)	{PHY_REG_B1_M19A0_Wr02(port, hdmi_phy_addr_ad, scr_man_mode, 0x1, scr_man_val, 0x1);}
			else 				{PHY_REG_B1_M19A0_Wr02(port, hdmi_phy_addr_ad, scr_man_mode, 0x1, scr_man_val, 0x0);}
		}
		else{
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_ad);
			PHY_REG_B1_M19A0_Wr02(port, hdmi_phy_addr_ad, scr_man_mode, 0x0, scr_man_val, 0x0);
		}
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_ad, tmds_bypass, 0x0);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_ad);

				/* 0x4B : EQ_RS_MAN Ch 0 (EQ_RS_MAN = 3G:6/6G:12)  */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_4b);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_4b, eq_rs_man_ch0, lowfreqGain);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_4b);

		/* 0x4C : EQ_RS_MAN Ch 1 (EQ_RS_MAN = 3G:6/6G:12)  */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_4c);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_4c, eq_rs_man_ch1, lowfreqGain);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_4c);

		/* 0x4D : EQ_RS_MAN Ch 2 (EQ_RS_MAN = 3G:6/6G:12)  */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_4d);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_4d, eq_rs_man_ch2, lowfreqGain);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_4d);

		/* 0xA2 : 0x10 (DR_N2 = 1) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_a2);
		if(is6G)	{PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_a2, dr_n2, 0x1);}
		else 		{PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_a2, dr_n2, 0x0);}
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_a2);

		/* 0x8A ~ 0x8E */
		HDMI20_PHY_M19A0_Rx_SetTCSAddVal(port, tcsAddVal);
		HDMI20_PHY_M19A0_Rx_SetNewTCSAddVal(port, gHDMI20RxDevControler[HDMI20__PHY_TCS_NEW_ADD_VAL].value);

		/* 0x7C : 0x90 (MAIN_PRE_OPTION = 2) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_7c);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_7c, man_pre_option, 0x2);
		if(is6G)	{PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_7c, tcs_boundary, gHDMI20RxDevControler[HDMI20__PHY_EQ_6G_TCS_BOUNDARY].value);}
		else		{PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_7c, tcs_boundary, gHDMI20RxDevControler[HDMI20__PHY_EQ_3G_TCS_BOUNDARY].value);}
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_7c);


		/* 0x39 : EQ_CAL_MODE_VAL 0->1 : Redo EQ offset calibration when lowfreqGain(RS) value changes */
		if(wasEQmodeChanged){
			HDMI20_PHY_M19A0_Reset_EqOffsetCalibration(port, 1, __L__);
			HDMI20_PHY_M19A0_Reset_EqOffsetCalibration(port, 0, __L__);
		}

		/* Only For O18/M17 C0 : Phy Phase SW WA reset for TCS loss */
		if(gHDMI20RxDevControler[HDMI20__PHY_SW_WA_FOR_PHASE].value > 0){
			HDMI20_PHY("Notice %d : Detected Reset On Phy PHASE SW WA\n", port);
			__HDMI20_PHY_M19A0_SetPhaseSW(port);
		}

		/* 2016/07/21 : Audio Issue for 6G */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_3c);
		if(is6G){
			PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_3c, pll_aud_man_val, 0x3);
			PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_3c, pll_aud_man_mode, 0x1);	
		}
		else{
			PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_3c, pll_aud_man_val, 0x0);
			PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_3c, pll_aud_man_mode, 0x0);	
		}
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_3c);

		ret = RET_OK;
	}while(0);

	return ret;
}

int HDMI20_PHY_M19A0_IsPhyPdbPowerOn(UINT8 port)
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

int HDMI20_PHY_M19A0_ControlPhyPDB(UINT8 port, BOOLEAN bOnOff)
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


int HDMI20_PHY_M19A0_CheckLinkPhyLock(UINT8 port, int isClear)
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

int HDMI20_PHY_M19A0_Reset_EqOffsetCalibration(UINT8 port, UINT8 isReset, UINT32 callerId)
{
	int ret = RET_ERROR;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;;
		}

		HDMI20_PHY("Notice %d : Phy EQ Offset Calibration Reset : [%s]. Caller[%d]\n", port, isReset?"Reset Activate":"Reset Clear", callerId); 

		/* 0x39 (hdmi_phy_addr_39) */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_39);
		if(isReset)	{PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_39, eq_cal_mode_val, 0x0);}
		else 		{PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_39, eq_cal_mode_val, 0x1);}
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_39);

		ret = RET_OK;
	}while(0);

	return ret;
}

int HDMI20_PHY_M19A0_PowerControl_PLLPDB(UINT8 port, UINT8 isDown, UINT32 callerId)
{
	int ret = RET_ERROR;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;;
		}

		HDMI20_PHY("Notice %d : Phy PLL PDB Power Control : [%s]. Caller[%d]\n", port, isDown?"Down":"Up", callerId); 

		/* hdmi_phy_addr_03 */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_03);
		if(isDown)	{PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_03, cr_pll_pdb, 0x0);}
		else 		{PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_03, cr_pll_pdb, 0x1);}
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_03);

		ret = RET_OK;
	}while(0);

	return ret;
}


int HDMI20_PHY_M19A0_Reset_PLLPDB(UINT8 port, UINT8 isReset, UINT32 callerId)
{
	int ret = RET_ERROR;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;;
		}

		HDMI20_PHY("Notice %d : Phy PLL PDB Reset : [%s]. Caller[%d]\n", port, isReset?"Reset Activate":"Reset Clear", callerId); 

		/* CR_PLL_RESETB_PDB */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_03);
		if(isReset)	{PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_03, cr_pll_resetb, 0x0);}
		else 		{PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_03, cr_pll_resetb, 0x1);}
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_03);

		ret = RET_OK;
	}while(0);

	return ret;
}

int HDMI20_PHY_M19A0_Restart_TCS(UINT8 port, UINT8 isRestart, UINT32 callerId)
{
	int ret = RET_ERROR;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;;
		}

		HDMI20_PHY("Notice %d : Phy TCS Restart : [%s]. Caller[%d]\n", port, isRestart?"Restart Activate":"Restart Clear", callerId); 

		/* CR_I2C_HDMI20_MODE Set */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_83);
		if(isRestart)	{PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_83, tcs_en, 0x0);}
		else 		{PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_83, tcs_en, 0x1);}
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_83);

		ret = RET_OK;
	}while(0);

	return ret;
}

int HDMI20_PHY_M19A0_Reset_ModeSel(UINT8 port, UINT8 isReset, UINT32 callerId)
{
	int ret = RET_ERROR;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;;
		}

		HDMI20_PHY("Notice %d : Phy mode Reset : [%s]. Caller[%d]\n", port, isReset?"Reset Activate":"Reset Clear", callerId); 

		/* CR_I2C_HDMI20_MODE Set */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_05);
		if(isReset)	{PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_05, cr_mode_sel_resetb, 0x0);}
		else 		{PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_05, cr_mode_sel_resetb, 0x1);}
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_05);

		gHDMI20RxHandler[port].tmds_change = false;

		ret = RET_OK;
	}while(0);

	return ret;
}

static int __HDMI20_PHY_M19A0_Check_CRDone(UINT8 port)
{
	int ret = RET_ERROR;
	int isCrDone = 0;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		/* Step 1. Check TCS Done */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_34);
		PHY_REG_M19A0_Rd01(port, hdmi_phy_addr_34, cr_done, isCrDone);

		/* DBG Print */
		if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 5252){
			if(!isCrDone) HDMI20_DBG("DBG %d : Cr not done. Cr_Done[0x%x]\n", port, isCrDone);
			else HDMI20_DBG("DBG %d : Cr done! Cr_Done[0x%x]\n", port, isCrDone);
		}
		
		if(isCrDone)	{ gHDMI20RxHandler[port].phyCrDone = TRUE; ret = RET_OK; }
		else 			{ gHDMI20RxHandler[port].phyCrDone = FALSE; ret = RET_ERROR; }

	} while(0);

	return ret;
}

int HDMI20_PHY_M19A0_Check_TCSRecovery(UINT8 port)
{

	int ret = RET_ERROR;
	int phyTCSRecovery[HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY] = {0,};

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		/* Step 1. Check TCS Done */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_76);
		PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_76, tot_sync_recover_ch0, phyTCSRecovery[0]);

		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_77);
		PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_77, tot_sync_recover_ch1, phyTCSRecovery[1]);

		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_78);
		PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_78, tot_sync_recover_ch2, phyTCSRecovery[2]);

		/* Step 2. Put in data */
		gHDMI20RxHandler[port].phyTCSRecovery[0] = phyTCSRecovery[0];
		gHDMI20RxHandler[port].phyTCSRecovery[1] = phyTCSRecovery[1];
		gHDMI20RxHandler[port].phyTCSRecovery[2] = phyTCSRecovery[2];

		ret = RET_OK;
	} while(0);

	return ret;
}


int HDMI20_PHY_M19A0_Check_TCSError(UINT8 port)
{

	int ret = RET_ERROR;
	int phyTCSError[HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY] = {0,};

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		/* Step 1. Check TCS Done */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_76);
		PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_76, tot_tmds_error_ch0, phyTCSError[0]);

		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_77);
		PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_77, tot_tmds_error_ch1, phyTCSError[1]);

		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_78);
		PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_78, tot_tmds_error_ch2, phyTCSError[2]);

		/* Step 2. Put in data */
		gHDMI20RxHandler[port].phyTCSError[0] = phyTCSError[0];
		gHDMI20RxHandler[port].phyTCSError[1] = phyTCSError[1];
		gHDMI20RxHandler[port].phyTCSError[2] = phyTCSError[2];

		ret = phyTCSError[0] + phyTCSError[1] + phyTCSError[2];
	} while(0);

	return ret;
}

int HDMI20_PHY_M19A0_Check_TCSDone(UINT8 port)
{

	int ret = RET_ERROR;
	int isTcsDone= 0;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		if(gHDMI20RxDevControler[HDMI20__LINK_USE_TCS_DONE_APB].value > 0){
			/* TCS Done Rise-Edge will be read on Link Top IRQ code */
			
			if(gHDMI20RxHandler[port].phyTCSDone > 0){
				PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_64);
				PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_64, tcs_done, isTcsDone);
			}
			else{
				/* Wait Until LINK TOP IRQ sets phyTCSDone flag */
			}
			
		}
		else{
			/* Step 1. Check TCS Done */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_64);
			PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_64, tcs_done, isTcsDone);
		}
		
		if(isTcsDone)	{ gHDMI20RxHandler[port].phyTCSDone = TRUE; ret = RET_OK; }
		else 			{ gHDMI20RxHandler[port].phyTCSDone = FALSE; ret = RET_ERROR; }

		__HDMI20_PHY_M19A0_SetDFE_B1LevelBaseOnTCS(port, isTcsDone, 0);

		/* DBG Print */
		if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 4242){
			if(!isTcsDone) HDMI20_DBG("DBG %d : TCS not done. TCS_Done[0x%x]\n", port, isTcsDone);
			else HDMI20_DBG("DBG %d : TCS done! TCS_Done[0x%x]\n", port, isTcsDone);
		}

	} while(0);

	return ret;
}

int HDMI20_PHY_M19A0_CheckTcsHist(UINT8 port)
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
				/* T8 : Cable Connect no-signal issue */
				gHDMI20RxHandler[port].ctrl.bsp_write(0xFF0,  gHDMI20RxDevControler[HDMI20__LINK_REG_0XFF0_RESET_VALUE_0].value);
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

int HDMI20_PHY_M19A0_IsPhyTCSStable(UINT8 port)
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

UINT8 HDMI20_PHY_M19A0_Get_TMDS_FREQ(UINT8 port, int isMSB)
{
	UINT8 tmds_value = 0;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		if(isMSB){
			PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_31); 
			PHY_REG_M19A0_Rd01(port, hdmi_phy_addr_31, tmds_freq_15_8, tmds_value);
		}
		else{
			PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_32); 
			PHY_REG_M19A0_Rd01(port, hdmi_phy_addr_32, tmds_freq_7_0, tmds_value);
		}

	} while(0);

	return tmds_value;
}

static UINT32 __HDMI20_PHY_M19A0_Get_TMDS_FREQ_APB(UINT8 port)
{
	UINT32 ret = 0;
	UINT32 data = 0;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		data = gHDMI20RxHandler[port].top_read(HDMI20_RX_AD_CLK_MEAS_HDMI_REF_MEAS_CLK);


		if( (data & 0x00010000) != 0){ 
			ret = data & 0x0000FFFF;
		}
		else {
			if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value != 6543) ret = 0;
			else ret = data & 0x0000FFFF;
		}

	} while(0);

	return ret;
}


void HDMI20_PHY_M19A0_UpdateModeSelStatus(UINT8 port)
{
	UINT32 modeSelStatus = 0;

	/* Port defence */
	if(port >= HDMI20_NUM_OF_RX_PORTS){
		HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
		return;
	}

	PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_36); 
	PHY_REG_M19A0_Rd01(port, hdmi_phy_addr_36, mode_sel_st, modeSelStatus);

	gHDMI20RxHandler[port].phyModeSelStatus = modeSelStatus;

	return;
}

void HDMI20_PHY_M19A0_UpdatePhyTMDSclock(UINT8 port)
{
	UINT32 tmdsVal;
	int isManualEQ = 0;

	/* Port defence */
	if(port >= HDMI20_NUM_OF_RX_PORTS){
		HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
		return;
	}

	/* Check for Manual EQ */
	if ( port == 3 )     { isManualEQ = gHDMI20RxDevControler[HDMI20__PHY_P3_ENABLE_MANUAL_EQ].value; }
	else if ( port == 2) { isManualEQ = gHDMI20RxDevControler[HDMI20__PHY_P2_ENABLE_MANUAL_EQ].value; }
	else if ( port == 1) { isManualEQ = gHDMI20RxDevControler[HDMI20__PHY_P1_ENABLE_MANUAL_EQ].value; }
	else				 { isManualEQ = gHDMI20RxDevControler[HDMI20__PHY_ENABLE_MANUAL_EQ].value; }

	/* Calculate */
	if( gHDMI20RxDevControler[HDMI20__LINK_USE_TMDS_CLK_APB].value > 0){
		tmdsVal = __HDMI20_PHY_M19A0_Get_TMDS_FREQ_APB(port);
	}
	else{
		tmdsVal = ((((UINT32)HDMI20_PHY_M19A0_Get_TMDS_FREQ(port, 1) & 0x000000FF)<<8) | ((UINT32)HDMI20_PHY_M19A0_Get_TMDS_FREQ(port, 0) & 0x000000FF));
	}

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

				PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_61);
				PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_61, tcs_mode_sel, 1);
				PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_61);
			}
			else{
				if(isManualEQ > 0){
					PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_61);
					PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_61, tcs_mode_sel, 2);
					PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_61);
				}
				else{
					PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_61);
					PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_61, tcs_mode_sel, 0);
					PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_61);
				}
			}
		}

		/* Update TMDS Range Flag */
		gHDMI20RxHandler[port].phyPrevTMDSExceptionRange = gHDMI20RxHandler[port].phyCurrentTMDSExceptionRange;
	}

	/* Range Detector for exception case #2 */
	if((tmdsVal >= gHDMI20RxDevControler[HDMI20__PHY_TMDS_EXCEPTION_2_LOW].value) &&(tmdsVal <= gHDMI20RxDevControler[HDMI20__PHY_TMDS_EXCEPTION_2_HIGH].value)\
			&&(gHDMI20RxHandler[port].phyInitiatedMode == 0)){
		gHDMI20RxHandler[port].phyCurrentTMDSExceptionRange_2 = 1;
	}
	else{
		gHDMI20RxHandler[port].phyCurrentTMDSExceptionRange_2 = 0;
	}


	if(gHDMI20RxHandler[port].phyCurrentTMDSExceptionRange_2 != (gHDMI20RxHandler[port].phyPrevTMDSExceptionRange_2)){

		if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 4244){
			HDMI20_DBG(" Notice [%d] TMDS Range #2 Changed from [%d]->[%d]\n", port, gHDMI20RxHandler[port].phyPrevTMDSExceptionRange_2, gHDMI20RxHandler[port].phyCurrentTMDSExceptionRange_2);
		}

		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_aa);
		if(gHDMI20RxHandler[port].phyCurrentTMDSExceptionRange_2 > 0){
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_aa, delta_scope2, 0x1);
		}
		else{
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_aa, delta_scope2, 0x0);
		}
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_aa);
	}
	/* Update TMDS Range Flag */
	gHDMI20RxHandler[port].phyPrevTMDSExceptionRange_2 = gHDMI20RxHandler[port].phyCurrentTMDSExceptionRange_2;
	/* End of Exception case #2 */

	if((tmdsVal == 0) && (tmdsVal != gHDMI20RxHandler[port].phy_tmds_clk)){
		HDMI20_PHY(" Notice [%d] : TMDS went to ZERO![%d]->[%d]\n", port, gHDMI20RxHandler[port].phy_tmds_clk, tmdsVal);

		/* Only For O18/M17 C0 : Phy Phase SW WA reset for TCS loss */
		if(gHDMI20RxDevControler[HDMI20__PHY_SW_WA_FOR_PHASE].value > 0){
			HDMI20_SWWA("Notice %d : Detected Reset On Phy PHASE SW WA\n", port);

			__HDMI20_PHY_M19A0_SetPhaseSW(port);
		}	

		/* Reset HDCP1.4 flag status */
		gHDMI20RxHandler[port].isHDCP14 = 0;
		
		gHDMI20RxHandler[port].tmds_change = 1;
		HDMI20_PHY_M19A0_InitiateTCSHist(port);
	}
	else if((abs(tmdsVal -  gHDMI20RxHandler[port].phy_tmds_clk) >= gHDMI20RxDevControler[HDMI20__PHY_TMDS_CHANGE_TRESHOLD].value )&&(gHDMI20RxDevControler[HDMI20__RESET_PHY_STABLE_ON_TMDS_CHANGE].value >0 )){
		if(gHDMI20RxDevControler[HDMI20__VIDEO_LINE_DEBUGGER].value == 1757){
			HDMI20_DBG(" Notice [%d] : PHY TMDS changed detected[%d]->[%d]\n", port, 	gHDMI20RxHandler[port].phy_tmds_clk, tmdsVal);
		}
		HDMI20_PHY_M19A0_InitiateTCSHist(port);
	}

	gHDMI20RxHandler[port].phy_tmds_clk = tmdsVal;

	return;
}

int HDMI20_PHY_M19A0_Update_TMDS_TCS_Value(UINT8 port, int isClear)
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
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_6c); PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_6c, cs_min_ch0, tcs_min[0]);
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_6e); PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_6e, cs_min_ch1, tcs_min[1]);
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_70); PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_70, cs_min_ch2, tcs_min[2]);

			/* Step 2. Check TCS Max for every TMDS channel */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_6d); PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_6d, cs_max_ch0, tcs_max[0]);
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_6f); PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_6f, cs_max_ch1, tcs_max[1]);
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_71); PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_71, cs_max_ch2, tcs_max[2]);

			/* Step 3. Check TCS Result */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_69); PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_69, cs_ch0, tcs_result[0]);
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_6a); PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_6a, cs_ch1, tcs_result[1]);
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_6b); PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_6b, cs_ch2, tcs_result[2]);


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


int HDMI20_PHY_M19A0_Rx_SetNewTCSAddVal(int port, UINT8 tcsAddVal)
{


	if(gHDMI20RxHandler[port].phyInitiatedMode > 0){
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8a);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8a, tcs_new_add_val0, tcsAddVal);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8a);

		/* 0x8B : 0x05 (tcs_new_add_val1 = 5) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8b);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8b, tcs_new_add_val1, tcsAddVal+1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8b);

		/* 0x8C : 0x05 (tcs_new_add_val2 = 5) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8c);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8c, tcs_new_add_val2, tcsAddVal+1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8c);

		/* 0x8D : 0x05 (tcs_new_add_val3 = 5) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8d);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8d, tcs_new_add_val3, tcsAddVal+1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8d);

		/* 0x8E : 0x05 (tcs_new_add_val4 = 5) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8e);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8e, tcs_new_add_val4, tcsAddVal+1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8e);
	}
	else{
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8a);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8a, tcs_new_add_val0, tcsAddVal+1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8a);
		
		/* 0x8B : 0x05 (tcs_new_add_val1 = 5) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8b);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8b, tcs_new_add_val1, tcsAddVal+1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8b);

		/* 0x8C : 0x05 (tcs_new_add_val2 = 5) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8c);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8c, tcs_new_add_val2, tcsAddVal+1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8c);

		/* 0x8D : 0x05 (tcs_new_add_val3 = 5) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8d);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8d, tcs_new_add_val3, tcsAddVal+1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8d);

		/* 0x8E : 0x05 (tcs_new_add_val4 = 5) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8e);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8e, tcs_new_add_val4, tcsAddVal+1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8e);

	}

	return RET_OK;
}

int HDMI20_PHY_M19A0_Rx_SetTCSAddVal(int port, UINT8 tcsAddVal)
{
	if(gHDMI20RxHandler[port].phyInitiatedMode > 0){
		if(gHDMI20RxDevControler[HDMI20__PHY_EQ_6G_TCS_BOUND_MAN].value > 0){
			/* 0x8A : 0x05 (TCS_EOM_ADD_VAL = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8a);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8a, tcs_eom_add_val, gHDMI20RxDevControler[HDMI20__PHY_EQ_6G_TCS_ADD_BOUND0].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8a);

			/* 0x8B : 0x05 (TCS_ADD_VAL1 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8b);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8b, tcs_add_val1, gHDMI20RxDevControler[HDMI20__PHY_EQ_6G_TCS_ADD_BOUND1].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8b);

			/* 0x8C : 0x05 (TCS_ADD_VAL2 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8c);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8c, tcs_add_val2, gHDMI20RxDevControler[HDMI20__PHY_EQ_6G_TCS_ADD_BOUND2].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8c);

			/* 0x8D : 0x05 (TCS_ADD_VAL3 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8d);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8d, tcs_add_val3, gHDMI20RxDevControler[HDMI20__PHY_EQ_6G_TCS_ADD_BOUND3].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8d);

			/* 0x8E : 0x05 (TCS_ADD_VAL4 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8e);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8e, tcs_add_val4, gHDMI20RxDevControler[HDMI20__PHY_EQ_6G_TCS_ADD_BOUND4].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8e);
		}
		else{
			/* 0x8A : 0x05 (TCS_EOM_ADD_VAL = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8a);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8a, tcs_eom_add_val, tcsAddVal);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8a);

			/* 0x8B : 0x05 (TCS_ADD_VAL1 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8b);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8b, tcs_add_val1, tcsAddVal);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8b);

			/* 0x8C : 0x05 (TCS_ADD_VAL2 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8c);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8c, tcs_add_val2, tcsAddVal);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8c);

			/* 0x8D : 0x05 (TCS_ADD_VAL3 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8d);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8d, tcs_add_val3, tcsAddVal);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8d);

			/* 0x8E : 0x05 (TCS_ADD_VAL4 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8e);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8e, tcs_add_val4, tcsAddVal);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8e);
		}
	}
	else{
		if(gHDMI20RxDevControler[HDMI20__PHY_EQ_3G_TCS_BOUND_MAN].value > 0){
			/* 0x8A : 0x05 (TCS_EOM_ADD_VAL = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8a);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8a, tcs_eom_add_val, gHDMI20RxDevControler[HDMI20__PHY_EQ_3G_TCS_ADD_BOUND0].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8a);

			/* 0x8B : 0x05 (TCS_ADD_VAL1 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8b);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8b, tcs_add_val1, gHDMI20RxDevControler[HDMI20__PHY_EQ_3G_TCS_ADD_BOUND1].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8b);

			/* 0x8C : 0x05 (TCS_ADD_VAL2 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8c);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8c, tcs_add_val2, gHDMI20RxDevControler[HDMI20__PHY_EQ_3G_TCS_ADD_BOUND2].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8c);

			/* 0x8D : 0x05 (TCS_ADD_VAL3 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8d);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8d, tcs_add_val3, gHDMI20RxDevControler[HDMI20__PHY_EQ_3G_TCS_ADD_BOUND3].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8d);

			/* 0x8E : 0x05 (TCS_ADD_VAL4 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8e);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8e, tcs_add_val4, gHDMI20RxDevControler[HDMI20__PHY_EQ_3G_TCS_ADD_BOUND4].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8e);
		}
		else{
			/* 0x8A : 0x05 (TCS_EOM_ADD_VAL = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8a);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8a, tcs_eom_add_val, tcsAddVal);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8a);

			/* 0x8B : 0x05 (TCS_ADD_VAL1 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8b);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8b, tcs_add_val1, tcsAddVal);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8b);

			/* 0x8C : 0x05 (TCS_ADD_VAL2 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8c);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8c, tcs_add_val2, tcsAddVal);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8c);

			/* 0x8D : 0x05 (TCS_ADD_VAL3 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8d);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8d, tcs_add_val3, tcsAddVal);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8d);

			/* 0x8E : 0x05 (TCS_ADD_VAL4 = 5) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_8e);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_8e, tcs_add_val4, tcsAddVal);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_8e);
		}
	}

	return RET_OK;
}

int HDMI20_PHY_M19A0_Rx_Initiate_Phy(int port, int isUD)
{
	int ret = RET_ERROR;
	UINT8 lowfreqGain = 0;
	UINT8 tcsAddVal = 0;
	UINT32 regData;
	int isManualEQ = 0; 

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
		if(HDMI20_PHY_M19A0_IsPhyPdbPowerOn(port) < 0){
			HDMI20_PHY("Notice %d : Phy PDB was Low but 5V High. Set PHY PDB to HIGH\n", port);
			HDMI20_PHY_M19A0_ControlPhyPDB(port, 1);
		}

		/* Check for Manual EQ */
		if ( port == 3 )     { isManualEQ = gHDMI20RxDevControler[HDMI20__PHY_P3_ENABLE_MANUAL_EQ].value; }
		else if ( port == 2) { isManualEQ = gHDMI20RxDevControler[HDMI20__PHY_P2_ENABLE_MANUAL_EQ].value; }
		else if ( port == 1) { isManualEQ = gHDMI20RxDevControler[HDMI20__PHY_P1_ENABLE_MANUAL_EQ].value; }
		else				 { isManualEQ = gHDMI20RxDevControler[HDMI20__PHY_ENABLE_MANUAL_EQ].value; }

		/* Reset PDB Reset Counter */
		gHDMI20RxHandler[port].phyPDBResetCounter = 0;
		HDMI20_PHY_M19A0_InitiateTCSHist(port);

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

		/* PHY TCS Done APB Read */
		if(gHDMI20RxDevControler[HDMI20__LINK_USE_TCS_DONE_APB].value > 0){
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_02);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_02, link_intr_sel, 0x5);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_02);
		}

		/* 0xAA : Delta Scope2 On for HDMI1.4 mode only  */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_aa);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_aa, delta_scope2, 0x0);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_aa);

		/* M19A0 New HDMI Phy Register Settings : Below values are updated based on 2017/06/02 phy document*/
		/* 0x2F : 0x30(MAN_CON_SEL = 1, I2C_CON_SEL_MODE = 1) */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_2f);
		PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_2f, man_con_sel, 0x1);
		PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_2f, i2c_con_sel_mode, 0x1);
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_2f);

		/* 0x18 : 0x5 (VBGR = 5) */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_18);
		PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_18, cr_vbgr_ctrl, 0x5);
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_18);

		/* 0x28:0x1C = 0x11 (INT_R_SEL = 1) */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_1c);
		PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_1c, int_r_sel, 0x1);
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_1c);

		/* 0x38:0xAB = 0x07 (DR_CLK_INV = 1) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_ab);
		if((port == 1) || (port == 2)){
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_ab, muxed_clk_inv, 0x1);
		}
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_ab, dr_clk_inv_ch0, 0x1);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_ab, dr_clk_inv_ch1, 0x1);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_ab, dr_clk_inv_ch2, 0x1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_ab);

		/* 0x30 : 0x10 (EQ_DOHG = 1) */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_30);
		PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_30, eq_dohg, 0x1);
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_30);

		/* 0x47 : 0x40 (ODT_FREQ_DIV = 4) */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_47);
		PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_47, odt_freq_div, 0x4);
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_47);

		/* Test Version #1 : 2017/10/12 CTS */
		/* 0x1F : 0x41 (EQ_ICTRL = 4) */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_1f);
		PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_1f, eq_ictrl, gHDMI20RxDevControler[HDMI20__PHY_EQ_BIAS_CURRENT].value);
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_1f);

		/* 0x14 : 0x11 (IDR_ADJ = 1) */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_14);
		PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_14, idr_adj, 0x1);
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_14);

		/* 0x61 : 0x01 (RS_MAN_SEL = 1) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_61);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_61, eq_rs_mode_sel, 0x1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_61);

		if(isManualEQ > 0){
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_61);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_61, tcs_mode_sel, 2);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_61);
		}
		else{
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_61);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_61, tcs_mode_sel, 0);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_61);
		}

		/* 0x05 : 0x00 (CH0_RW_AUTO_MODE = 0) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_05);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_05, ch0_rw_auto_mode, 0x0);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_05);

		/* 0x20 : 0x02 (MANUAL HDMI20_MODE = 0) / 0xAD : 0xA0 (DISABLE_DECORDER/SCR_MAN_OFF) / 0x5D : 0x06(EQ_RS_MAN=6)... */
		HDMI20_PHY_M19A0_Set_3G6G_Mode(port, 0, isUD, isUD, lowfreqGain);
		HDMI20_PHY_M19A0_Reset_ModeSel(port, 1, __L__); /* EQ_CAL_MODE = 0) */
		HDMI20_PHY_M19A0_Reset_ModeSel(port, 0, __L__); /* EQ_CAL_MODE = 1) */

		/* 0x10 : 0x33 (CR_ICP_ADJ 0/1 = 3/3) */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_10);
		PHY_REG_M19A0_Wr02(port, hdmi_phy_addr_10, cr_icp_adj0, gHDMI20RxDevControler[HDMI20__PHY_CHARGE_PUMP_ADJ_0].value, cr_icp_adj1, gHDMI20RxDevControler[HDMI20__PHY_CHARGE_PUMP_ADJ_1].value);
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_10);

		/* 0x11 : 0x33 (CR_ICP_ADJ 2/3 = 3/3) */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_11);
		PHY_REG_M19A0_Wr02(port, hdmi_phy_addr_11, cr_icp_adj2, gHDMI20RxDevControler[HDMI20__PHY_CHARGE_PUMP_ADJ_2].value, cr_icp_adj3, gHDMI20RxDevControler[HDMI20__PHY_CHARGE_PUMP_ADJ_3].value);
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_11);

		/* 0x53 : 0x01 (EQ_EVAL_TIME2) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_53);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_53, eq_eval_time_7_0, 0x1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_53);

		/* 0x7B : 0x70 ( TCS_SCDT = 1) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_7b);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_7b, tcs_scdt, 0x1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_7b);

		/* 0x7C : 0x90 (MAIN_PRE_OPTION = 2) */
		/* Moved to 3G6G API */

		/* 0x7D : 0x0B (TCS_PERIOD_SEL = 2, TCD_DIVIDE_METHOD = 0x3 ) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_7d);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_7d, tcs_period_sel, gHDMI20RxDevControler[HDMI20__USE_PHY_TCS_PERIOD_SEL].value);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_7d, tcs_divide_method, 0x3);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_7d);

		/* 0x7E :  (TCS_REPEAT_OFF = 0) / (TCS_Error_SEL = 2) */	
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_7e);
		if(gHDMI20RxDevControler[HDMI20__TCS_ERR_SELECT].value > 0) {
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_7e, tcs_err_sel, gHDMI20RxDevControler[HDMI20__TCS_ERR_SELECT].value);
		}
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_7e, tcs_repeat_off, gHDMI20RxDevControler[HDMI20__PHY_TCS_REPEAT_OFF].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_7e);

		/* 0x7F :  0xA9 (tcs_err_limit_basic = 0) */	
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_7f);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_7f, tcs_err_limit_basic, 0x0);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_7f);

		/* TCS_EOM_ADD_VAL */
		HDMI20_PHY_M19A0_Rx_SetTCSAddVal(port, tcsAddVal);
		HDMI20_PHY_M19A0_Rx_SetNewTCSAddVal(port, 3);

		/* 0x80 : 0x86 (Bound0, 1) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_80);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_80, min_bound0, gHDMI20RxDevControler[HDMI20__PHY_EQ_TCS_BOUND0].value);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_80, min_boudn1, gHDMI20RxDevControler[HDMI20__PHY_EQ_TCS_BOUND1].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_80);

		/* 0x81 : 0x64 (Bound1, 2) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_81);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_81, min_boudn2, gHDMI20RxDevControler[HDMI20__PHY_EQ_TCS_BOUND2].value);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_81, min_boudn3, gHDMI20RxDevControler[HDMI20__PHY_EQ_TCS_BOUND3].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_81);

		/* 0xDB : 0x53 (FIFO_MODE = 2) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_db);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_db, fifo_mode, 0x5);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_db);

		/* 0x82 : 0x81 (ERROR_UNIT = 10^3, LooseCheck = 0x1) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_82);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_82, tot_error_unit_sel, 0x1);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_82, loosecheck, 0x1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_82);

		/* 0x95 : 0x03 (PHANTOM_MAN_VAL = 3) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_95);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_95, phantom_man_val, 0x3);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_95);

		/* 0x96 : 0x43 (PHSEL_CAL_ORIGIN = 1, PHASE_REPEAT_NUM = 4) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_96);
		PHY_REG_B1_M19A0_Wr02(port, hdmi_phy_addr_96, phsel_cal_origin, 0x1, phase_repeat_num, 0x3);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_96, phantom_fix_mode, 0x0);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_96);

		/* 0xA3 : 0x01(DR_FILTER = 1) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_a3);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_a3, dr_filter, 0x1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_a3);

		/* 0x85 : 0x60 (REG_B1_TCS_MAN_PRE = d96) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_85);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_85, reg_tcs_man_pre, 0x60);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_85);

		/* 0x86 : 0x00 (REG_B1_TCS_MAN_MEA_1 = 0) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_86);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_86, reg_tcs_man_mea_14_8, 0x0);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_86);

		/* 0x87 : 0x0A (REG_B1_TCS_MAN_MEA_2 = A) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_87);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_87, reg_tcs_man_mea_7_0, 0xA);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_87);

		/* 2018/12/05 : Kim Dong Kyun */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_d4);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_d4, pkt_chk_on, gHDMI20RxDevControler[HDMI20__PHY_TCS_WAIT_PAK_CHK_ON].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_d4);

		/* 0x59 : 0x08 (CK_MODE_CS_MAN_00 = 8) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_59);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_59, ck_mode_cs_man_00, gHDMI20RxDevControler[HDMI20__PHY_TCS_MANUAL_EQ_MODE_0].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_59);

		/* 0x5A : 0x08 (CK_MODE_CS_MAN_01 = 8) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_5a);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5a, ck_mode_cs_man_01, gHDMI20RxDevControler[HDMI20__PHY_TCS_MANUAL_EQ_MODE_1].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_5a);

		/* 0x5B : 0x08 (CK_MODE_CS_MAN_10 = 8) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_5b);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5b, ck_mode_cs_man_10, gHDMI20RxDevControler[HDMI20__PHY_TCS_MANUAL_EQ_MODE_2].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_5b);

		/* 0x5C : 0x08 (CK_MODE_CS_MAN_11 = 8) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_5c);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5c, ck_mode_cs_man_11, gHDMI20RxDevControler[HDMI20__PHY_TCS_MANUAL_EQ_MODE_3].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_5c);

		/* 0x5E : 0x04 (CS_MAN_CH0 = 4) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_5e);
		if ( port == 3 )      { PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5e, eq_cs_man_ch0, gHDMI20RxDevControler[HDMI20__PHY_P3_MANUAL_TCS_ADDVAL_CH0].value); }
		else if ( port == 2 ) { PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5e, eq_cs_man_ch0, gHDMI20RxDevControler[HDMI20__PHY_P2_MANUAL_TCS_ADDVAL_CH0].value); }
		else if ( port == 1 ) { PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5e, eq_cs_man_ch0, gHDMI20RxDevControler[HDMI20__PHY_P1_MANUAL_TCS_ADDVAL_CH0].value); }	
		else                  { PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5e, eq_cs_man_ch0, gHDMI20RxDevControler[HDMI20__PHY_MANUAL_TCS_ADDVAL_CH0].value); }
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_5e);

		/* 0x5F : 0x04 (CS_MAN_CH1 = 4) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_5f);
		if ( port == 3 )      { PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5f, eq_cs_man_ch1, gHDMI20RxDevControler[HDMI20__PHY_P3_MANUAL_TCS_ADDVAL_CH1].value); }
		else if ( port == 2 ) { PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5f, eq_cs_man_ch1, gHDMI20RxDevControler[HDMI20__PHY_P2_MANUAL_TCS_ADDVAL_CH1].value); }
		else if ( port == 1 ) { PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5f, eq_cs_man_ch1, gHDMI20RxDevControler[HDMI20__PHY_P1_MANUAL_TCS_ADDVAL_CH1].value); }	
		else                  { PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5f, eq_cs_man_ch1, gHDMI20RxDevControler[HDMI20__PHY_MANUAL_TCS_ADDVAL_CH1].value); }
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_5f);

		/* 0x60 : 0x04 (CS_MAN_CH2 = 4) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_60);
		if ( port == 3 )      { PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_60, eq_cs_man_ch2, gHDMI20RxDevControler[HDMI20__PHY_P3_MANUAL_TCS_ADDVAL_CH2].value); }
		else if ( port == 2 ) { PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_60, eq_cs_man_ch2, gHDMI20RxDevControler[HDMI20__PHY_P2_MANUAL_TCS_ADDVAL_CH2].value); }
		else if ( port == 1 ) { PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_60, eq_cs_man_ch2, gHDMI20RxDevControler[HDMI20__PHY_P1_MANUAL_TCS_ADDVAL_CH2].value); }	
		else                  { PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_60, eq_cs_man_ch2, gHDMI20RxDevControler[HDMI20__PHY_MANUAL_TCS_ADDVAL_CH2].value); }
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_60);

		/* 0xB0 : 0x1 (DFE_CTLE_MODE = 0, DFE ON) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_b0);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_b0, dfe_dig_on, gHDMI20RxDevControler[HDMI20__PHY_SET_DFE].value);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_b0, dfe_a_on, 0x0);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_b0);

		/* 0x38 : 0xBE/0xC0/0xC2 = DFE_B1_MODE = 1, B1_Level = 0) */
		__HDMI20_PHY_M19A0_SetDFE_B1LevelBaseOnTCS(port, 0, 1);

		/* 2017/06/11 : 0xA8 : 0x00 (Delta Mode ) */
		if(gHDMI20RxDevControler[HDMI20__PHY_DELTA_MODE].value > 0){
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_a8);
			PHY_REG_B1_M19A0_Wr02(port, hdmi_phy_addr_a8, delta_mode_pll0, 0x2, delta_mode_pll1, 0x2);
			PHY_REG_B1_M19A0_Wr02(port, hdmi_phy_addr_a8, delta_mode_pll2, 0x2, delta_mode_pll3, 0x3);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_a8);
		}
		else{
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_a8);
			PHY_REG_B1_M19A0_Wr02(port, hdmi_phy_addr_a8, delta_mode_pll0, 0x0, delta_mode_pll1, 0x0);
			PHY_REG_B1_M19A0_Wr02(port, hdmi_phy_addr_a8, delta_mode_pll2, 0x0, delta_mode_pll3, 0x0);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_a8);
		}

		/* 2018/05/17 : 0xE8 : 0x10 (Delta Mode2 On) */
		if(gHDMI20RxDevControler[HDMI20__PHY_DELTA_MODE2].value > 0){
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_e8);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_e8, delta_scan2_mode, 0x1);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_e8);
		}
		else{
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_e8);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_e8, delta_scan2_mode, 0x0);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_e8);
		}

		/* 0x44 : 0x9C (MAN_ODT50 = 1, I2C_ODT_HDMI50 = 0x1B) */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_44);
		PHY_REG_M19A0_Wr02(port, hdmi_phy_addr_44, man_odt50, 0x1, i2c_odt_hdmi50, 0x1C);
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_44);

		/* Temperary code for bring up. This is not in PHY set doc */
		/* 0x90 : 0x00 (CED_CHECK_MODE = 0x0  ) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_90);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_90, ced_check_mode, gHDMI20RxDevControler[HDMI20__CED_CHECK_MODE].value);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_90, scdt_chk_bypass, gHDMI20RxDevControler[HDMI20__SCDT_CHK_BYPASS].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_90);

		/* 0x93 : 0x15 (CED_ADAPTIVE_PERIOD = 0x2) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_93);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_93, adaptive_period, gHDMI20RxDevControler[HDMI20__PHY_ADAPTIVE_PERIOD].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_93);

		/* 0x91 : 0x23 (CED_OPEN_LENGTH=0x02) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_91);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_91, ced_open_length, gHDMI20RxDevControler[HDMI20__PHY_CED_CHECK_LENGTH].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_91);

		/* 0x92 : 0x10 (chk_infintie_mode=0x1) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_92);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_92, chk_infinite_mode, 0x1);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_92);


		if(gHDMI20RxDevControler[HDMI20__PHY_SW_WA_FOR_PHASE].value > 0){
			__HDMI20_PHY_M19A0_SetPhaseSW(port);
		}
		
		/* 0x01 : 0x10 (RESETB_ALL = 1) */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_01);
		PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_01, resetb_all, 0x1);
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_01);

		/* 0x3A : 0x30 (ODT_PDB = 1) */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_3a);
		PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_3a, eq_man_odt_pdb, 0x1);
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_3a);

		/* S6 device video flicker : 2018/11/21*/
		/* 0x1D : 0x64 (MODE_SEL_THRES = 0x64) */
		PHY_REG_M19A0_RdFL(port, hdmi_phy_addr_1d);
		PHY_REG_M19A0_Wr01(port, hdmi_phy_addr_1d, mode_sel_thres, 0x64);
		PHY_REG_M19A0_WrFL(port, hdmi_phy_addr_1d);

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

static void __HDMI20_PHY_M19A0_SetPhyExceptionCase(UINT8 port, HDMI20_HAL_PHY_EXCEPTION_CASE_T phyCase, int isReverse)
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
			HDMI20_PHY("Notice %d : Execute Phy Exception Case[0x%08x]\n", port, phyCase);	
		}

		switch(phyCase)
		{
			case HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_HIGH:
				{
					if(isReverse){
						if(gHDMI20RxHandler[port].phyInitiatedMode){
							tcsAddVal = gHDMI20RxDevControler[HDMI20__PHY_6G_TCS_ADD_VAL].value;
						}
						else{
							tcsAddVal = gHDMI20RxDevControler[HDMI20__PHY_3G_TCS_ADD_VAL].value;
						}

						HDMI20_PHY_M19A0_Rx_SetTCSAddVal(port, tcsAddVal);

						gHDMI20RxHandler[port].phyExceptionState &= (~HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_HIGH);
					}
					else{
						HDMI20_PHY_M19A0_Rx_SetTCSAddVal(port, gHDMI20RxDevControler[HDMI20__PHY_MIN_HIGH_TCSVAL].value);
						gHDMI20RxHandler[port].phyExceptionState |= HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_HIGH;
					}
				}
				break;
			case HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_ALLZERO:
				{
					if(isReverse){
						tcsAddVal = gHDMI20RxDevControler[HDMI20__PHY_3G_TCS_ADD_VAL].value;
						HDMI20_PHY_M19A0_Rx_SetTCSAddVal(port, tcsAddVal);

						gHDMI20RxHandler[port].phyExceptionState &= (~HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_ALLZERO);
					}
					else{
						HDMI20_PHY_M19A0_Rx_SetTCSAddVal(port, gHDMI20RxDevControler[HDMI20__PHY_TCS_ALLMIN_ADDVAL].value);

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

						HDMI20_PHY_M19A0_Rx_SetTCSAddVal(port, tcsAddVal);
						gHDMI20RxHandler[port].phyExceptionState &= (~HDMI20_HAL_PHY_EXCEPTION_TCS_6G_MIN_LOW);
					}
					else{
						HDMI20_PHY_M19A0_Rx_SetTCSAddVal(port, gHDMI20RxDevControler[HDMI20__PHY_TCS_6G_ALLMIN_ADDVAL].value);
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


static void __HDMI20_PHY_M19A0_CheckPhyExceptionCase(UINT8 port, int resetClear)
{
	/* This function should only be called once there is a TCS Done, and phy is in a good state */
	int i;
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

			/* Exception Case #2 Reverse */	
			if((gHDMI20RxHandler[port].phyExceptionState & HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_HIGH) != 0x0){
				__HDMI20_PHY_M19A0_SetPhyExceptionCase(port, HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_HIGH, 1); // Same as MINMAX Low reverse exception case
			}
			/* Exception Case #3 Reverse */	
			if((gHDMI20RxHandler[port].phyExceptionState & HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_ALLZERO) != 0x0){
				__HDMI20_PHY_M19A0_SetPhyExceptionCase(port, HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_ALLZERO, 1); // Same as MINMAX Low reverse exception case
			}

			/* Exception Case #4 Reverse */	
			if((gHDMI20RxHandler[port].phyExceptionState & HDMI20_HAL_PHY_EXCEPTION_TCS_6G_MIN_LOW) != 0x0){
				__HDMI20_PHY_M19A0_SetPhyExceptionCase(port, HDMI20_HAL_PHY_EXCEPTION_TCS_6G_MIN_LOW, 1); // Same as MINMAX Low reverse exception case
			}
		}
		else{
			/* Exception Case #2 : 2015/09/14 => IF TCS MIN >=0x8, TMDS CLock > 200Mhz TCS min add val => 0x4 */
			if((gHDMI20RxHandler[port].phyExceptionState & HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_HIGH) == 0x0) {
				for(i=0;i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){ 

					if(gHDMI20RxHandler[port].phyTCSMin[i] >= gHDMI20RxDevControler[HDMI20__PHY_TCSMIN_HIGH_THRES].value){
						isAllTCSMinOverThres+= 1;
					}

				}

				if((isAllTCSMinOverThres >= 3)\
						&&(gHDMI20RxHandler[port].phy_tmds_clk >= gHDMI20RxDevControler[HDMI20__PHY_TCSMIN_LOW_TMDS_CLK].value)){
					HDMI20_SWWA("Warning %d : ALL TCS TCS MIN>=[%d], TMDS Clk>[%d] detected\n",\
							port, gHDMI20RxDevControler[HDMI20__PHY_TCSMIN_HIGH_THRES].value, gHDMI20RxDevControler[HDMI20__PHY_TCSMIN_LOW_TMDS_CLK].value);
					/* Execute Exception case */
					__HDMI20_PHY_M19A0_SetPhyExceptionCase(port, HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_HIGH, 0);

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
					HDMI20_PHY("Warning %d : All TCS MIN is below [%d], TMDS Clk >= [%d] detected\n",\
							port, gHDMI20RxDevControler[HDMI20__PHY_TCS_ALLMIN_THRES].value, gHDMI20RxDevControler[HDMI20__PHY_TCS_ALLMIN_TMDS_THRES].value);
					/* Execute Exception case */
					__HDMI20_PHY_M19A0_SetPhyExceptionCase(port, HDMI20_HAL_PHY_EXCEPTION_TCS_MIN_ALLZERO, 0);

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
					__HDMI20_PHY_M19A0_SetPhyExceptionCase(port, HDMI20_HAL_PHY_EXCEPTION_TCS_6G_MIN_LOW, 0);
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


static int __HDMI20_PHY_M19A0_CheckSCDT(UINT8 port)
{
	int ret = RET_ERROR;
	int isSCDTDone= 0;
	int ch0, ch1, ch2;

	do{
		if(port >= HDMI20_NUM_OF_RX_PORTS){
			HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
			break;
		}

		/* Step 1. Check SCDT Done */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_7b);
		PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_7b, scdt_ch0, ch0);
		PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_7b, scdt_ch1, ch1);
		PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_7b, scdt_ch2, ch2);

		if((ch0 > 0) && (ch1 > 0) && (ch2 > 0)){
			isSCDTDone = 1;
		}
		
		if(isSCDTDone)	{ ret = RET_OK; }
		else 			{ ret = RET_ERROR; }

	} while(0);

	return ret;


}

static void __HDMI20_PHY_M19A0_SetDFE_B1LevelBaseOnTCS(UINT8 port, int isTcsDone, int isForce)
{
	int isManualEQ = 0;

	/* Port defence */
	if(port >= HDMI20_NUM_OF_RX_PORTS){
		HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
		return;
	}

	/* Check for Manual EQ */
	if ( port == 3 )     { isManualEQ = gHDMI20RxDevControler[HDMI20__PHY_P3_ENABLE_MANUAL_EQ].value; }
	else if ( port == 2) { isManualEQ = gHDMI20RxDevControler[HDMI20__PHY_P2_ENABLE_MANUAL_EQ].value; }
	else if ( port == 1) { isManualEQ = gHDMI20RxDevControler[HDMI20__PHY_P1_ENABLE_MANUAL_EQ].value; }
	else				 { isManualEQ = gHDMI20RxDevControler[HDMI20__PHY_ENABLE_MANUAL_EQ].value; }

	/* Set this global variable to keep record of DFE B level : After(non zero)/Before TCS(0) */
	if(isForce){
		if(isTcsDone) gPhyDfeBLevelStatus_M19A0[port] = 0;
		else gPhyDfeBLevelStatus_M19A0[port] = 1;
	}


	if(isTcsDone){
		if(gPhyDfeBLevelStatus_M19A0[port] > 0){
			/* Do Nothing */
		}
		else{
			gPhyDfeBLevelStatus_M19A0[port] = 1;

			// Software WA for only 3G mode
			if( isManualEQ == 0){
				if((gHDMI20RxDevControler[HDMI20__PHY_SWWA_DELTASCAN2_ADD_MANUALEQ].value > 0)&&(gHDMI20RxHandler[port].phyInitiatedMode == 0)){
					__HDMI20_PHY_M19A0_SWWA_SetDeltaScanAddVal(port, 1);
				}
			}

			HDMI20_PHY("Notice %d : PHY DFE B1 level Set to from [%d][%d][%d] to [%d][%d][%d]\n",  port, \
					gHDMI20RxDevControler[HDMI20__PHY_CH0_DFE_B1_BEFORE_TCS].value,\
					gHDMI20RxDevControler[HDMI20__PHY_CH1_DFE_B1_BEFORE_TCS].value,\
					gHDMI20RxDevControler[HDMI20__PHY_CH2_DFE_B1_BEFORE_TCS].value,\
					gHDMI20RxDevControler[HDMI20__PHY_CH0_DFE_B1_AFTER_TCS].value,\
					gHDMI20RxDevControler[HDMI20__PHY_CH1_DFE_B1_AFTER_TCS].value,\
					gHDMI20RxDevControler[HDMI20__PHY_CH2_DFE_B1_AFTER_TCS].value);

			
			/* 0x38:0xBE (I2C_DFE_LEVEL_B1_MODE = 1, I2C_DFE_LEVEL_B1 = 2) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_be);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_be, i2c_ch0_dfe_level_b1_mode, 0x1);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_be, i2c_ch0_dfe_level_b1, gHDMI20RxDevControler[HDMI20__PHY_CH0_DFE_B1_AFTER_TCS].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_be);

			/* 0x38:0xC0 (I2C_DFE_LEVEL_B1_MODE = 1, I2C_DFE_LEVEL_B1 = 2) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_c0);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_c0, i2c_ch1_dfe_level_b1_mode, 0x1);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_c0, i2c_ch1_dfe_level_b1, gHDMI20RxDevControler[HDMI20__PHY_CH1_DFE_B1_AFTER_TCS].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_c0);

			/* 0x38:0xC2 (I2C_DFE_LEVEL_B1_MODE = 1, I2C_DFE_LEVEL_B1 = 2) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_c2);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_c2, i2c_ch2_dfe_level_b1_mode, 0x1);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_c2, i2c_ch2_dfe_level_b1, gHDMI20RxDevControler[HDMI20__PHY_CH2_DFE_B1_AFTER_TCS].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_c2);
		}
	}
	else{
		if(gPhyDfeBLevelStatus_M19A0[port] > 0){

			if( isManualEQ == 0){
				if(gHDMI20RxDevControler[HDMI20__PHY_SWWA_DELTASCAN2_ADD_MANUALEQ].value > 0){
					// Software WA
					__HDMI20_PHY_M19A0_SWWA_SetDeltaScanAddVal(port, 0);
				}
			}

			gPhyDfeBLevelStatus_M19A0[port] = 0;
			HDMI20_PHY("Notice %d : PHY DFE B1 level Set to from [%d][%d][%d] to [%d][%d][%d]\n",  port, \
					gHDMI20RxDevControler[HDMI20__PHY_CH0_DFE_B1_AFTER_TCS].value,\
					gHDMI20RxDevControler[HDMI20__PHY_CH1_DFE_B1_AFTER_TCS].value,\
					gHDMI20RxDevControler[HDMI20__PHY_CH2_DFE_B1_AFTER_TCS].value,\
					gHDMI20RxDevControler[HDMI20__PHY_CH0_DFE_B1_BEFORE_TCS].value,\
					gHDMI20RxDevControler[HDMI20__PHY_CH1_DFE_B1_BEFORE_TCS].value,\
					gHDMI20RxDevControler[HDMI20__PHY_CH2_DFE_B1_BEFORE_TCS].value);

			
			/* 0x38:0xBE (I2C_DFE_LEVEL_B1_MODE = 1, I2C_DFE_LEVEL_B1 = 2) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_be);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_be, i2c_ch0_dfe_level_b1_mode, 0x1);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_be, i2c_ch0_dfe_level_b1, gHDMI20RxDevControler[HDMI20__PHY_CH0_DFE_B1_BEFORE_TCS].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_be);

			/* 0x38:0xC0 (I2C_DFE_LEVEL_B1_MODE = 1, I2C_DFE_LEVEL_B1 = 2) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_c0);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_c0, i2c_ch1_dfe_level_b1_mode, 0x1);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_c0, i2c_ch1_dfe_level_b1, gHDMI20RxDevControler[HDMI20__PHY_CH1_DFE_B1_BEFORE_TCS].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_c0);

			/* 0x38:0xC2 (I2C_DFE_LEVEL_B1_MODE = 1, I2C_DFE_LEVEL_B1 = 2) */
			PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_c2);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_c2, i2c_ch2_dfe_level_b1_mode, 0x1);
			PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_c2, i2c_ch2_dfe_level_b1, gHDMI20RxDevControler[HDMI20__PHY_CH2_DFE_B1_BEFORE_TCS].value);
			PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_c2);
		}
		else{
			/* Do Nothing*/
		}

	}

}

static void __HDMI20_PHY_M19A0_SetPhaseSW(UINT8 port)
{
	/* Port defence */
	if(port >= HDMI20_NUM_OF_RX_PORTS){
		HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
		return;
	}

	HDMI20_SWWA("Notice %d : PHY PHASE SW WA ACTIVATED for [%s] mode\n", port, gHDMI20RxHandler[port].phyInitiatedMode?"6G":"3G");
	/* TCS_EN = 0 */
	HDMI20_PHY_M19A0_Restart_TCS(port, 1, __L__);

	if(gHDMI20RxHandler[port].phyInitiatedMode){
		/* 0x5E : VAR (CS_MAN_CH0 = VAR) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_5e);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5e, eq_cs_man_ch0, gHDMI20RxDevControler[HDMI20__PHY_PHASE_SWWA_6G_VAL].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_5e);

		/* 0x5F : VAR (CS_MAN_CH1 = VAR) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_5f);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5f, eq_cs_man_ch1, gHDMI20RxDevControler[HDMI20__PHY_PHASE_SWWA_6G_VAL].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_5f);

		/* 0x60 : VAR (CS_MAN_CH2 = VAR) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_60);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_60, eq_cs_man_ch2, gHDMI20RxDevControler[HDMI20__PHY_PHASE_SWWA_6G_VAL].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_60);
	}
	else{
		/* 0x5E : 0xA (CS_MAN_CH0 = A) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_5e);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5e, eq_cs_man_ch0, gHDMI20RxDevControler[HDMI20__PHY_PHASE_SWWA_3G_VAL].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_5e);

		/* 0x5F : 0xA (CS_MAN_CH1 = A) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_5f);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5f, eq_cs_man_ch1, gHDMI20RxDevControler[HDMI20__PHY_PHASE_SWWA_3G_VAL].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_5f);

		/* 0x60 : 0xA (CS_MAN_CH2 = A) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_60);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_60, eq_cs_man_ch2, gHDMI20RxDevControler[HDMI20__PHY_PHASE_SWWA_3G_VAL].value);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_60);
	}

	/* 0xB0 : 0xXX (dfe_dig_on = A) */
	PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_b0);
	PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_b0, dfe_dig_on, gHDMI20RxDevControler[HDMI20__PHY_SET_DFE].value);
	PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_b0);

	PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_a2);
	if(gHDMI20RxHandler[port].phyInitiatedMode)	{PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_a2, dr_n2, 0x1);}
	else 		{PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_a2, dr_n2, 0x0);}
	PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_a2);

	return;
}

static void __HDMI20_PHY_M19A0_SWWA_SetDeltaScanAddVal(UINT8 port, int isSet)
{
	int tcs_result[HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY] = {0,};
	int i;

	/* Port defence */
	if(port >= HDMI20_NUM_OF_RX_PORTS){
		HDMI20_ERROR("Error! Port exceeded max port size(%d)]n", port);
		return;
	}

	/* Would not proceed if Delta Scan mode 2 is Off */
	if(gHDMI20RxDevControler[HDMI20__PHY_DELTA_MODE2].value == 0){
		return;
	}

	HDMI20_PHY("Notice %d : SW WA for DeltaScan2 Overflow [%s]\n", port, isSet?"Activated":"DeActivated");

	if(isSet){
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_69); PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_69, cs_ch0, tcs_result[0]);
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_6a); PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_6a, cs_ch1, tcs_result[1]);
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_6b); PHY_REG_B1_M19A0_Rd01(port, hdmi_phy_addr_6b, cs_ch2, tcs_result[2]);

		HDMI20_PHY("DBG %d : DeltaScan2 result[0x%02x] [0x%02x] [0x%02x]\n", port, tcs_result[0],tcs_result[1],tcs_result[2]);

		for(i=0; i<HDMI20_AMOUNT_OF_TMDS_CHANNEL_IN_ONE_PHY; i++){
			if( tcs_result[i] + gHDMI20RxDevControler[HDMI20__PHY_SWWA_DELTASCAN2_ADD_MANUALEQ].value >= 0x1F) tcs_result[i] = 0x1F;
			else tcs_result[i] = tcs_result[i] +  gHDMI20RxDevControler[HDMI20__PHY_SWWA_DELTASCAN2_ADD_MANUALEQ].value;
		}
		HDMI20_PHY("DBG %d : post TCS Result [0x%02x] [0x%02x] [0x%02x]\n", port, tcs_result[0],tcs_result[1],tcs_result[2]);

		/* 0x5E : 0x04 (CS_MAN_CH0 = 4) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_5e);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5e, eq_cs_man_ch0, tcs_result[0]);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_5e);

		/* 0x5F : 0x04 (CS_MAN_CH1 = 4) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_5f);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_5f, eq_cs_man_ch1, tcs_result[1]);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_5f);

		/* 0x60 : 0x04 (CS_MAN_CH2 = 4) */
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_60);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_60, eq_cs_man_ch2, tcs_result[2]);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_60);

		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_61);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_61, tcs_mode_sel, 2);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_61);
	}
	else{
		PHY_REG_B1_M19A0_RdFL(port, hdmi_phy_addr_61);
		PHY_REG_B1_M19A0_Wr01(port, hdmi_phy_addr_61, tcs_mode_sel, 0);
		PHY_REG_B1_M19A0_WrFL(port, hdmi_phy_addr_61);
	}
}
