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
 *  Linux proc interface for audio device.
 *  audio device will teach you how to make device driver with new platform.
 *
 *  author  wonchang.shin (wonchang.shin@lge.com)
 *  version 0.1
 *  date        2012.04.24
 *  note        Additional information.
 *
 *  @addtogroup lg1150_audio
 *  @{
 */

#ifndef _HAL_H_
#define _HAL_H_

/*----------------------------------------------------------------------------------------
    Control Constants
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/version.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/delay.h>
#include <asm/uaccess.h>
#include <asm/io.h>
#include "os_util.h" //for alloc functions

#include "base_types.h"
#include "audio_kapi.h"
#include "audio_drv.h"

#include "sys_regs.h"   //for ACE TOP CTRL Reg. map


//define DSP Memory Flush Iteration
#define AUD_DSP_FLUSH_ITERATION     10      //loop per 10 us

#define AUD_OPTION_AAD              0x2     //AAD Module only

//define reset delay
#define AAD_RESET_DELAY              5      //5us

//define for constant value
#define AUD_CODEC_NAME_SIZE          30

#define DISABLE_HBR_HDMI0_PORT                      // 256(8 channel mode), HDMI0 : HBR Mode Off

// Sound Engine Update Mask
#define MASK_SE_FN_MODE_SHIFT           (8)
#define MASK_SE_FN_MODE_FN000           (1 <<  0)
#define MASK_SE_FN_MODE_FN001           (1 <<  1)
#define MASK_SE_FN_MODE_FN002           (1 <<  2)
#define MASK_SE_FN_MODE_FN003           (1 <<  3)
#define MASK_SE_FN_MODE_FN004_MODE1     (1 <<  4)
#define MASK_SE_FN_MODE_FN004_MODE2     (1 <<  5)
#define MASK_SE_FN_MODE_FN004_MODE3     (1 <<  6)
#define MASK_SE_FN_MODE_FN005           (1 <<  7)
#define MASK_SE_FN_MODE_FN006           (1 <<  8)
#define MASK_SE_FN_MODE_FN007           (1 <<  9)
#define MASK_SE_FN_MODE_FN008           (1 << 10)
#define MASK_SE_FN_MODE_FN009           (1 << 11)
#define MASK_SE_FN_MODE_FN010           (1 << 12)
#define MASK_SE_FN_MODE_FN011           (1 << 13)
#define MASK_SE_FN_MODE_FN012           (1 << 14)
#define MASK_SE_FN_MODE_FN013           (1 << 15)
#define MASK_SE_FN_MODE_FN014           (1 << 16)
#define MASK_SE_FN_MODE_FN015           (1 << 17)
#define MASK_SE_FN_MODE_FN016           (1 << 18)
#define MASK_SE_FN_MODE_FN017           (1 << 19)
#define MASK_SE_FN_MODE_FN019           (1 << 20)
#define MASK_SE_FN_MODE_FN020           (1 << 21)
#define MASK_SE_FN_MODE_FN022           (1 << 22)
#define MASK_SE_FN_MODE_MAIN            (1 << 23)

//define for constant value
#define ADEC_CODEC_NAME_SIZE            30

//define audio dsp re-download number
#define ADEC_DSP_RE_DOWNLOAD_NUMBER     3

//define audio dsp0 re-download number
#define ADEC_DSP0_RE_DOWNLOAD_NUMBER    3


/**
 * AUD Register Address
 * This enumeration describes the ADEC Register Address.
 *
 */
enum LX_AUD_REG_ADDRESS
{
    LX_AUD_REG_DEBUG_PRINT_MASK     =   0,  ///< aud_dbg_print_mask
    LX_AUD_REG_INT0_CLR             =   1,  ///< aud_int0_clr
    LX_AUD_REG_INT1_CLR             =   2,  ///< aud_int1_clr
    LX_AUD_REG_DSP0_GSTC            =   3,  ///< aud_dsp0_gstc
    LX_AUD_REG_DSP1_GSTC            =   4,  ///< aud_dsp1_gstc
    LX_AUD_REG_DEBUG_DSP0_RESET     =   5,  ///< aud_dbg_dsp0_reset
    LX_AUD_REG_DEBUG_DSP1_RESET     =   6,  ///< aud_dbg_dsp1_reset
    LX_AUD_REG_PRESENTED_PTS0       =   7,  ///< aud_presented_pts_lip0
    LX_AUD_REG_PRESENTED_PTS1       =   8,  ///< aud_presented_pts_lip1
    LX_AUD_REG_PRESENTED_PTS2       =   9,  ///< aud_presented_pts_lip2
    LX_AUD_REG_PRESENTED_PTS3       =  10,  ///< aud_presented_pts_lip3
    LX_AUD_REG_GSTC_LOW             =  11,  ///< aud_gstcc0lreg
    LX_AUD_REG_LEVELMO_L            =  12,  ///< aud_levelmo_l
    LX_AUD_REG_LEVELMO_R            =  13,  ///< aud_levelmo_r
    LX_AUD_REG_AAD_BYPASS           =  14,  ///< aad_bypass
    LX_AUD_REG_DSP0_IRQ             =  15,  ///< aud_dirq0
    LX_AUD_REG_DSP1_IRQ             =  16,  ///< aud_dirq1
    LX_AUD_REG_TPM_BUFSIZE          =  17,  ///< aud_tpm_bufsize
    LX_AUD_REG_TPA_BUFSIZE          =  18,  ///< aud_tpa_bufsize
    LX_AUD_REG_LIP0_STATE           =  19,  ///< aud_lip0_state
    LX_AUD_REG_LIP1_STATE           =  20,  ///< aud_lip1_state
    LX_AUD_REG_LIP2_STATE           =  21,  ///< aud_lip2_state
    LX_AUD_REG_LIP3_STATE           =  22,  ///< aud_lip3_state
    LX_AUD_REG_LIP10_STATE          =  23,  ///< aud_lip10_state
    LX_AUD_REG_LIP11_STATE          =  24,  ///< aud_lip11_state
    LX_AUD_REG_LIP12_STATE          =  25,  ///< aud_lip12_state
    LX_AUD_REG_LIP13_STATE          =  26,  ///< aud_lip13_state
    LX_AUD_REG_DSP_VER              =  27,  ///< aud_ver_dsp1
    LX_AUD_REG_INPUTCTRL0_GAIN      =  28,  ///< aud_inputctrl0_ease_gain
    LX_AUD_REG_INPUTCTRL1_GAIN      =  29,  ///< aud_inputctrl1_ease_gain
    LX_AUD_REG_INPUTCTRL2_GAIN      =  30,  ///< aud_inputctrl2_ease_gain
    LX_AUD_REG_INPUTCTRL3_GAIN      =  31,  ///< aud_inputctrl3_ease_gain
    LX_AUD_REG_INT0_EN              =  32,  ///< aud_int0_en
    LX_AUD_REG_INT1_EN              =  33,  ///< aud_int1_en
    LX_AUD_REG_DSP0_MODULE          =  34,  ///< __rsvd_06[   0]
    LX_AUD_REG_DSP1_MODULE          =  35,  ///< __rsvd_06[   1]
};
typedef enum LX_AUD_REG_ADDRESS LX_AUD_REG_ADDRESS_T;

/**
 * AUD MonitorTask Message Status
 * This enumeration describes the ADEC monitor task status.
 *
 */
typedef  enum
{
    LX_AUD_TASK_NONE_MSG        = 0x000,    ///< None
} LX_AUD_TASK_MSG_T;

typedef enum
{
    WRITER_RET_OPEN_OK = 0,
    WRITER_RET_CLOSE_OK,
    WRITER_RET_INIT_OK,
    WRITER_RET_WRITE_OK,
    WRITER_RET_FLUSH_OK,
    WRITER_RET_UNDERFLOW,
    WRITER_RET_OVERFLOW,
    WRITER_RET_ERROR,
    WRITER_RET_UNKNOWN
} WRITER_RET_TYPE;

typedef struct
{
    BOOLEAN         bInitDone;              /* Current Audio Init Done Status */

    BOOLEAN         EnableIMCDBG;

    BOOLEAN         bSuspended;
}LX_AUD_KDRV_T;

/**
Lipsync basetime of ADEC
*/
typedef struct
{
    UINT32          aud_dec00_cbt;              // 0x05c0 : ''
    UINT32          aud_dec00_sbt;              // 0x05c4 : ''

    UINT32          aud_dec01_cbt;              // 0x05c8 : ''
    UINT32          aud_dec01_sbt;              // 0x05cc : ''

    UINT32          aud_dec02_cbt;              // 0x05d0 : ''
    UINT32          aud_dec02_sbt;              // 0x05d4 : ''

    UINT32          aud_dec03_cbt;              // 0x05d8 : ''
    UINT32          aud_dec03_sbt;              // 0x05dc : ''

    UINT32          aud_first_basetime_valid;   // 0x05e0 : ''
} ADEC_LIPSYNC_REG_T;

/**
Lipsync basetime of VDEC
*/
typedef struct
{
    UINT32          vdec_dec0_cbt;  // 0x08DC
    UINT32          vdec_dec0_sbt;  // 0x08E0

    UINT32          vdec_dec1_cbt;  // 0x08E4
    UINT32          vdec_dec1_sbt;  // 0x08E8

    UINT32          vdec_dec2_cbt;  // 0x08EC
    UINT32          vdec_dec2_sbt;  // 0x08F0

    UINT32          vdec_dec3_cbt;  // 0x08F4
    UINT32          vdec_dec3_sbt;  // 0x08F8

    UINT32          first_basetime_valid;  // 0x08FC
} VDEC_LIPSYNC_REG_T;

typedef void (*EXTERNAL_MODULE_INIT_FUNC) (void);

int AUDIO_HAL_Initialize (void);
int AUDIO_HAL_Suspend (void);
int AUDIO_HAL_Resume (void);
int AUDIO_HAL_ResetInitHW (void);

SINT32 AUDIO_InitModule ( void );
SINT32 AUDIO_WriteReg ( LX_AUD_REG_ADDRESS_T addr, UINT32 data );
UINT32 AUDIO_ReadReg ( LX_AUD_REG_ADDRESS_T addr );
SINT32 AUDIO_ReadAndWriteReg ( LX_AUD_REG_INFO_T *pstRegInfo );

SINT32 AUDIO_LoadDSP1Codec ( void );
SINT32 AUDIO_LoadDSP0Codec ( void );

void AUDIO_ShowIoremap( void );

SINT32 AUDIO_MonitorTask(void *pParam);

UINT32 AUDIO_ReadDebugMask (void);
void AUDIO_WriteDebugMask (unsigned int mask);

void AUDIO_ClearMemory (void);

void AUDIO_Restart(void);
SINT32 AUDIO_ResetAADModule(void);

SINT32 AUDIO_EnableSPDIFOutput(BOOLEAN bEnable);
UINT32 AUDIO_GetMemBaseAddr( void );

SINT32 AUDIO_StallDspToReset ( void );

void AUDIO_RegisterExternalModuleInit (EXTERNAL_MODULE_INIT_FUNC func);

void WOV_WriteReg (uint32_t offset, uint32_t val);

void AUDIO_RestartLock (const char *func, int line);
void AUDIO_RestartUnlock (const char *func, int line);

#endif /* _HAL_H_ */

/** @} */


