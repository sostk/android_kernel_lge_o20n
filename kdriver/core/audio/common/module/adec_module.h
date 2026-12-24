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

#ifndef __ADEC_MODULE_H__
#define __ADEC_MODULE_H__

#include "common/link.h"
#include "common/adec_common.h"
#include "buffer/event.h"
#include "adec_module_list.h"

#include "os/wrapper.h"

#define ADEC_TAG(__1ST__, __2ND__, __3RD__, __4TH__)\
    ((__4TH__ << 24) | (__3RD__ << 16) | (__2ND__ << 8 ) | (__1ST__))

#define MOD_IN_PORT_MIN                 0
#define MOD_IN_PORT_MAX                 0xff
#define MOD_IN_PORT(__X__)              (__X__)
#define MOD_IN_PORT_ORDER(__X__)        (__X__)
#define VALIDATE_IN_PORT(__X__)         ((__X__ & 0x00000100) == 0x00)

#define MOD_OUT_PORT_MIN                0x100
#define MOD_OUT_PORT_MAX                0x1ff
#define MOD_OUT_PORT(__X__)             ((((__X__) & 0x1f)<<3) | 0x100)
#define MOD_OUT_PORT_ORDER(__X__)       (((__X__) >> 3) & 0x1f)
#define MOD_OUT_PORT_CLIENT(__X__)      ((__X__) & 0x7)
#define MOD_OUT_PORT_PHYSIC(__X__)      ((__X__) & 0x1f8)
#define VALIDATE_OUT_PORT(__X__)        (((__X__)& 0x00000100) == 0x100)
#define MOD_OUT_PORT_AUTO_CLIENT        0x1000

#define MOD_REF_PORT_MIN                0x200
#define MOD_REF_PORT_MAX                0x2ff
#define MOD_REF_PORT(__X__)             (((__X__)&0xff) | 0x200)
#define MOD_REF_PORT_ORDER(__X__)       ((__X__) & 0xff)
#define VALIDATE_REF_PORT(__X__)        (((__X__) & 0xffffff00) == 0x200)

typedef enum _ADEC_MODULE_STATE
{
    ADEC_MOD_STATE_NOT_DEF,
    ADEC_MOD_STATE_READY,
    ADEC_MOD_STATE_RUNNING,
    ADEC_MOD_STATE_PENDING,
}ADEC_MODULE_STATE;

typedef union _AdecModuleTag
{
    int     tag;
    char    str[4];
}AdecModuleTag;

#define MOD_SET_BUFFER(__MOD__, __PORT_NUM__, __BUFFER__) \
    (__MOD__->set_buffer(__MOD__, __PORT_NUM__, __BUFFER__))

#define MOD_GET_BUFFER(__MOD__, __PORT_NUM__) \
    (__MOD__->get_buffer(__MOD__, __PORT_NUM__))

#define MOD_PROCESS(__MOD__) ((__MOD__)->process((__MOD__)))


typedef struct _DebugModuleProcessing_T
{
    unsigned int        totalInByte;     // byte
    unsigned int        totalOutByte;    // byte

    unsigned int        testpreGSTC;
    unsigned int        testpreOutByte;
    unsigned int        testpreInByte;

}DebugModuleProcessing_T;

struct _AdecModuleLink
{
    unsigned int ext_addr;
    struct _AdecModule *module;

    unsigned int port;
    struct _ADEC_BUF_T *buf;

    struct link link;
};
typedef struct _AdecModuleLink AdecModuleLink;

struct _ImcSenderInfo;

struct adec_module_sched_info
{
    unsigned int processed_count;

    unsigned int last_processed_time;
    unsigned int max_processed_time;
    unsigned int processed_time;

    unsigned int sched_count;

    unsigned int last_waiting_time;
    unsigned int max_waiting_time;
    unsigned int waiting_time;
};

struct aud_module_property;
struct _AdecModule
{
    AdecModuleTag       module_tag;
    ADEC_MODULE_ID      module_id;

    unsigned int        num_of_output;
    unsigned int        num_of_input;
    unsigned int        num_of_ref;

    unsigned int sched_count;
    struct adec_module_sched_info sched_info[3];
    unsigned int sched_time;
    unsigned int yield_time;

    int running;
    struct aud_mutex processing_lock;

    struct link input_link;
    struct link output_link;

    struct link privbuf_link;

    ADEC_MODULE_STATE   state;
    unsigned int        rate;

    const struct aud_module_property *prop;
    int (*prop_updated) (struct _AdecModule *module, const struct aud_module_property *prop);
    struct aud_mutex prop_access_lock;

    ADEC_RESULT (*set_buffer)(
        struct _AdecModule *_module,
        int _portNum,
        void *_buffer);

    void* (*get_buffer)(
        struct _AdecModule *_module,
        int _portNum);

    ADEC_RESULT (*process)(
        struct _AdecModule *_module);

    ADEC_RESULT (*cmd)(
        void *_module,
        int _cmd,
        struct _ImcSenderInfo *_sender,
        void *_param,
        int _paramLen);

    ADEC_RESULT (*event)(
        struct _AdecModule *module,
        enum _ADEC_EVENT_T event,
        void *_param);

    // cleanup resources that is allocated at struct _ModuleRegister::initializer()
    void (*cleanup)(struct _AdecModule *_module);
    void (*terminator)(
        void *_module);

    void *module_specific;

    DebugModuleProcessing_T check_bps;

#define MODULE_SCHEDULE_BY_EVENT        1

    struct link sched_link;
#if (ADEC_OPT_CODE == CODE_USER)
    volatile int about_to_schedule;
#endif

    ADEC_RESULT last_result;
    ADEC_RESULT result_count[ADEC_ERR_MAX];
    ADEC_RESULT result_count_unknown;
    unsigned int result_processed_time[ADEC_ERR_MAX];

#define ADEC_CNST_MODULE_NAME_LENGTH        15
    char                module_name[ADEC_CNST_MODULE_NAME_LENGTH+1];
} __attribute__ ((aligned (8)));
typedef struct _AdecModule AdecModule;
// Module specific poisters are initialized by &AdecModule[1] and it should be
// aligned by 64bits.


#endif
