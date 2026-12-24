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
 * VBI module
 *
 *  author      won.hur (won.hur@lge.com)
 *  version     1.0
 *  date
 *  note        Additional information.
 *
 *  @addtogroup lg115x_vbi
 *  @{
 */

#ifndef _VBI_HW_H_
#define _VBI_HW_H_

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/interrupt.h>

#ifdef	__cplusplus
extern "C"
{
#endif /* __cplusplus */


/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/
typedef struct{
	unsigned short wss_data;
	unsigned int wss_int_time;
} sWSSBufInform;


/*----------------------------------------------------------------------------------------
	Extern Function Prototype Declaration
----------------------------------------------------------------------------------------*/
// function pointer
extern int (*VBI_CheckVline625)(void);
extern int (*VBI_CheckAnalogCP)(void);

extern int (*VBI_TTX_HWInitialize)(void);
extern int (*VBI_TTX_SetInputFormat)(eVBIDataType type);
extern int (*VBI_TTX_SetInterrupt)(int on_off);
extern int (*VBI_TTX_ParsingVBIData)(sHeaderData *data);
extern int (*VBI_TTX_PutVBIData)(sHeaderData *data);
extern int (*VBI_TTX_SetInterruptClear)(void);
extern int (*VBI_TTX_Enable_VPS_Slicer)(BOOLEAN Enable);
extern int (*VBI_TTX_Set_TT_Slicer_Mode)(unsigned int mode);
extern int (*VBI_TTX_SetVBILPF)(int onoff);
extern int (*VBI_TTX_CheckOnLine318)(int mode);
extern int (*VBI_TTX_SetTypeLine318)(int onoff);
extern int (*VBI_TTX_DebugPrintMode)(int mode);
#ifdef	KDRV_CONFIG_PM
extern int (*VBI_TTX_RunSuspend)(void);
extern int (*VBI_TTX_RunResume)(void);
#endif

// E60Ax function prototype
int TTX_HWInitialize_E60Ax(void);
int TTX_SetInputFormat_E60Ax(eVBIDataType type);
int TTX_SetInterrupt_E60Ax(int on_off);
int TTX_ParsingVBIData_E60Ax(sHeaderData *data);
int TTX_PutVBIData_E60Ax(sHeaderData *data);
int TTX_SetInterruptClear_E60Ax(void);
int TTX_Enable_VPS_Slicer_E60Ax(BOOLEAN Enable);
int TTX_SetVBILPF_E60Ax(int onoff);
int TTX_CheckOnLine318_E60Ax(int mode);
int TTX_SetTypeLine318_E60Ax(int onoff);
int TTX_Set_TT_Slicer_Mode_E60Ax(unsigned int slicer_mode);
int TTX_DebugPrintMode_E60Ax(int mode);
int TTX_CheckVline625_E60Ax(void);
int TTX_CheckAnalogCP_E60Ax(void);

#ifdef	KDRV_CONFIG_PM
int TTX_RunSuspend_E60Ax(void);
int TTX_RunResume_E60Ax(void);
#endif

// O20Ax function prototype
int TTX_HWInitialize_O20Ax(void);
int TTX_SetInputFormat_O20Ax(eVBIDataType type);
int TTX_SetInterrupt_O20Ax(int on_off);
int TTX_ParsingVBIData_O20Ax(sHeaderData *data);
int TTX_PutVBIData_O20Ax(sHeaderData *data);
int TTX_SetInterruptClear_O20Ax(void);
int TTX_Enable_VPS_Slicer_O20Ax(BOOLEAN Enable);
int TTX_SetVBILPF_O20Ax(int onoff);
int TTX_CheckOnLine318_O20Ax(int mode);
int TTX_SetTypeLine318_O20Ax(int onoff);
int TTX_Set_TT_Slicer_Mode_O20Ax(unsigned int slicer_mode);
int TTX_DebugPrintMode_O20Ax(int mode);
int TTX_CheckVline625_O20Ax(void);
int TTX_CheckAnalogCP_O20Ax(void);

#ifdef	KDRV_CONFIG_PM
int TTX_RunSuspend_O20Ax(void);
int TTX_RunResume_O20Ax(void);
#endif

// M19Ax function prototype
int TTX_HWInitialize_M19Ax(void);
int TTX_SetInputFormat_M19Ax(eVBIDataType type);
int TTX_SetInterrupt_M19Ax(int on_off);
int TTX_ParsingVBIData_M19Ax(sHeaderData *data);
int TTX_PutVBIData_M19Ax(sHeaderData *data);
int TTX_SetInterruptClear_M19Ax(void);
int TTX_Enable_VPS_Slicer_M19Ax(BOOLEAN Enable);
int TTX_SetVBILPF_M19Ax(int onoff);
int TTX_CheckOnLine318_M19Ax(int mode);
int TTX_SetTypeLine318_M19Ax(int onoff);
int TTX_Set_TT_Slicer_Mode_M19Ax(unsigned int slicer_mode);
int TTX_DebugPrintMode_M19Ax(int mode);
int TTX_CheckVline625_M19Ax(void);
int TTX_CheckAnalogCP_M19Ax(void);

#ifdef	KDRV_CONFIG_PM
int TTX_RunSuspend_M19Ax(void);
int TTX_RunResume_M19Ax(void);
#endif

// o18Ax function prototype
int TTX_HWInitialize_O18Ax(void);
int TTX_SetInputFormat_O18Ax(eVBIDataType type);
int TTX_SetInterrupt_O18Ax(int on_off);
int TTX_ParsingVBIData_O18Ax(sHeaderData *data);
int TTX_PutVBIData_O18Ax(sHeaderData *data);
int TTX_SetInterruptClear_O18Ax(void);
int TTX_Enable_VPS_Slicer_O18Ax(BOOLEAN Enable);
int TTX_SetVBILPF_O18Ax(int onoff);
int TTX_CheckOnLine318_O18Ax(int mode);
int TTX_SetTypeLine318_O18Ax(int onoff);
int TTX_Set_TT_Slicer_Mode_O18Ax(unsigned int slicer_mode);
int TTX_DebugPrintMode_O18Ax(int mode);
int TTX_CheckVline625_O18Ax(void);
int TTX_CheckAnalogCP_O18Ax(void);

#ifdef	KDRV_CONFIG_PM
int TTX_RunSuspend_O18Ax(void);
int TTX_RunResume_O18Ax(void);
#endif

// M16Ax function prototype
int TTX_HWInitialize_M16Ax(void);
int TTX_SetInputFormat_M16Ax(eVBIDataType type);
int TTX_SetInterrupt_M16Ax(int on_off);
int TTX_ParsingVBIData_M16Ax(sHeaderData *data);
int TTX_PutVBIData_M16Ax(sHeaderData *data);
int TTX_SetInterruptClear_M16Ax(void);
int TTX_Enable_VPS_Slicer_M16Ax(BOOLEAN Enable);
int TTX_SetVBILPF_M16Ax(int onoff);
int TTX_CheckOnLine318_M16Ax(int mode);
int TTX_SetTypeLine318_M16Ax(int onoff);
int TTX_Set_TT_Slicer_Mode_M16Ax(unsigned int slicer_mode);
int TTX_DebugPrintMode_M16Ax(int mode);
int TTX_CheckVline625_M16Ax(void);
int TTX_CheckAnalogCP_M16Ax(void);

#ifdef	KDRV_CONFIG_PM
int TTX_RunSuspend_M16Ax(void);
int TTX_RunResume_M16Ax(void);
#endif

// For CC
extern int (*VBI_CC_HWInitialize)(void);
extern int (*VBI_CC_SetInputFormat)(eVBIDataType type);
extern int (*VBI_CC_SetInterrupt)(int on_off);
extern int (*VBI_CC_ParsingVBIData)(unsigned int *packet);
extern int (*VBI_CC_SetInterruptClear)(void);
extern int (*VBI_CC_DebugPrintMode)(int mode);

#ifdef	KDRV_CONFIG_PM
extern int (*VBI_CC_RunSuspend)(void);
extern int (*VBI_CC_RunResume)(void);
#endif

// E60Ax function prototype
int CC_E60Ax_HWInitialize(void);
int CC_E60Ax_SetInputFormat(eVBIDataType type);
int CC_E60Ax_SetInterrupt(int on_off);
int CC_E60Ax_ParsingVBIData(unsigned int *packet);
int CC_E60Ax_SetInterruptClear(void);
int CC_E60Ax_DebugPrintMode(int mode);
int CC_E60Ax_CheckVline625(void);
int CC_E60Ax_CheckAnalogCP(void);

#ifdef	KDRV_CONFIG_PM
int CC_E60Ax_RunSuspend(void);
int CC_E60Ax_RunResume(void);
#endif

// O20Ax function prototype
int CC_O20Ax_HWInitialize(void);
int CC_O20Ax_SetInputFormat(eVBIDataType type);
int CC_O20Ax_SetInterrupt(int on_off);
int CC_O20Ax_ParsingVBIData(unsigned int *packet);
int CC_O20Ax_SetInterruptClear(void);
int CC_O20Ax_DebugPrintMode(int mode);
int CC_O20Ax_CheckVline625(void);
int CC_O20Ax_CheckAnalogCP(void);

#ifdef	KDRV_CONFIG_PM
int CC_O20Ax_RunSuspend(void);
int CC_O20Ax_RunResume(void);
#endif

// M19Ax function prototype
int CC_M19Ax_HWInitialize(void);
int CC_M19Ax_SetInputFormat(eVBIDataType type);
int CC_M19Ax_SetInterrupt(int on_off);
int CC_M19Ax_ParsingVBIData(unsigned int *packet);
int CC_M19Ax_SetInterruptClear(void);
int CC_M19Ax_DebugPrintMode(int mode);
int CC_M19Ax_CheckVline625(void);
int CC_M19Ax_CheckAnalogCP(void);

#ifdef	KDRV_CONFIG_PM
int CC_M19Ax_RunSuspend(void);
int CC_M19Ax_RunResume(void);
#endif

// O18Ax function prototype
int CC_O18Ax_HWInitialize(void);
int CC_O18Ax_SetInputFormat(eVBIDataType type);
int CC_O18Ax_SetInterrupt(int on_off);
int CC_O18Ax_ParsingVBIData(unsigned int *packet);
int CC_O18Ax_SetInterruptClear(void);
int CC_O18Ax_DebugPrintMode(int mode);
int CC_O18Ax_CheckVline625(void);
int CC_O18Ax_CheckAnalogCP(void);

#ifdef	KDRV_CONFIG_PM
int CC_O18Ax_RunSuspend(void);
int CC_O18Ax_RunResume(void);
#endif

// O18Ax function prototype
int CC_O18Ax_HWInitialize(void);
int CC_O18Ax_SetInputFormat(eVBIDataType type);
int CC_O18Ax_SetInterrupt(int on_off);
int CC_O18Ax_ParsingVBIData(unsigned int *packet);
int CC_O18Ax_SetInterruptClear(void);
int CC_O18Ax_DebugPrintMode(int mode);
int CC_O18Ax_CheckVline625(void);
int CC_O18Ax_CheckAnalogCP(void);

#ifdef	KDRV_CONFIG_PM
int CC_O18Ax_RunSuspend(void);
int CC_O18Ax_RunResume(void);
#endif

// M16Ax function prototype
int CC_M16Ax_HWInitialize(void);
int CC_M16Ax_SetInputFormat(eVBIDataType type);
int CC_M16Ax_SetInterrupt(int on_off);
int CC_M16Ax_ParsingVBIData(unsigned int *packet);
int CC_M16Ax_SetInterruptClear(void);
int CC_M16Ax_DebugPrintMode(int mode);
int CC_M16Ax_CheckVline625(void);
int CC_M16Ax_CheckAnalogCP(void);

#ifdef	KDRV_CONFIG_PM
int CC_M16Ax_RunSuspend(void);
int CC_M16Ax_RunResume(void);
#endif

/*----------------------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------------------*/


#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif /* _VBI_HW_H_ */

/** @} */

