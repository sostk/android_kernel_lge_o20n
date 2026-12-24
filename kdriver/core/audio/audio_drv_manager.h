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



/** @file audio_drv_manager.h
 *
 *  driver interface header for audio device. ( used only within kdriver )
 *  audio device will teach you how to make device driver with new platform.
 *
 *  @author wonchang.shin (wonchang.shin@lge.com)
 *  @version    0.1
 *  @date       2012.04.25
 */

#ifndef _AUDIO_DRV_MANAGER_MGR_H_
#define _AUDIO_DRV_MANAGER_MGR_H_

#include "module/adec_module_list.h"

#include "audio_kapi.h"
#include "audio_buffer.h"

#define DEV_NONE_NUM            1
#define DEV_DEC_NUM             2
#define DEV_REN_NUM_DEC_IN      2
#define DEV_REN_NUM_IEC_IN      2
#define DEV_ENC_NUM             2
#define DEV_CAP_NUM             6
#define DEV_REN_NUM_MPB_IN      8
#define DEV_REN_NUM             ( DEV_REN_NUM_DEC_IN + DEV_REN_NUM_IEC_IN + DEV_REN_NUM_MPB_IN )    //12
#define DEV_MAS_NUM             1
#define DEV_AAD_NUM             1


#define MAX_OWN_MODULE  60

#define MAX_PORT        32
#define MAX_COUNT_CONNECT   32

#define MAX_IN_PORT             10
#define MAX_OUT_MULTI_SINK_PORT 8
#define MAX_OUT_INTRA_PORT      1
#define MAX_OUT_PORT            4
#define MAX_OUT_PORT_CONNECT   ( MAX_OUT_PORT * MAX_OUT_MULTI_SINK_PORT )   // 32

#define IN_PORT     0x000
#define OUT_PORT    0x100

//related bypass module
#define BYTE_BASED_MODE     0
#define AU_BASED_MODE       1

#define NO_OVERFLOW_PROTECTION      0
#define ENABLE_OVERFLOW_PROTECTION      1

#define GET_DEC_INDEX(ALLOCDEC_DEV_ID)  ((ALLOCDEC_DEV_ID) - LX_AUD_DEV_DEC0)
#define GET_REN_INDEX(ALLOCDEC_DEV_ID)  ((ALLOCDEC_DEV_ID) - LX_AUD_DEV_REN0)
#define GET_ENC_INDEX(ALLOCDEC_DEV_ID)  ((ALLOCDEC_DEV_ID) - LX_AUD_DEV_ENC0)
#define GET_CAP_INDEX(ALLOCDEC_DEV_ID)  ((ALLOCDEC_DEV_ID) - LX_AUD_DEV_CAP0)

#define DEV_TYPE_BASE   1

#define PATH_NAME_SIZE  20

// InputCtrl Information
#define DEFAULT_DEV_INDEX   0xFF
#define MAX_DEV_INDEX       10          ///< NUM_OF_DEC_IN(2) + NUM_OF_MPB_IN(8)
#define NUM_OF_ES_IN        2
#define NUM_OF_INPUTCTRL    (MAX_DEV_INDEX + NUM_OF_ES_IN)

#define DEFAULT_IEC_OUTPUT_INDEX    0xF     ///< default IEC(SPDIF/ARC) output(PCM) index

#define IS_NEW_MODULE(x) ((x) < 0 || ((x) >= ADEC_MODULE_MAX))
#define IS_OLD_MODULE(x) ((x) > 0 && ((x) < ADEC_MODULE_MAX))


/**
 * AUDIO Drive/Module Status.
 */
typedef enum {
    AUD_STATUS_NONE,        //  0,
    AUD_STATUS_INIT,        //  1,
    AUD_STATUS_START,       //  2,
    AUD_STATUS_STOP,        //  3,
    AUD_STATUS_FLUSH,       //  4,
    AUD_STATUS_MAX
} AUD_STATUS_T;

struct device_desc
{
    LX_AUD_DEV_TYPE_T type;
    int max_number;
    const char *name;

    struct list_head devices;
    struct mutex lock;
};

/**
 * Audio Port information
*/
typedef struct
{
    ADEC_MODULE_ID  mod;                                        // Connected Module ID
} AUD_PORT_INFO_T;

struct aud_buf_cfg;
/**
 * Audio module information
*/
struct aud_mod_info
{
    struct list_head    list;
    LX_AUD_DEV_T        dev;                                    // device id

    char                modName[32];                            // module name
    ADEC_MODULE_ID      mod;                                    // module id
    ADEC_MODULE_TYPE    modType;                                // module type
    ADEC_CORE_TYPE      coreType;                               // core type

    BOOLEAN             allocated;                              // allocated or not
    AUD_STATUS_T        status;                                 // status
    UINT32              countInConnection;                      // count of input connection
    UINT32              numInPort;                              // number of input port
    AUD_PORT_INFO_T     inPort[MAX_IN_PORT];                    // connected module of input port

    UINT32              countOutConnection;                     // count of output port connection
    UINT32              numOutPort;                             // number of output port
    AUD_PORT_INFO_T     outPort[MAX_OUT_PORT_CONNECT];          // connected module of output port

    UINT32              countCreation;                          // count of Creation

    /* external buffer used */
    unsigned int        ext_port;
    struct aud_buf_cfg  *pBufMemCfg;                            // Connected Buffer Configuration Pointer

    struct mutex        lock;
};
typedef struct aud_mod_info AUD_MOD_INFO_T;

/**
 * Audio device information
*/
struct aud_dev_info
{
    char                    name[16];
    struct list_head        list;
    struct device_desc      *desc;

    /* event from device */
    struct mutex            event_lock;
    LX_AUD_EVENT_MSG_T      event_mask;
    LX_AUD_EVENT_MSG_T      event_msg;
    wait_queue_head_t       event_wq;

    struct list_head        noti_list;

    LX_AUD_DEV_TYPE_T       devType;                                // device type
    LX_AUD_DEV_T            dev;                                    // device id
    BOOLEAN                 used;                                   // used or not

    UINT32                  index;                                  // index
    void                    *pCtx;                                  // KADP context

    AUD_MOD_INFO_T          *pHeadMod;                              // info of Head modules
    AUD_MOD_INFO_T          *pTailMod;                              // info of Tail modules

    UINT32                  numMod;                                 // number of allocated modules
    AUD_MOD_INFO_T          *pModInfo[MAX_OWN_MODULE];              // info of allocated modules
    LX_AUD_DEV_OUT_TYPE_T   devOutType;                             // device output type

    wait_queue_head_t       buf_wq;
};
typedef struct aud_dev_info AUD_DEV_INFO_T;


SINT32  AUDIO_RM_DevInfoInit (void );

struct aud_dev_info * AUDIO_RM_AllocDev(LX_AUD_DEV_TYPE_T devType, int devIndex);
void AUDIO_RM_ReleaseDev (struct aud_dev_info *dev);
void AUDIO_RM_FreeDev(struct aud_dev_info *pDevInfo);
AUD_DEV_INFO_T *AUDIO_RM_GetDevInfo(LX_AUD_DEV_T dev);
AUD_DEV_INFO_T *AUDIO_RM_GetDeviceIndex(UINT32 index, LX_AUD_DEV_TYPE_T devType, LX_AUD_DEV_OUT_TYPE_T devOutType);

SINT32 AUDIO_RM_AddModule(struct aud_dev_info * dev_info, ADEC_MODULE_ID mod);
SINT32 AUDIO_RM_RemoveModule(struct aud_dev_info *pDevInfo, ADEC_MODULE_ID mod);
ADEC_MODULE_ID AUDIO_RM_AllocModule(ADEC_MODULE_TYPE modType, ADEC_CORE_TYPE coreType, ADEC_MODULE_ID mod);
ADEC_MODULE_ID AUDIO_RM_AllocNamedModule (ADEC_MODULE_TYPE modType, ADEC_CORE_TYPE coreType, const char *pModName);
void AUDIO_RM_FreeModule(ADEC_MODULE_ID mod);

ADEC_MODULE_ID AUDIO_RM_FindModuleType(struct aud_dev_info *alloc_dev, ADEC_MODULE_TYPE modType);
ADEC_MODULE_ID AUDIO_RM_GetManagerModule(unsigned int uid);
ADEC_MODULE_ID AUDIO_RM_GetModuleInputType(LX_AUD_INPUT_T inputType);
ADEC_CORE_TYPE AUDIO_RM_GetModuleCore(ADEC_MODULE_ID mod);
AUD_MOD_INFO_T *AUDIO_RM_GetModuleInfoLocked (ADEC_MODULE_ID mod);
AUD_MOD_INFO_T *AUDIO_RM_GetModuleInfo(ADEC_MODULE_ID mod);

int AUDIO_RM_BroadcastEvent (LX_AUD_EVENT_MSG_T event);

UINT32 AUDIO_RM_GetCountCreation (ADEC_MODULE_ID modId);

SINT32 AUDIO_CM_ConnectDevices(struct aud_dev_info * out_dev, struct aud_dev_info * in_dev, AUD_BUFFER_TYPE_T bufType);
SINT32 AUDIO_CM_DisconnectDevices(struct aud_dev_info * out_dev, struct aud_dev_info * in_dev);
SINT32 AUDIO_CM_ConnectModules(struct aud_dev_info * dev_info, ADEC_MODULE_ID outMod, ADEC_MODULE_ID inMod, AUD_BUFFER_TYPE_T bufType);
SINT32 AUDIO_CM_DisconnectModules(ADEC_MODULE_ID outMod, ADEC_MODULE_ID inMod);
SINT32 AUDIO_CM_DisconnectAllModules(struct aud_dev_info *pDevInfo);
SINT32 AUDIO_CM_ConnectModuleInPort(ADEC_MODULE_ID outMod, ADEC_MODULE_ID inMod, SINT32 inPort);
SINT32 AUDIO_CM_DisconnectInputModules(ADEC_MODULE_ID mod);
SINT32 AUDIO_CM_ConnectModulePort(struct aud_dev_info * dev_info, ADEC_MODULE_ID outMod, SINT32 outPort, ADEC_MODULE_ID inMod, SINT32 inPort);
SINT32 AUDIO_CM_ForceConnectModulePort(struct aud_dev_info * dev_info, ADEC_MODULE_ID outMod, SINT32 outPort, ADEC_MODULE_ID inMod, SINT32 inPort);
SINT32 AUDIO_CM_ConnectModulePortBufType (AUD_DEV_INFO_T * dev_info, ADEC_MODULE_ID outMod, SINT32 outPort, ADEC_MODULE_ID inMod, SINT32 inPort, AUD_BUFFER_TYPE_T bufType);

SINT32 AUDIO_CM_InsertModuleLast(struct aud_dev_info * dev_info, ADEC_MODULE_ID mod, AUD_BUFFER_TYPE_T bufType);
SINT32 AUDIO_CM_InsertModuleFirst(struct aud_dev_info * dev_info, ADEC_MODULE_ID mod, AUD_BUFFER_TYPE_T bufType);
ADEC_MODULE_ID AUDIO_CM_FindHeadModule(struct aud_dev_info *dev_info);
ADEC_MODULE_ID AUDIO_CM_FindTailModule(struct aud_dev_info *dev_info);
SINT32 AUDIO_CM_GetPort(ADEC_MODULE_ID mod, UINT32 inOut, ADEC_MODULE_ID connectedMod);
SINT32 AUDIO_CM_Connect(ADEC_MODULE_ID  _input_module, UINT32 _input_port, ADEC_MODULE_ID  _output_module, UINT32 _output_port);
SINT32 AUDIO_CM_Disconnect(ADEC_MODULE_ID _disconnect, UINT32 _port);

void  AUDIO_UpdateConnectionInfo(void );
void  AUDIO_ShowDevManInfo(void );

void AUDIO_RM_SetCoreType (ADEC_MODULE_TYPE mod_type, ADEC_CORE_TYPE core_type);
ADEC_CORE_TYPE AUDIO_RM_GetCoreType (ADEC_MODULE_TYPE mod_type);
#endif /* _AUDIO_DRV_MANAGER_MGR_H_ */

