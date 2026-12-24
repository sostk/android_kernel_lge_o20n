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

#include "adec_common.h"
#include "adec_debug_index.h"

static const char *gDebugIndexName[ADEC_DBG_INDEX_MAX] = {
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_NOT_DEF], "_______"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_ASSERT], "ASSERT"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_IPC], "IPC"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_IMC], "IMC"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_BUFFER], "BUFFER"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_SCHEDULER], "SCHED"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_PROFILER], "PROF"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_MANAGER], "MAN"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_REFORMATTER], "REFORM"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_DEC], "DEC"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_ENC], "ENC"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_PDEC], "PDEC"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_INPUT], "INPUT"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_MIXER], "MIXER"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_LIP], "LIP"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_SE], "SE"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_SRC], "SRC"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_INPUTCTRL], "INPUTCTRL"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_OUTCTRL], "OUTCTRL"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_ETC], "ETC"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_BUF_MOR], "BUF_MOR"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_MODULE_MOR], "MODULE_MOR"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_DTORATE], "DTO_RATE"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_SOLA], "SOLA"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_CTRLSRC], "CTRLSRC"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_NOTI], "NOTI"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_CMD_TIME], "CMD_TIME"),
    __ADEC_FILED_INIT ([ADEC_DBG_INDEX_AAD], "AAD"),
    //__ADEC_FILED_INIT([ADEC_DBG_INDEX_MEM],     "MEM"),
};

const char *DbgIndex_GetIndexName (ADEC_DBG_INDEX _index)
{
    if (_index >= ADEC_DBG_INDEX_MAX || _index < 0)
    {
        return "";
    }

    return gDebugIndexName[_index];
}
