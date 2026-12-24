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

#include "buffer/adec_buf.h"

#include "common/log.h"

#define trace(fmt,args...)      logm_trace(aud,fmt,##args)
#define debug(fmt,args...)      logm_debug(aud,fmt,##args)
#define info(fmt,args...)       logm_info(aud,fmt,##args)
#define noti(fmt,args...)       logm_noti(aud,fmt,##args)
#define error(fmt,args...)      logm_error(aud,fmt,##args)

void BufDbg_AssertBreak (void)
{
    static int i = 0;
    i++;
}

static void modlink (struct _AdecModuleLink *link)
{
    noti ("  link %p\n", link);
    if (link)
    {
        noti ("ext_addr %08x\n", link->ext_addr);
        noti ("  module %p\n", link->module);
        if (link->module)
        {
            noti ("       id 0x%x\n", link->module->module_id);
            noti ("     name %s\n", link->module->module_name);
        }
        noti ("    port 0x%x\n", link->port);
    }
}

void BufDbg_Dump (ADEC_BUF_T * buf)
{
    if (!buf)
    {
        noti ("null buf\n");
        return;
    }

    noti ("   buf: %p\n", buf);
    noti ("offset: %x\n", buf->offset);
    noti ("  data: %p\n", buf->data);
    noti ("combuf: %p\n", buf->commonBuf);
    noti ("input link\n");
    modlink (&buf->input);
    noti ("output link\n");
    modlink (&buf->output);
    if (buf->commonBuf)
    {
        noti ("Mindex: %d\n", buf->commonBuf->maxIndex);
        noti (" Msize: %d\n", buf->commonBuf->maxSize);
        noti ("access: %d\n", buf->commonBuf->accessSize);
    }
    noti ("    wo: %d\n", buf->status.writeOffset);
    noti ("    ro: %d\n", buf->status.readOffset);
    noti ("    wi: %d\n", buf->status.writeIndex);
    noti ("    ri: %d\n", buf->status.readIndex);
    noti ("    ia: %d\n", buf->status.indexAllocated);
}
