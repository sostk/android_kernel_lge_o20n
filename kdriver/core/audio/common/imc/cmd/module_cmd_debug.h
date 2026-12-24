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

#ifndef __MODULE_CMD_BUF_MONITOR_H__
#define __MODULE_CMD_BUF_MONITOR_H__

#include "imc/adec_imc_cmd.h"

#define DBG_CMD_BUF_REPORT          ADEC_CMD_SIMP(ADEC_CMD_MOD_ID(CMD_DEBUG, 0x0B))
#define DBG_CMD_SYS_DELAY_REPORT    ADEC_CMD_SIMP(ADEC_CMD_MOD_ID(CMD_DEBUG, 0x0D))
#define DBG_CMD_PROF_REPORT         ADEC_CMD_SIMP(ADEC_CMD_MOD_ID(CMD_DEBUG, 0x0F))
#define DBG_CMD_ALLOC_SIZE          ADEC_CMD_SIMP(ADEC_CMD_MOD_ID(CMD_DEBUG, 0xA0))
#define DBG_CMD_ALLOC_LIST          ADEC_CMD_SIMP(ADEC_CMD_MOD_ID(CMD_DEBUG, 0xA1))
#define DBG_CMD_CHECK_MEM           ADEC_CMD_SIMP(ADEC_CMD_MOD_ID(CMD_DEBUG, 0xC0))
#define DBG_CMD_MMR_REPORT          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DEBUG, 0xC1),DbgCmdMmrReport)
#define DBG_CMD_WRITE_MMR           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DEBUG, 0xC2),DbgCmdWriteMmr)
#define DBG_CMD_RESET_ALL_PROCESS_CNT   ADEC_CMD_SIMP(ADEC_CMD_MOD_ID(CMD_DEBUG, 0xC3))
#define DBG_CMD_REPORT_ALL_PROCESS_CNT  ADEC_CMD_SIMP(ADEC_CMD_MOD_ID(CMD_DEBUG, 0xC4))
#define DBG_CMD_SCHEDULE_MODULE     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DEBUG, 0xC5),DbgCmdScheduleModule)
#define DBG_CMD_MESSAGE_LEVEL       ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DEBUG, 0xC6),DbgCmdMessageLevel)
#define DBG_CMD_BUF_INDEX_REPORT    ADEC_CMD_SIMP(ADEC_CMD_MOD_ID(CMD_DEBUG, 0xC7))
#define DBG_CMD_PROF_RESULT_REPORT    ADEC_CMD_SIMP(ADEC_CMD_MOD_ID(CMD_DEBUG, 0xC8))
#define DBG_CMD_CALL_FUNCTION       ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DEBUG, 0xC9),DbgCmdCallFunction)

/**
 * MMR 주소 정의한 구조체.
 */
typedef struct _DbgCmdMmrReport
{
    unsigned int addr;          ///< 0 ~ 0xf000   0x4fff를 제외한 하위 주소
}DbgCmdMmrReport;


/**
 * MMR에 cpu 에서 값을 적는다.
 */
typedef struct _DbgCmdWriteMmr
{
    unsigned int addr;          ///< 0x0000 ~ 0xf000   0x4fffoooo 에서 0x4fff 를 제외한 하위 주소
    unsigned int value;         ///< register value
}DbgCmdWriteMmr;


typedef struct _DbgCmdScheduleModule
{
    int module_id;
    int schedule_mark;
}DbgCmdScheduleModule;


typedef struct _DbgCmdMessageLevel
{
    int level;
    char name[32];
}DbgCmdMessageLevel;


typedef struct _DbgCmdCallFunction
{
    enum
    {
        call_type_arg_int,
        call_type_arg_string,
        call_type_function,
        call_type_functionv,
    } type;

    char str[32];
}DbgCmdCallFunction;


#endif
