/*
 * Copyright (c) 2019 by SIC Lab. LG Electronics Inc.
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

#ifndef _MODULE_UID_H_
#define _MODULE_UID_H_

#define AUD_MODID_PROC(uid)             (((uid)>>24)&0xff)
#define AUD_MODID_MODIMPL(uid)          (((uid)>>16)&0xff)
#define AUD_MODID_MODINDEX(uid)         (((uid)>> 0)&0xffff)

#ifndef AUD_MODID_UID
#define AUD_MODID_UID(proc,impl,index)  ((proc)<<24|(impl<<16)|(index))
#endif

#define AUD_MODID_PROC_MIN              0x10
#define AUD_MODID_PROC_MAX              0xff
#define AUD_MODID_MODIMPL_MAX           0xff
#define AUD_MODID_INDEX_MAX             0xefff

#ifndef AUD_MODID_REGISTRY
#define AUD_MODID_REGISTRY(proc)        AUD_MODID_UID(proc,0,1)
#endif
#define AUD_MODID_CONNECTOR(proc)       AUD_MODID_UID(proc,0,2)

#define AUD_MODID_INTERNAL_BASE         0xf000
#define AUD_MODID_INTERNAL_NUM          0x0fff
#define AUD_MODID_INTERNAL_MAX          (AUD_MODID_INTERNAL_BASE + AUD_MODID_INTERNAL_NUM)

#endif
