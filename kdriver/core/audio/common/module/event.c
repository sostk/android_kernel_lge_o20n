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


#include "common/adec_log.h"
#include "module/adec_module.h"
#include "buffer/adec_buf.h"
#include "buffer/event.h"

#if 1
#define trace(fmt,args...)      ADEC_DBG(ADEC_DBG_INDEX_MANAGER, fmt, ##args)
#define debug(fmt,args...)      ADEC_DBG_LOW(ADEC_DBG_INDEX_MANAGER, fmt, ##args)
#define info(fmt,args...)       ADEC_DBG_WARN(ADEC_DBG_INDEX_MANAGER, fmt, ##args)
#else
#define trace(fmt,args...)      do{}while(0)
#define debug(fmt,args...)      do{}while(0)
#define info(fmt,args...)       do{}while(0)
#endif
#define warn(fmt,args...)       ADEC_DBG_WARN(ADEC_DBG_INDEX_MANAGER, fmt, ##args)
#define error(fmt,args...)      ADEC_DBG_ERR(ADEC_DBG_INDEX_MANAGER, fmt, ##args)

ADEC_RESULT ModuleEvent_Propagate (struct _AdecModule *module, ADEC_EVENT_T event, void *_param)
{
    ADEC_BUF_T *buf;
    int port;

    if (ADEC_EVENT_DIRECTION (event) == ADEC_EVENT_UPWARD)
    {
        for (port = 0; port < module->num_of_input; port++)
        {
            buf = module->get_buffer (module, MOD_IN_PORT (port));
            if (!buf->event)
            {
                continue;
            }

            buf->event (event, _param, buf);
        }
    }
    else
    {
        for (port = 0; port < module->num_of_input; port++)
        {
            buf = module->get_buffer (module, MOD_OUT_PORT (port));
            if (!buf->event)
            {
                continue;
            }

            buf->event (event, _param, buf);
        }
    }

    return ADEC_ERR_NONE;
}

ADEC_RESULT ModuleEvent_Handle (struct _AdecModule * module, ADEC_EVENT_T event, void *_param)
{
    if (module->event)
        return module->event (module, event, _param);

    return ModuleEvent_Propagate (module, event, _param);
}
