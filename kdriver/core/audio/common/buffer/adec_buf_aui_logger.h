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

#ifndef __ADEC_BUF_AUI_LOGGER_H__
#define __ADEC_BUF_AUI_LOGGER_H__

#include "adec_au_info.h"

#ifdef _OUT_
#undef _OUT_
#endif

#ifdef _IN_OUT_
#undef _IN_OUT_
#endif

#define _OUT_
#define _IN_OUT_

int AuiLogger_GetStructSize(int _aui_cnt);
int AuiLogger_CreateAuiLogger(int _aui_cnt,
                              void *_logger);
int AuiLogger_Init(void *_logger);
int AuiLogger_GetAuiCount(void *_logger);
int AuiLogger_InsertAui(void *_logger,
                        ADEC_AU_INFO_T *_aui,
                        int _offset);
int AuiLogger_AppendData(void *_logger,
                         int _data_legnth);
/**
 * @return Actual flushed data length successfully
 */
int AuiLogger_FlushData(void *_logger,
                        int _data_length);
int AuiLogger_GetCurrentAui(void *_logger,
                            _OUT_ ADEC_AU_INFO_T *_aui,
                            _OUT_ int *_offset);
/**
 * @param index < 0 : index from the last
 *          If -1, then last index.
 * @param index otherwise : index from the start
 */
int AuiLogger_GetAui(void *_logger,
                     int index,
                     _OUT_ ADEC_AU_INFO_T *_aui,
                     _OUT_ int *_offset);

unsigned int AuiLogger_GetRemainSize (void *_logger);

#endif
