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

#ifndef _AUDIO_LINK_H_
#define _AUDIO_LINK_H_

struct link
{
    struct link *prev, *next;
};

#define link_init(link)         ({(link)->prev = (link)->next = (link);})
#define LINK_INITIALIZER(link)  {&(link), &(link),}

static inline void link_add_tail(struct link *root,struct link *item)
{
    if (root->prev == item)
    {
        return;
    }

    /* add item to the end of link */
    item->next = root;
    item->prev = root->prev;
    root->prev->next = item;
    root->prev = item;
}
static inline void link_add(struct link *root,struct link *item)
{
    if (root->prev == item)
    {
        return;
    }

    /* add item to the end of link */
    item->prev = root;
    item->next = root->next;
    root->next->prev = item;
    root->next = item;
}
static inline void link_del(struct link *link)
{
    if (!link->prev)
        return;

    link->prev->next = link->next;
    link->next->prev = link->prev;
}
#define for_each_link(now,link)         for(now=(link)->next; now != (link); now=now->next)
#define for_each_link_safe(now,link,tmp) for(now=(link)->next,tmp=now->next; now != (link); now=tmp, tmp=now->next)

#define link_container(type,member,ptr) (type*)(((long)(ptr))-(long)(&((type *)(0))->member))

#define for_each_link_entry(now,link,member) for(now = link_container(typeof(*now), member, (link)->next); &(now->member) != link; now = link_container(typeof(*now), member, now->member.next))
#define for_each_link_entry_safe(now,link,member,tmp) for(now = link_container(typeof(*now), member, (link)->next),tmp=now->member.next; &(now->member) != link; now = link_container(typeof(*now), member, tmp), tmp=now->member.next)

#define link_empty(link)        ((link) == (link)->next)

/* user should check emptiness */
#define link_first(type,member,root)    link_container(type,member,(root)->next)
#define link_last(type,member,root)     link_container(type,member,(root)->prev)

/* ambiguous name. donot use */
#define each_link_entry(now,link,member) for_each_link_entry(now,link,member)

#endif

