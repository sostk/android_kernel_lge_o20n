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

#ifndef _COMMON_MODULE_STARTER_H_
#define _COMMON_MODULE_STARTER_H_

#include "common/link.h"

struct _ADEC_BUF_T;
struct aud_thread;
struct aud_starter;
struct aud_port;

struct aud_starter *aud_starter_new (struct _ADEC_BUF_T *lbuf,
        const char *name_fmt, ...);
void aud_starter_trigger (struct aud_starter *starter);
void aud_starter_stop (struct aud_starter *s);
void aud_starter_add (struct aud_starter *starter, struct link* port) __attribute__((deprecated));
void aud_starter_add_port (struct aud_starter *s, struct aud_port *port);
void aud_starter_del_port (struct aud_starter *s, struct aud_port *port);
struct _ADEC_BUF_T *aud_starter_get_lbuf (struct aud_starter *s);
void aud_starter_del (struct aud_starter *starter);

#endif
