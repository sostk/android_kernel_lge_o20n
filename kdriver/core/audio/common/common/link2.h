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

#ifndef _AUDIO_LINK2_H_
#define _AUDIO_LINK2_H_

#include "common/link.h"
#include "os/wrapper.h"

struct aud_link_root
{
    struct link nodes;
    struct aud_mutex lock;
    int last_id;
    unsigned int node_count;
};

struct aud_link_node
{
    /* linked at aud_link_root::nodes */
    struct link root_link;
    struct aud_mutex lock;

    struct aud_link_root *root;
    void *data;
    int id;
};

void aud_link_root_init (struct aud_link_root *root);
#define aud_link_root_empty(root)       link_empty(&(root)->nodes)

void aud_link_node_init (struct aud_link_node *node, void *data);
#define aud_link_node_lock(node)        aud_mutex_lock(&((node)->lock))
#define aud_link_node_unlock(node)      aud_mutex_unlock(&((node)->lock))

int aud_link_add (struct aud_link_root *root, struct aud_link_node *node);
int aud_link_add_tail (struct aud_link_root *root, struct aud_link_node *node);

/* aud_link_del(), aud_link_del_locked() will delete link from root */
int aud_link_del_locked (struct aud_link_node *node);
int aud_link_del (struct aud_link_node *node);

#define aud_link_node_count(root)       ((root)->node_count)

/* return value of callback()
 *  return == 0 : go on next node
 *  return  > 0 : stop loop
 *  return  < 0 : stop loop
 *
 * aud_link_foreach_node() returns last return value of callback()
 *
 * callback() will be called with lock(node->lock). callback() should call
 * aud_link_node_unlock() after use.
 */
int aud_link_foreach_node (struct aud_link_root *root, void *arg, int (*callback) (void *arg, void *node_data));

/* return locked (p) with valid (p) if (exp) true. or, return NULL with (p) = NULL; */
#define aud_link_get(r,p,exp)           ({ \
        struct aud_link_node *node; \
        aud_mutex_lock (&(r)->lock); \
        (p) = NULL; \
        for_each_link_entry (node, &(r)->nodes, root_link) \
        { \
            (p) = node->data; \
            if (exp) \
            { \
                aud_mutex_lock (&node->lock); \
                break; \
            } \
            (p) = NULL; \
        } \
        aud_mutex_unlock (&(r)->lock); \
        (p); \
        })

/* Safe to delete a node from root with aud_link_del_locked() */
#define aud_link_foreach(root,priv) { \
    struct aud_link_node *node; \
    struct link *next; \
    aud_mutex_lock (&(root)->lock); \
    for(node = link_container(typeof(*node), root_link, (root)->nodes.next), next = node->root_link.next; \
            (&(node->root_link) != &(root)->nodes) && (((priv) = node->data) || 1); \
            node = link_container(typeof(*node), root_link, next), next = node->root_link.next)

#define aud_link_foreach_end(root) \
    aud_mutex_unlock (&(root)->lock); }

#endif

