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

#ifndef __CODEC_LOG_H__
#define __CODEC_LOG_H__

#define LOG_BUFF_SIZE        400
#define __F                  __FUNCTION__
#define __L                  __LINE__

extern unsigned int g_uiCodecLogPrintCtrlFlag;

#ifdef _XTENSA
#define __PRINT_LOG_USING_CB(__FN_PTR,__LOG_LEVEL,__LOG_BUFF,...) \
do{ \
    snprintf((char*)__LOG_BUFF, (LOG_BUFF_SIZE - 2), ##__VA_ARGS__); \
    __LOG_BUFF[LOG_BUFF_SIZE - 1] = '\0'; \
    if(__FN_PTR) \
        __FN_PTR(__LOG_LEVEL, __LOG_BUFF); \
} while(0);

#define __FRAME_MSG(__LOG_LEVEL, __FMT,...) \
do{ \
    if(g_uiCodecLogPrintCtrlFlag) \
        if(p_log_handle) \
            __PRINT_LOG_USING_CB( \
            p_log_handle->print_cb_fn, __LOG_LEVEL, \
            p_log_handle->ac_log_buff, __FMT, ##__VA_ARGS__) \
}while(0)
#else
#define __FRAME_MSG(__LOG_LEVEL,...)  do{fprintf(stderr,##__VA_ARGS__);} while(0)
#endif /* _XTENSA */

typedef enum
{
    CODEC_LOG_INFO = 0,
    CODEC_LOG_DEBUG,
    CODEC_LOG_WARN,
    CODEC_LOG_ERROR
} CODEC_LOG_ERROR_LEVELS;

typedef void (*print_func_cb)(CODEC_LOG_ERROR_LEVELS log_level, char *pbuff);

typedef struct _CODEC_LOG
{
    char ac_log_buff[LOG_BUFF_SIZE];    /* This should be moved to a *.c file later to avoid unnecessary memory usage */
    int i_log_control_flag;             /* 1 - call fun ptr to print log / 0 - dont call */
    print_func_cb print_cb_fn;          /* set function pointer to print log using call back */
} CODEC_LOG_HANDLE;

#define LOG_MAT_INFO(__FMT,...)       __FRAME_MSG(CODEC_LOG_INFO, "[MAT][Info][%s : %d]"__FMT, __F, __L, ##__VA_ARGS__)
#define LOG_MAT_DBG(__FMT,...)        __FRAME_MSG(CODEC_LOG_DEBUG, "[MAT][Dbg][%s : %d]"__FMT, __F, __L, ##__VA_ARGS__)
#define LOG_MAT_WARN(__FMT,...)       __FRAME_MSG(CODEC_LOG_WARN, "[MAT][Warn][%s : %d]"__FMT, __F, __L, ##__VA_ARGS__)
#define LOG_MAT_ERR(__FMT,...)        __FRAME_MSG(CODEC_LOG_ERROR, "[MAT][Err][%s : %d]"__FMT, __F, __L, ##__VA_ARGS__)

#define LOG_DTHD_INFO(__FMT,...)       __FRAME_MSG(CODEC_LOG_INFO, "[DTHD][Info][%s : %d]"__FMT, __F, __L, ##__VA_ARGS__)
#define LOG_DTHD_DBG(__FMT,...)        __FRAME_MSG(CODEC_LOG_DEBUG, "[DTHD][Dbg][%s : %d]"__FMT, __F, __L, ##__VA_ARGS__)
#define LOG_DTHD_WARN(__FMT,...)       __FRAME_MSG(CODEC_LOG_WARN, "[DTHD][Warn][%s : %d]"__FMT, __F, __L, ##__VA_ARGS__)
#define LOG_DTHD_ERR(__FMT,...)        __FRAME_MSG(CODEC_LOG_ERROR, "[DTHD][Err][%s : %d]"__FMT, __F, __L, ##__VA_ARGS__)

#define LOG_OAR_INFO(__FMT,...)       __FRAME_MSG(CODEC_LOG_INFO, "[OAR][Info][%s : %d]"__FMT, __F, __L, ##__VA_ARGS__)
#define LOG_OAR_DBG(__FMT,...)        __FRAME_MSG(CODEC_LOG_DEBUG, "[OAR][Dbg][%s : %d]"__FMT, __F, __L, ##__VA_ARGS__)
#define LOG_OAR_WARN(__FMT,...)       __FRAME_MSG(CODEC_LOG_WARN, "[OAR][Warn][%s : %d]"__FMT, __F, __L, ##__VA_ARGS__)
#define LOG_OAR_ERR(__FMT,...)        __FRAME_MSG(CODEC_LOG_ERROR, "[OAR][Err][%s : %d]"__FMT, __F, __L, ##__VA_ARGS__)

#endif /* __CODEC_LOG_H__ */

