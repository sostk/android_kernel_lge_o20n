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
 * adec functions through IMC.
 * Communicate adec firmware through IMC instead registers.
 *
 * author     wonchang.shin (wonchang.shinu@lge.com)
 * version    1.0
 * date       2010.06.19
 *
 * @addtogroup lg1152_adec
 * @{
 */

#ifndef _ADEC_IMC_FUNC_H_
#define _ADEC_IMC_FUNC_H_

#include "imc/adec_imc.h"
#include "imc/adec_imc_cmd.h"
#include "imc/cmd/module_cmd_adc.h"
#include "imc/cmd/module_cmd_connection.h"
#include "imc/cmd/module_cmd_debug.h"
#include "imc/cmd/module_cmd_ddc.h"
#include "imc/cmd/module_cmd_ddt.h"
#include "imc/cmd/module_cmd_wma.h"
#include "imc/cmd/module_cmd_aacenc.h"
#include "imc/cmd/module_cmd_ac3enc.h"
#include "imc/cmd/module_cmd_hdmi.h"
#include "imc/cmd/module_cmd_lipsync.h"
#include "imc/cmd/module_cmd_mixer.h"
#include "imc/cmd/module_cmd_outctrl.h"
#include "imc/cmd/module_cmd_se.h"
#include "imc/cmd/module_cmd_sif.h"
#include "imc/cmd/module_cmd_spdifout.h"
#include "imc/cmd/module_cmd_pcmcvt.h"
#include "imc/cmd/module_cmd_tp.h"
#include "imc/cmd/module_cmd_esoutctrl.h"
#include "imc/cmd/module_cmd_flac.h"
#include "imc/cmd/module_cmd_pcmdec.h"
#include "imc/cmd/module_cmd_dtoctrl.h"
#include "imc/cmd/module_cmd_ctrlsrc.h"
#include "imc/cmd/module_cmd_pcmout.h"
#include "imc/cmd/module_cmd_bypass.h"
#include "imc/cmd/module_cmd_rts.h"
#include "imc/cmd/module_cmd_sola.h"
#include "imc/cmd/module_cmd_inputctrl.h"
#include "imc/cmd/module_cmd_i2s.h"
#include "imc/cmd/module_cmd_reform.h"
#include "imc/cmd/module_cmd_mp3.h"
#include "imc/cmd/module_cmd_opus.h"
#include "imc/cmd/module_cmd_aad.h"
#include "imc/cmd/module_cmd_arcout.h"
#include "imc/cmd/module_cmd_dapv2.h"
#include "imc/cmd/module_cmd_msmixer.h"
#include "imc/cmd/module_cmd_ddpenc.h"
#include "imc/cmd/module_cmd_mssrc.h"
#include "imc/cmd/module_cmd_pcmren.h"
#include "imc/cmd/module_cmd_msmixer.h"
#include "imc/cmd/module_cmd_mpegh.h"
#include "imc/cmd/module_cmd_ac4.h"
#include "imc/cmd/module_cmd_gain.h"
#include "imc/cmd/module_cmd_aaceld.h"
#include "imc/cmd/module_cmd_matenc.h"
#include "imc/cmd/module_cmd_aisound.h"

#include "imc/evt/module_evt_dec.h"
#include "imc/evt/module_evt_spdifout.h"
#include "imc/evt/module_evt_lipsync.h"
#include "imc/evt/module_evt_tp.h"
#include "imc/evt/module_evt_dtoctrl.h"
#include "imc/evt/module_evt_pcmcvt.h"
#include "imc/evt/module_evt_mixer.h"
#include "imc/evt/module_evt_sif.h"
#include "imc/evt/module_evt_se.h"
#include "imc/evt/module_evt_inputctrl.h"
#include "imc/evt/module_evt_pcmout.h"
#include "imc/evt/module_evt_outctrl.h"
#include "imc/evt/module_evt_hdmi.h"
#include "imc/evt/module_evt_aad.h"

#include "module/adec_module.h"
#include "module/adec_module_list.h"


struct aimc;
extern struct aimc *audio_aimc;

int AUDIO_IMC_Init (void);
void AUDIO_IMC_StartIrq (void);
int AUDIO_IMC_Open(void);
void AUDIO_IMC_Close(void);

int AUDIO_IMC_SendCmdEx(int cmd, ADEC_MODULE_ID targetModule, PFN_ImcResponse cb, void *cbParam);
int AUDIO_IMC_SendCmd(int cmd, ADEC_MODULE_ID targetModule);
int AUDIO_IMC_SendCmdSync(int cmd, ADEC_MODULE_ID targetModule);
int AUDIO_IMC_SendCmdParam(int cmd, ADEC_MODULE_ID targetModule, unsigned int bodySize, void *pParam);
int AUDIO_IMC_SendCmdParamSync(int cmd, ADEC_MODULE_ID targetModule, unsigned int bodySize, void *pParam);
int AUDIO_IMC_SendCmdParamReturn (int cmd, ADEC_MODULE_ID targetModule, unsigned int bodySize, void *pParam,
    int *cmdResult, bool bParamCopy);

struct aud_dev_info;
unsigned int AUDIO_IMC_RegisterEvent(struct aud_dev_info *dev, void* cb_param, int (*cb_func)(void*,int,void*),
                        ADEC_MODULE_ID modID, unsigned int event, IMC_ACTION_REPEAT_TYPE repeatType, int notiLevel);
void AUDIO_IMC_RemoveEvent (struct aud_dev_info *dev, unsigned int action_id);
void AUDIO_IMC_RemoveAllEvent (struct aud_dev_info *dev);

int AUDIO_IMC_RegisterNamedEvent (struct aud_dev_info *dev, void *cb_param, int (*cb_func) (void *,
        int, void *), ADEC_MODULE_ID modID, const char *eventName, IMC_ACTION_REPEAT_TYPE repeatType);

void AUDIO_IMC_Command(struct aud_dev_info *dev, unsigned int cmd, ADEC_MODULE_TYPE modType);

int AUDIO_IMC_ProcessUser (struct _IpcHeader * header);
void AUDIO_IMC_SetParam (ADEC_MODULE_ID uid, char* pStrCmd, ...);
int AUDIO_IMC_GetParam (ADEC_MODULE_ID modId, char *name, int *pRetValue);
int AUDIO_IMC_GetProperty(ADEC_MODULE_ID modId, char *name, int *pRetValue);


#endif /* _ADEC_IMC_FUNC_H_ */
