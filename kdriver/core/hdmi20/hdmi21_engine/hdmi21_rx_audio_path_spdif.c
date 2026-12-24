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
 *  @author		taejun.lee
 *  @version	1.0
 *  @date		2019-04-15
 *  @note		Additional information.
 */

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/io.h>

#include "base/os_util.h"

#include "hdmi21_rx_audio_path_spdif.h"
#include "hdmi21_hal_driver.h"
#include "hdmi21_rx_audio.h"
#include "../hdmi20_drv.h"
#include "hdmi_kapi.h"

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/
//#define SPDIF_IRQ_ENABLE 1
/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/
extern HDMI21_HAL_RX_DEVICE_DATA gHDMI21RxHandler[HDMI21_NUM_OF_MAX_PORTS];
extern volatile HDMI20_DEV_CONTROL_T	gHDMI21RxDevAudioControler[HDMI21__DEV_AUDIO_CONTROL_LIST_MAXNUM];

/* Number of Max operable ports */
extern int		g_hdmi20_number_of_ports;

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/
int g_HDMI21_AudIrq = 0;
/*----------------------------------------------------------------------------------------
	Function Prototypes Declarations
----------------------------------------------------------------------------------------*/
static int __HDMI21_Rx_Audio_Path_irq_UpdateClear (void);
/*----------------------------------------------------------------------------------------
	Variables
----------------------------------------------------------------------------------------*/
/* define HDMI AUDIO register */
static volatile HDMI21_RX_AUD_REG_T *g_pRealHDMI21AudioReg = NULL;
static HDMI21_RX_AUD_REG_T *g_pTempHDMI21AudioReg = NULL;
/*========================================================================================
	Implementation Group
========================================================================================*/
int HDMI21_Rx_Audio_RequestIrq(void)
{
	int ret = RET_ERROR;

	if(gHDMI21RxDevAudioControler[HDMI21__AUDIO_IRQ_DISABLE_SPDIF].value == 0x0){
		
		if ( lx_chip_rev( ) >= LX_CHIP_REV( E60, A0) ){
			ret = request_irq(HDMI21_RX_E60_IRQ_AUDIO, (irq_handler_t)HDMI21_Rx_Audio_IRQ_Handler, 0, "HDMI20_AUDIO",&g_HDMI21_AudIrq);
		} 
		else if ( lx_chip_rev( ) >= LX_CHIP_REV( O20, A0) ){
			ret = request_irq(HDMI21_RX_O20_IRQ_AUDIO, (irq_handler_t)HDMI21_Rx_Audio_IRQ_Handler, 0, "HDMI20_AUDIO",&g_HDMI21_AudIrq);
		} 

		if(gHDMI21RxDevAudioControler[HDMI21__AUDIO_CSD_IRQ_DBG].value != 0x0)HDMI20_INFO("request Audio interrupt!!(%d)\n", ret);
	}
	return ret;
}

int HDMI21_Rx_Audio_FreeIrq(void)
{
	if(gHDMI21RxDevAudioControler[HDMI21__AUDIO_IRQ_DISABLE_SPDIF].value == 0x0){
		if ( lx_chip_rev( ) >= LX_CHIP_REV( E60, A0) ){
			free_irq(HDMI21_RX_E60_IRQ_AUDIO, &g_HDMI21_AudIrq);
		}
		else if ( lx_chip_rev( ) >= LX_CHIP_REV( O20, A0) ){
			free_irq(HDMI21_RX_O20_IRQ_AUDIO, &g_HDMI21_AudIrq);
		}
	}
	return RET_OK;
}

irqreturn_t HDMI21_Rx_Audio_IRQ_Handler(int irq, void *dev_id, struct pt_regs *regs)
{
	if(gHDMI21RxDevAudioControler[HDMI21__AUDIO_IRQ_DISABLE_SPDIF].value == 0x0){
		UINT8 i;
		LX_HDMI_AUDIO_INFO_T	data;
		volatile HDMI21_HAL_RX_DEVICE_DATA *_p;

		if ( dev_id == NULL){
			HDMI20_INTR("ISR : NULL parmeter\n" );
			return -1;
		}

		/* Check IRQ */
		HDMI21_Rx_Audio_Path_Irq_Check();

		/* Disable IRQ */
		HDMI21_Rx_Audio_Path_Irq_Disable();

		/* Clear IRQ */
		HDMI21_Rx_Audio_Path_Irq_Clear();

		if(gHDMI21RxDevAudioControler[HDMI21__AUDIO_LINE_DBG].value != 0x700){
			for(i=0;i<g_hdmi20_number_of_ports;i++){
				if(gHDMI21RxHandler[i].isAudioTypeChangeIrq == 1){
					if((HDMI21_HAL_Rx_Get_IsLocalMuteOn(i) > 0) ||	(gHDMI21RxHandler[i].audio_change == 1) || (gHDMI21RxHandler[i].isMute == 1)\
						|| (gHDMI21RxHandler[i].audioStandByCnt < gHDMI21RxDevAudioControler[HDMI21__AUDIO_STANDBY_TIME].value)\
						|| (gHDMI21RxHandler[i].audioStableCnt < gHDMI21RxDevAudioControler[HDMI21__AUDIO_STABLE_TIME].value)){
						//|| (gHDMI21RxHandler[i].audioFifoErrMuteCnt < gHDMI21RxDevAudioControler[HDMI21__AUDIO_FIFO_ERR_MUTE_TIME].value)){
						HDMI21_HAL_Rx_Get_AudioType(i, &data.audioType);
						if(gHDMI21RxDevAudioControler[HDMI21__AUDIO_CSD_IRQ_DBG].value != 0x0)HDMI20_INFO("Ignore Audio interrupt!! port:%d, AChange:%d, isMute:%d, Mutecnt:%d, I2Scnt:%d, Noaudio:%d \n", i, gHDMI21RxHandler[i].audio_change, gHDMI21RxHandler[i].isMute, gHDMI21RxHandler[i].audioStandByCnt, gHDMI21RxHandler[i].audioFifoErrMuteCnt, gHDMI21RxHandler[i].audioStableCnt);
					} else {
						HDMI21_HAL_Rx_Get_AudioType(i, &data.audioType);
						if(data.audioType != gHDMI21RxHandler[i].audioInfo.audioType){
							gHDMI21RxHandler[i].audioStableCnt = 0;
							gHDMI21RxHandler[i].audioChMapStandByCnt = 0;
							HDMI21_HAL_Rx_Set_AudioMuteControl(i, HDMI21_AUDIO_MUTE, __L__);
							gHDMI21RxHandler[i].isAudioMute = HDMI21_AUDIO_MUTE;
							/* [Get]Handler */
							_p = (HDMI21_HAL_RX_DEVICE_DATA *)&gHDMI21RxHandler[i];
							if(_p->audio_state == HDMI21__AUDIO_STATE__5__ENABLE__CHANGE_IRQ\
							|| _p->audio_state == HDMI21__AUDIO_STATE__0__DEFAULT)
							{
								HDMI21_HAL_Rx_Set_AudioEnable(i, 0);
								if(gHDMI21RxDevAudioControler[HDMI21__AUDIO_STATE].value != 0)HDMI20_INFO("Audio[%d] state %d->%d(type change)!!!kkkkkk\n", i, HDMI21__AUDIO_STATE__5__ENABLE__CHANGE_IRQ, HDMI21__AUDIO_STATE__1__DISABLE__WAIT_AUDIF_RCV);
							}
							if(gHDMI21RxDevAudioControler[HDMI21__AUDIO_CSD_IRQ_DBG].value != 0x0)HDMI20_INFO("Audio interrup - Mute enable!!(audio type : %d -> %d)\n", data.audioType, gHDMI21RxHandler[i].audioInfo.audioType);
						}else{
							if(gHDMI21RxDevAudioControler[HDMI21__AUDIO_CSD_IRQ_DBG].value != 0x0)HDMI20_INFO("ignore Audio interrup - audio type no change!\n");
						}
					}
					gHDMI21RxHandler[i].isAudioTypeChangeIrq = 0;
				}
			}
		}

		/* Enable IRQ */
		HDMI21_Rx_Audio_Path_Irq_Enable();
	}
	return IRQ_HANDLED;
}


int HDMI21_Rx_Audio_Path_Init(void){	
	if (NULL == g_pRealHDMI21AudioReg) {
		if ( lx_chip_rev( ) >= LX_CHIP_REV( E60, A0) ){
			g_pRealHDMI21AudioReg = (volatile HDMI21_RX_AUD_REG_T *)ioremap(HDMI21_RX_E60_AUDIO_REG_ADDRESS, HDMI21_RX_E60_AUDIO_REG_SIZE);
		}
		else if ( lx_chip_rev( ) >= LX_CHIP_REV( O20, A0) ){
			g_pRealHDMI21AudioReg = (volatile HDMI21_RX_AUD_REG_T *)ioremap(HDMI21_RX_O20_AUDIO_REG_ADDRESS, HDMI21_RX_O20_AUDIO_REG_SIZE);
		}
	}
	if(g_pRealHDMI21AudioReg == NULL)
	{
		HDMI20_ERROR("ERROR : can't allocate g_pRealHDMI21AudioReg for register\n");
		return -EIO;
	}

	if (NULL == g_pTempHDMI21AudioReg) {
		g_pTempHDMI21AudioReg = (HDMI21_RX_AUD_REG_T *)kmalloc(sizeof(HDMI21_RX_AUD_REG_T), GFP_KERNEL);
	}
	if(g_pTempHDMI21AudioReg == NULL)
	{
		HDMI20_ERROR("ERROR : can't allocate g_pTempHDMI21AudioReg for register\n");
		return -EIO;
	}

	return RET_OK;
}

int HDMI21_Rx_Audio_Path_Irq_Check(void){
	UINT32 port, update_mask, csd_update, pc_update;

	if (NULL == g_pRealHDMI21AudioReg) {
		return RET_ERROR;
	}

	HDMI21Aud_RdFL(AUD_INTHW_MASK0);
	HDMI21Aud_RdFL(AUD_INTHW_ID0);
	HDMI21Aud_RdFL(AUD_INTHW_MASK1);
	HDMI21Aud_RdFL(AUD_INTHW_ID1);

	HDMI21Aud_RdFL(AUD_INTHW_MASK0);
	HDMI21Aud_Rd01(AUD_INTHW_MASK0, hmr0spdif0csd_update_mask, update_mask);
	if (update_mask == 0) {
		HDMI21Aud_RdFL(AUD_INTHW_ID0);
		HDMI21Aud_Rd01(AUD_INTHW_ID0, hmr0spdif0csd_update, csd_update);
		HDMI21Aud_Rd01(AUD_INTHW_ID0, hmr0spdif0pc_update, pc_update);
		if(csd_update|pc_update){
			port = 0;
			gHDMI21RxHandler[port].isAudioTypeChangeIrq = 1;
			if(gHDMI21RxDevAudioControler[HDMI21__AUDIO_CSD_IRQ_DBG].value != 0x0)HDMI20_INFO("Audio info change! port:%d csd:%d, pc:%d\n", port, csd_update, pc_update);
		}
	}

	HDMI21Aud_RdFL(AUD_INTHW_MASK0);
	HDMI21Aud_Rd01(AUD_INTHW_MASK0, hmr1spdif0csd_update_mask, update_mask);
	if (update_mask == 0) {
		HDMI21Aud_RdFL(AUD_INTHW_ID0);
		HDMI21Aud_Rd01(AUD_INTHW_ID0, hmr1spdif0csd_update, csd_update);
		HDMI21Aud_Rd01(AUD_INTHW_ID0, hmr1spdif0pc_update, pc_update);;
		if(csd_update|pc_update){
			port = 1;
			gHDMI21RxHandler[port].isAudioTypeChangeIrq = 1;
			if(gHDMI21RxDevAudioControler[HDMI21__AUDIO_CSD_IRQ_DBG].value != 0x0)HDMI20_INFO("Audio info change! port:%d csd:%d, pc:%d\n", port, csd_update, pc_update);
		}
	}

	HDMI21Aud_RdFL(AUD_INTHW_MASK0);
	HDMI21Aud_Rd01(AUD_INTHW_MASK0, hmr2spdif0csd_update_mask, update_mask);
	if (update_mask == 0) {
		HDMI21Aud_RdFL(AUD_INTHW_ID0);
		HDMI21Aud_Rd01(AUD_INTHW_ID0, hmr2spdif0csd_update, csd_update);
		HDMI21Aud_Rd01(AUD_INTHW_ID0, hmr2spdif0pc_update, pc_update);
		if(csd_update|pc_update){
			port = 2;
			gHDMI21RxHandler[port].isAudioTypeChangeIrq = 1;
			if(gHDMI21RxDevAudioControler[HDMI21__AUDIO_CSD_IRQ_DBG].value != 0x0)HDMI20_INFO("Audio info change! port:%d csd:%d, pc:%d\n", port, csd_update, pc_update);
		}
	}

	HDMI21Aud_RdFL(AUD_INTHW_MASK1);
	HDMI21Aud_Rd01(AUD_INTHW_MASK1, hmr3spdif0csd_update_mask, update_mask);
	if (update_mask == 0) {
		HDMI21Aud_RdFL(AUD_INTHW_ID1);
		HDMI21Aud_Rd01(AUD_INTHW_ID1, hmr3spdif0csd_update, csd_update);
		HDMI21Aud_Rd01(AUD_INTHW_ID1, hmr3spdif0pc_update, pc_update);
		if(csd_update|pc_update){
			port = 3;
			gHDMI21RxHandler[port].isAudioTypeChangeIrq = 1;
			if(gHDMI21RxDevAudioControler[HDMI21__AUDIO_CSD_IRQ_DBG].value != 0x0)HDMI20_INFO("Audio info change! port:%d csd:%d, pc:%d\n", port, csd_update, pc_update);
		}
	}

	if ( lx_chip_rev( ) < LX_CHIP_REV( E60, A0) ){
		HDMI21Aud_RdFL(AUD_INTHW_MASK1);
		HDMI21Aud_Rd01(AUD_INTHW_MASK1, hmr4spdif0csd_update_mask, update_mask);
		if (update_mask == 0) {
			HDMI21Aud_RdFL(AUD_INTHW_ID1);
			HDMI21Aud_Rd01(AUD_INTHW_ID1, hmr4spdif0csd_update, csd_update);
			HDMI21Aud_Rd01(AUD_INTHW_ID1, hmr4spdif0pc_update, pc_update);
			if(csd_update|pc_update){
				port = 4;
				gHDMI21RxHandler[port].isAudioTypeChangeIrq = 1;
				if(gHDMI21RxDevAudioControler[HDMI21__AUDIO_CSD_IRQ_DBG].value != 0x0)HDMI20_INFO("Audio info change! port:%d csd:%d, pc:%d\n", port, csd_update, pc_update);
			}
		}
	}

	__HDMI21_Rx_Audio_Path_irq_UpdateClear();
	return RET_OK;

}

static int __HDMI21_Rx_Audio_Path_irq_UpdateClear (void){
	if (NULL == g_pRealHDMI21AudioReg) {
		return RET_ERROR;
	}

	HDMI21Aud_RdFL(AUD_INTHW_ID0);
	HDMI21Aud_Wr(AUD_INTHW_ID0, 0x0);
	HDMI21Aud_WrFL(AUD_INTHW_ID0);

	HDMI21Aud_RdFL(AUD_INTHW_ID1);
	HDMI21Aud_Wr(AUD_INTHW_ID1, 0x0);
	HDMI21Aud_WrFL(AUD_INTHW_ID1);
	return RET_OK;
}

int HDMI21_Rx_Audio_Path_Irq_Disable(void){
	int ret = RET_OK;

	if (NULL == g_pRealHDMI21AudioReg) {
		return RET_ERROR;
	}

	HDMI21Aud_RdFL(AUD_INTHW_EN);
	HDMI21Aud_Wr01(AUD_INTHW_EN, aud_inthw_en, 0x0);
	HDMI21Aud_WrFL(AUD_INTHW_EN);

	return ret;
}

int HDMI21_Rx_Audio_Path_Irq_Enable(void){
	int ret = RET_OK;

	if (NULL == g_pRealHDMI21AudioReg) {
		return RET_ERROR;
	}

	HDMI21Aud_RdFL(AUD_INTHW_EN);
	HDMI21Aud_Wr01(AUD_INTHW_EN, aud_inthw_en, 0x1);
	HDMI21Aud_WrFL(AUD_INTHW_EN);

	return ret;
}

int HDMI21_Rx_Audio_Path_Irq_Clear(void){
	int ret = RET_OK;

	if (NULL == g_pRealHDMI21AudioReg) {
		return RET_ERROR;
	}

	HDMI21Aud_RdFL(AUD_INTHW_CLR);
	HDMI21Aud_Wr01(AUD_INTHW_CLR, aud_inthw_clr, 0x1);
	HDMI21Aud_WrFL(AUD_INTHW_CLR);

	HDMI21Aud_RdFL(AUD_INTHW_CLR);
	HDMI21Aud_Wr01(AUD_INTHW_CLR, aud_inthw_clr, 0x0);
	HDMI21Aud_WrFL(AUD_INTHW_CLR);

	return ret;
}

int HDMI21_Rx_Audio_Path_SetInthw(UINT8 port){
	int ret = RET_OK;
	UINT32 resetout;

	if (NULL == g_pRealHDMI21AudioReg) {
		return RET_ERROR;
	}

	HDMI21Aud_RdFL(AUD_SWRESET);
	HDMI21Aud_Rd01(AUD_SWRESET, apbresetout, resetout);

	if (resetout == 0){
		HDMI20_ERROR("HDMI Audio register is not ready!\n");
		gHDMI21RxHandler[port].isAudioRegReady = 0;
		return ret;
	}else{
		gHDMI21RxHandler[port].isAudioRegReady = 1;
		HDMI21Aud_RdFL(AUD_INTHW_EN);
		HDMI21Aud_Wr01(AUD_INTHW_EN, aud_inthw_en, 0x1);
		HDMI21Aud_WrFL(AUD_INTHW_EN);

		HDMI21Aud_RdFL(AUD_INTHW_MASK0);
		//HDMI21Aud_Wr01(AUD_INTHW_MASK0, reserved, 0xFFFFF);
		HDMI21Aud_WrFL(AUD_INTHW_MASK0);
		HDMI21Aud_RdFL(AUD_INTHW_MASK1);
		HDMI21Aud_Wr01(AUD_INTHW_MASK1, reserved, 0x3);
		HDMI21Aud_WrFL(AUD_INTHW_MASK1);



		if((port >= 0) && (port <= 2)) {
			HDMI21Aud_RdFL(AUD_INTHW_MASK0);

			if (port == 0) {
				HDMI21Aud_Wr02(AUD_INTHW_MASK0, hmr0spdif0csd_update_mask, 0, hmr0spdif0pc_update_mask, 0);
			}else if (port == 1) {
				HDMI21Aud_Wr02(AUD_INTHW_MASK0, hmr1spdif0csd_update_mask, 0, hmr1spdif0pc_update_mask, 0);
			}else /* (port == 2)*/ {
				HDMI21Aud_Wr02(AUD_INTHW_MASK0, hmr2spdif0csd_update_mask, 0, hmr2spdif0pc_update_mask, 0);
			}
			HDMI21Aud_WrFL(AUD_INTHW_MASK0);
		}
		else if((port >= 3) && (port <= 4)) {
			HDMI21Aud_RdFL(AUD_INTHW_MASK1);

			if(port == 3) {
				HDMI21Aud_Wr02(AUD_INTHW_MASK1, hmr3spdif0csd_update_mask, 0, hmr3spdif0pc_update_mask, 0);
			}else if ( lx_chip_rev( ) < LX_CHIP_REV( E60, A0) )/*(port == 4)*/ {
				HDMI21Aud_Wr02(AUD_INTHW_MASK1, hmr4spdif0csd_update_mask, 0, hmr4spdif0pc_update_mask, 0);
			}
			HDMI21Aud_WrFL(AUD_INTHW_MASK1);
		}
		else {
			ret = RET_ERROR;
		}
	}

	return ret;
}

int HDMI21_Rx_Audio_Path_InthwUnmask(UINT8 port){
	int ret = RET_OK;

	if (NULL == g_pRealHDMI21AudioReg) {
		return RET_ERROR;
	}

	HDMI21Aud_RdFL(AUD_INTHW_MASK0);
	//HDMI21Aud_Wr01(AUD_INTHW_MASK0, reserved, 0xFFFFF);
	HDMI21Aud_WrFL(AUD_INTHW_MASK0);

	HDMI21Aud_RdFL(AUD_INTHW_MASK1);
	HDMI21Aud_Wr01(AUD_INTHW_MASK1, reserved, 0x3);
	HDMI21Aud_WrFL(AUD_INTHW_MASK1);

	HDMI21Aud_RdFL(AUD_INTHW_MASK0);
	if (port == 0) {
		HDMI21Aud_Wr02(AUD_INTHW_MASK0, hmr0spdif0csd_update_mask, 1, hmr0spdif0pc_update_mask, 1);
	}else if (port == 1) {
		HDMI21Aud_Wr02(AUD_INTHW_MASK0, hmr1spdif0csd_update_mask, 1, hmr1spdif0pc_update_mask, 1);
	}else if(port == 2) {
		HDMI21Aud_Wr02(AUD_INTHW_MASK0, hmr2spdif0csd_update_mask, 1, hmr2spdif0pc_update_mask, 1);
	}else {
		HDMI20_ERROR("port number is wrong\n");
		return RET_ERROR;
	}
	HDMI21Aud_WrFL(AUD_INTHW_MASK0);

	HDMI21Aud_RdFL(AUD_INTHW_MASK1);
	if(port == 3) {
		HDMI21Aud_Wr02(AUD_INTHW_MASK1, hmr3spdif0csd_update_mask, 1, hmr3spdif0pc_update_mask, 1);
	}else if(port == 4 && ( lx_chip_rev( ) < LX_CHIP_REV( E60, A0))) {
		HDMI21Aud_Wr02(AUD_INTHW_MASK1, hmr4spdif0csd_update_mask, 1, hmr4spdif0pc_update_mask, 1);
	}else {
		HDMI20_ERROR("port number is wrong\n");
		return RET_ERROR;
	}
	HDMI21Aud_WrFL(AUD_INTHW_MASK1);

	return ret;
}

int HDMI21_Rx_Audio_Path_GetSPDIFInfo(UINT8 port, HDMI21_AUDIO_REG_DATA *pHDMI21AudioRegData){
	int ret = RET_OK;
	UINT32 byte0, byte1, pc;

	if (NULL == g_pRealHDMI21AudioReg) {
		return RET_ERROR;
	} else {
		if(port == 0) {
			HDMI21Aud_RdFL(AUD_HMR0_CSD0_0);
			HDMI21Aud_Rd01(AUD_HMR0_CSD0_0, HDMI0_CSD0_0, byte0);
			HDMI21Aud_RdFL(AUD_HMR0_CSD1_0);
			HDMI21Aud_Rd01(AUD_HMR0_CSD1_0, HDMI0_CSD1_0, byte1);
			HDMI21Aud_RdFL(AUD_HMR0_PCPD_0);
			HDMI21Aud_Rd01(AUD_HMR0_PCPD_0, HMR0pc_0, pc);
		}else if(port == 1) {
			HDMI21Aud_RdFL(AUD_HMR1_CSD0_0);
			HDMI21Aud_Rd01(AUD_HMR1_CSD0_0, HDMI1_CSD0_0, byte0);
			HDMI21Aud_RdFL(AUD_HMR1_CSD1_0);
			HDMI21Aud_Rd01(AUD_HMR1_CSD1_0, HDMI1_CSD1_0, byte1);
			HDMI21Aud_RdFL(AUD_HMR1_PCPD_0);
			HDMI21Aud_Rd01(AUD_HMR1_PCPD_0, HMR1pc_0, pc);
		}else if(port == 2) {
			HDMI21Aud_RdFL(AUD_HMR2_CSD0_0);
			HDMI21Aud_Rd01(AUD_HMR2_CSD0_0, HDMI2_CSD0_0, byte0);
			HDMI21Aud_RdFL(AUD_HMR2_CSD1_0);
			HDMI21Aud_Rd01(AUD_HMR2_CSD1_0, HDMI2_CSD1_0, byte1);
			HDMI21Aud_RdFL(AUD_HMR2_PCPD_0);
			HDMI21Aud_Rd01(AUD_HMR2_PCPD_0, HMR2pc_0, pc);
		}else if(port == 3) {
			HDMI21Aud_RdFL(AUD_HMR3_CSD0_0);
			HDMI21Aud_Rd01(AUD_HMR3_CSD0_0, HDMI3_CSD0_0, byte0);
			HDMI21Aud_RdFL(AUD_HMR3_CSD1_0);
			HDMI21Aud_Rd01(AUD_HMR3_CSD1_0, HDMI3_CSD1_0, byte1);
			HDMI21Aud_RdFL(AUD_HMR3_PCPD_0);
			HDMI21Aud_Rd01(AUD_HMR3_PCPD_0, HMR3pc_0, pc);
		}else if(port == 4 && ( lx_chip_rev( ) < LX_CHIP_REV( E60, A0))) {
			HDMI21Aud_RdFL(AUD_HMR4_CSD0_0);
			HDMI21Aud_Rd01(AUD_HMR4_CSD0_0, HDMI4_CSD0_0, byte0);
			HDMI21Aud_RdFL(AUD_HMR4_CSD1_0);
			HDMI21Aud_Rd01(AUD_HMR4_CSD1_0, HDMI4_CSD1_0, byte1);
			HDMI21Aud_RdFL(AUD_HMR4_PCPD_0);
			HDMI21Aud_Rd01(AUD_HMR4_PCPD_0, HMR4pc_0, pc);
		}else {
			HDMI20_ERROR("port number is wrong\n");
			return RET_ERROR;
		}

		pHDMI21AudioRegData->byte0 = byte0 & 0xF;
		pHDMI21AudioRegData->byte1 = byte1 & 0xF;
		pHDMI21AudioRegData->pcpd = pc & 0xFFFF;
	}

	return ret;
}

int HDMI21_Rx_Audio_Path_SetMute(UINT8 port){

	if (NULL == g_pRealHDMI21AudioReg) {
		return RET_ERROR;
	}

	if (port == 0) {
		HDMI21Aud_RdFL(AUD_HMR0_MUTE);
		HDMI21Aud_Wr01(AUD_HMR0_MUTE, HMR0mute, 0x1);
		HDMI21Aud_WrFL(AUD_HMR0_MUTE);
	}else if (port == 1) {
		HDMI21Aud_RdFL(AUD_HMR1_MUTE);
		HDMI21Aud_Wr01(AUD_HMR1_MUTE, HMR1mute, 0x1);
		HDMI21Aud_WrFL(AUD_HMR1_MUTE);
	}else if(port == 2) {
		HDMI21Aud_RdFL(AUD_HMR2_MUTE);
		HDMI21Aud_Wr01(AUD_HMR2_MUTE, HMR2mute, 0x1);
		HDMI21Aud_WrFL(AUD_HMR2_MUTE);
	}else if(port == 3) {
		HDMI21Aud_RdFL(AUD_HMR3_MUTE);
		HDMI21Aud_Wr01(AUD_HMR3_MUTE, HMR3mute, 0x1);
		HDMI21Aud_WrFL(AUD_HMR3_MUTE);
	}else if(port == 4 && ( lx_chip_rev( ) < LX_CHIP_REV( E60, A0))) {
		HDMI21Aud_RdFL(AUD_HMR4_MUTE);
		HDMI21Aud_Wr01(AUD_HMR4_MUTE, HMR4mute, 0x1);
		HDMI21Aud_WrFL(AUD_HMR4_MUTE);
	}else {
		HDMI20_ERROR("port number is wrong\n");
		return RET_ERROR;
	}

	return RET_OK;
}
int HDMI21_Rx_Audio_Path_SetUnmute(UINT8 port){
	if (NULL == g_pRealHDMI21AudioReg) {
		return RET_ERROR;
	}

	if (port == 0) {
		HDMI21Aud_RdFL(AUD_HMR0_MUTE);
		HDMI21Aud_Wr01(AUD_HMR0_MUTE, HMR0mute, 0x0);
		HDMI21Aud_WrFL(AUD_HMR0_MUTE);
	}else if (port == 1) {
		HDMI21Aud_RdFL(AUD_HMR1_MUTE);
		HDMI21Aud_Wr01(AUD_HMR1_MUTE, HMR1mute, 0x0);
		HDMI21Aud_WrFL(AUD_HMR1_MUTE);
	}else if(port == 2) {
		HDMI21Aud_RdFL(AUD_HMR2_MUTE);
		HDMI21Aud_Wr01(AUD_HMR2_MUTE, HMR2mute, 0x0);
		HDMI21Aud_WrFL(AUD_HMR2_MUTE);
	}else if(port == 3) {
		HDMI21Aud_RdFL(AUD_HMR3_MUTE);
		HDMI21Aud_Wr01(AUD_HMR3_MUTE, HMR3mute, 0x0);
		HDMI21Aud_WrFL(AUD_HMR3_MUTE);
	}else if(port == 4 && ( lx_chip_rev( ) < LX_CHIP_REV( E60, A0))) {
		HDMI21Aud_RdFL(AUD_HMR4_MUTE);
		HDMI21Aud_Wr01(AUD_HMR4_MUTE, HMR4mute, 0x0);
		HDMI21Aud_WrFL(AUD_HMR4_MUTE);
	}else {
		HDMI20_ERROR("port number is wrong\n");
		return RET_ERROR;
	}

	return RET_OK;
}


