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



/**
 *  @file adec_debug_index.h
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-03-28
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC
 *  @{
 */


/******************************************************************************
  Header File Guarder
 ******************************************************************************/
#ifndef __ADEC_DEBUG_INDEX_H__
#define __ADEC_DEBUG_INDEX_H__

typedef enum ADEC_DBG_INDEX
{
    ADEC_DBG_INDEX_NOT_DEF,
    ADEC_DBG_INDEX_ASSERT,
    ADEC_DBG_INDEX_IPC,
    ADEC_DBG_INDEX_IMC,
    ADEC_DBG_INDEX_BUFFER,
    ADEC_DBG_INDEX_SCHEDULER,
    ADEC_DBG_INDEX_PROFILER,
    ADEC_DBG_INDEX_MANAGER,
    ADEC_DBG_INDEX_REFORMATTER,
    ADEC_DBG_INDEX_DEC,
    ADEC_DBG_INDEX_ENC,
    ADEC_DBG_INDEX_PDEC,
    ADEC_DBG_INDEX_INPUT,
    ADEC_DBG_INDEX_MIXER,
    ADEC_DBG_INDEX_LIP,
    ADEC_DBG_INDEX_SE,
    ADEC_DBG_INDEX_SRC,
    ADEC_DBG_INDEX_INPUTCTRL,
    ADEC_DBG_INDEX_OUTCTRL,
    ADEC_DBG_INDEX_ETC,
    ADEC_DBG_INDEX_BUF_MOR,
    ADEC_DBG_INDEX_MODULE_MOR,
    ADEC_DBG_INDEX_DTORATE,
    ADEC_DBG_INDEX_SOLA,
    ADEC_DBG_INDEX_CTRLSRC,
    ADEC_DBG_INDEX_NOTI,
    ADEC_DBG_INDEX_CMD_TIME,
    ADEC_DBG_INDEX_AAD,
    ADEC_DBG_INDEX_MAX,
    ADEC_DBG_INDEX_MEM = ADEC_DBG_INDEX_MODULE_MOR,
}ADEC_DBG_INDEX;

const char *DbgIndex_GetIndexName(ADEC_DBG_INDEX _index);

#endif //__ADEC_DEBUG_INDEX_H__
/** @} */
