/*
 * Copyright (c) 2018 by SIC Lab. LG Electronics Inc.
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

#ifndef _META_BUFFER_DATA_H_
#define _META_BUFFER_DATA_H_

#include "common/link.h"

#define aud_meta_calloc(__SIZE)    ({void *ret; ret=aud_meta_data_new(__SIZE); if(ret) memset(ret, 0, __SIZE); ret; })
#define aud_meta_alloc(__SIZE)     (aud_meta_data_new(__SIZE))
#define aud_meta_free(__PTR)       (aud_meta_data_free( __PTR))

struct aud_meta_object *aud_meta_object_get (struct aud_meta_object *o);
void aud_meta_object_put (struct aud_meta_object *o);

struct aud_meta_data_cache;

/*
 * data
 */
struct aud_meta_data
{
    unsigned int magic;

    struct aud_meta_data_cache *cache;
    struct link cache_link;
    void *return_addr;
    void *return_addr2;

    unsigned char data[0] __attribute__ ((aligned (8)));
};

/* allocate new data with "size" size. */
void *aud_meta_data_new (int size);
void aud_meta_data_free(void *buf);
#endif

