/*
 * Copyright (c) 2017 by SIC Lab. LG Electronics Inc.
 *
 * This program or software including the accompanying associated documentation
 * (“Software”) is the proprietary software of LG Electronics Inc. and or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate written license agreement between you
 * and LG Electronics Inc. (“Authorized License”). Except as set forth in an
 * Authorized License, LG Electronics Inc. grants no license (express or implied),
 * rights to use, or waiver of any kind with respect to the Software, and LG
 * Electronics Inc. expressly reserves all rights in and to the Software and all
 * intellectual property therein. If you have no Authorized License, then you have
 * no rights to use the Software in any ways, and should immediately notify LG
 * Electronics Inc. and discontinue all use of the Software.
 *
 * Alternatively, this file may be used under the terms of the GNU
 * General Public License version 2.0 as published by the Free Software
 * Foundation and appearing in the file LICENSE.GPL included in the
 * packaging of this file.  Please review the following information to
 * ensure the GNU General Public License version 2.0 requirements will be
 * met: https://www.gnu.org/licenses/old-licenses/gpl-2.0.html
 */

#ifndef __MODULE_CMD_CONNECTION_H__
#define __MODULE_CMD_CONNECTION_H__

#include "imc/adec_imc_cmd.h"


#define CM_CMD_CONNECT                  ADEC_CMD(0xF000, CmCmdConnect)
#define CM_CMD_DISCONNECT               ADEC_CMD(0xF001, CmCmdDisconnect)
#define CM_CMD_CONNECT_CUSTOM_BUF_DEF   ADEC_CMD(0xF002, CmCmdConnectCustomBufDef)
#define CM_CMD_ALLOC_BUF                ADEC_CMD(0xF010, CmCmdAllocBuf)
#define CM_CMD_DEALLOC_BUF              ADEC_CMD(0xF011, CmCmdDeallocBuf)
#define CM_CMD_BUF_ENABLE               ADEC_CMD(0xF012, CmCmdBuf)
#define CM_CMD_BUF_DISABLE              ADEC_CMD(0xF013, CmCmdBuf)
#define CM_CMD_CREATE_MODULE            ADEC_CMD(0xF020, CmCmdCreateModule)
#define CM_CMD_DESTROY_MODULE           ADEC_CMD(0xF021, CmCmdDestroyModule)
#define CM_CMD_CREATE_MODULE_2          ADEC_CMD(0xF022, CmCmdCreateModule)
#define CM_CMD_GET_FREE_CLIENT          ADEC_CMD(0xF080, CmCmdGetFreeClient)
#define CM_CMD_GET_PORT_INFO            ADEC_CMD(0xF081, CmCmdGetPortInfo)
#define CM_CMD_SET_REF_PORTS            ADEC_CMD(0xF090, CmCmdSetRefPorts)
#define CM_CMD_CLR_REF_PORTS            ADEC_CMD(0xF091, CmCmdClrRefPorts)
#define CM_CMD_CLR_ALL_REF_PORTS        ADEC_CMD(0xF092, CmCmdClrAllRef)
#define CM_CMD_GET_DELAY                ADEC_CMD(0xF0D0, CmCmdGetDelay)
#define CM_CMD_SYNC                     ADEC_CMD_SIMP(0xF0FF)


/**
 * Connection Manager Connect command를 정의한 구조체.
 */
typedef struct _CmCmdConnect
{
    unsigned int        input_module;
    unsigned int        input_port;
    unsigned int        output_module;
    unsigned int        output_port;
}CmCmdConnect;

/**
 * Connection Manager Disconnect command를 정의한 구조체.
 */
typedef struct _CmCmdDisconnect
{
    unsigned int        module;
    unsigned int        port;
}CmCmdDisconnect;

typedef struct _CmCmdConnectCustomBufDef
{
    unsigned int        input_module;
    unsigned int        input_port;
    unsigned int        output_module;
    unsigned int        output_port;
    unsigned int        bufSize;
    unsigned int        auCount;
}CmCmdConnectCustomBufDef;

/**
 * Connection Manager Allocate Buffer command를 정의한 구조체.
 */
typedef struct _CmCmdAllocBuf
{
    unsigned int        module;
    unsigned int        port;
    unsigned int        buffer_offset;
    unsigned int        size;
    unsigned int        cowork_module;
}CmCmdAllocBuf;

/**
 * Connection Manager Release Buffer command를 정의한 구조체.
 */
typedef struct _CmCmdDeallocBuf
{
    unsigned int        module;
    unsigned int        port;
}CmCmdDeallocBuf;

typedef struct _CmCmdBuf
{
    unsigned int        module;
    unsigned int        port;
}CmCmdBuf;

/**
 * Connection Manager module specific를 정의한 유니온.
 */
typedef union _CmCmdModuleSpecific
{
    struct{
        unsigned int        media_type;
    }                   codec_param;
    struct{
        unsigned int        reserved;
    }                   module_param;
    struct{
        unsigned int        src_type;           // 0 for SW, 1 for HW
    }                   src_param;
}CmCmdModuleSpecific;

/**
 * Connection Manager Create Module command를 정의한 구조체.
 */
typedef struct _CmCmdCreateModule
{
    unsigned int        module_id;
    CmCmdModuleSpecific module_param;
}CmCmdCreateModule;

/**
 * Connection Manager Destory Module command를 정의한 구조체.
 */
typedef struct _CmCmdDestroyModule
{
    unsigned int        module_id;
}CmCmdDestroyModule;


/**
 * Connection Manager Get Free Client command를 정의한 구조체.
 */
typedef struct _CmCmdGetFreeClient
{
    unsigned int        module;
    unsigned int        out_port;
}CmCmdGetFreeClient;

/**
 * Connection Manager Get Free Client response를 정의한 구조체.
 */
typedef struct _CmRspGetFreeClient
{
    unsigned int        total;
    unsigned int        num_of_free;
}CmRspGetFreeClient;


/**
 * Connection Manager Get Port Info command를 정의한 구조체.
 */
typedef struct _CmCmdGetPortInfo
{
    unsigned int        module;
    unsigned int        port;
}CmCmdGetPortInfo;

/**
 * Connection Manager Get Port Info response를 정의한 구조체.
 */
typedef struct _CmRspGetPortInfo
{
    unsigned int        direction;      ///< if 0 input, else output
    unsigned int        buf_type;       ///< Refer to ADEC_BUF_TYPE
    // Bellows are valid when connect_type is 0.
    unsigned int        connected_module;
    unsigned int        connected_port;
}CmRspGetPortInfo;

/**
 * Connection Manager Register Reference Port command를 정의한 구조체.
 */
typedef struct _CmCmdSetRefPorts
{
    unsigned int        ref_module;     ///< A module to register reference
    unsigned int        num_of_ref;     ///< Num of references in this command
    unsigned int        ref_port[4];
    unsigned int        src_module[4];
    unsigned int        src_port[4];
}CmCmdSetRefPorts;



/**
 * Connection Manager Clear Reference Port command를 정의한 구조체.
 */
typedef struct _CmCmdClrRefPorts
{
    unsigned int        module;
    unsigned int        num_of_ref;
    unsigned int        ref_port[4];
}CmCmdClrRefPorts;

/**
 * Connection Manager Clear All Reference Port command를 정의한 구조체.
 */
typedef struct _CmCmdClrAllRef
{
    unsigned int        module;
}CmCmdClrAllRef;

/**
 * Connection Manager enum.
 */
enum {
    CM_CNST_MODULE_LIST_MAX = 8,
    CM_CNST_DEFAULT_BYTES_PER_SEC = 48000*4*2,
};

/**
 * Connection Manager Get delay by the module buffers command를 정의한 구조체.
 */
typedef struct _CmCmdGetDelay
{
    unsigned int        num_of_modules;     ///< Num of modules connected in series
    struct {
        unsigned int        module_id;      ///< The module ID
        unsigned int        module_port;    ///< Port of the module. Recommended : Using input port only
        unsigned int        bytes_per_sec;  ///< Average bytes per second of the data. For example 48Khz 32Bit PCM : 48000 * 4 * 2
                                            // If this value is less than or equal to 0, choose the defulat value(48000 * 4 * 2)
    }                   module_list[CM_CNST_MODULE_LIST_MAX];
}CmCmdGetDelay;

/**
 * Connection Manager Get delay by the module buffers response를 정의한 구조체.
 */
typedef struct _CmRspGetDelay
{
    unsigned int        total_delay;        ///< Total delay in ms
    unsigned int        num_of_modules;     ///< Num of modules used to estimate delay
    struct {
        unsigned int        module_id;      ///< Module ID
        unsigned int        module_port;    ///< Port
        unsigned int        bytes_in_buf;   ///< Total bytes in buf
        unsigned int        delay_in_ms;    ///< Estimated delay in ms
    }                   module_list[CM_CNST_MODULE_LIST_MAX];
}CmRspGetDelay;

#endif
