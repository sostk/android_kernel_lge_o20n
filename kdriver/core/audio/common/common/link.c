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

#include <stdlib.h>

#include "common/link2.h"

#include "common/log.h"
logm_define (com_link, log_level_noti);

#define trace(fmt,args...)      logm_trace(com_link,fmt,##args)
#define debug(fmt,args...)      logm_debug(com_link,fmt,##args)
#define info(fmt,args...)       logm_info(com_link,fmt,##args)
#define noti(fmt,args...)       logm_noti(com_link,fmt,##args)
#define error(fmt,args...)      logm_error(com_link,fmt,##args)


void aud_link_root_init (struct aud_link_root *root)
{
    link_init (&root->nodes);
    aud_mutex_init (&root->lock);
}

void aud_link_node_init (struct aud_link_node *node, void *data)
{
    aud_mutex_init (&node->lock);
    node->data = data;
    node->root = NULL;
}

int aud_link_add (struct aud_link_root *root, struct aud_link_node *node)
{
    aud_mutex_lock (&root->lock);
    link_add (&root->nodes, &node->root_link);
    node->root = root;
    node->id = ++root->last_id;
    root->node_count++;
    aud_mutex_unlock (&root->lock);

    return 0;
}

int aud_link_add_tail (struct aud_link_root *root, struct aud_link_node *node)
{
    aud_mutex_lock (&root->lock);
    link_add_tail (&root->nodes, &node->root_link);
    node->root = root;
    node->id = ++root->last_id;
    root->node_count++;
    aud_mutex_unlock (&root->lock);

    return 0;
}

int aud_link_del_locked (struct aud_link_node *node)
{
    link_del (&node->root_link);
    node->root->node_count--;
    node->root = NULL;

    return 0;
}

int aud_link_del (struct aud_link_node *node)
{
    struct aud_link_root *root;

    root = node->root;
    aud_mutex_lock (&root->lock);
    aud_link_del_locked (node);
    aud_mutex_unlock (&root->lock);

    return 0;
}

/* return locked aud_link_node. caller should call aud_link_node_unlock() */
static struct aud_link_node *search_node (struct aud_link_root *root, int id)
{
    struct aud_link_node *node;

    aud_mutex_lock (&root->lock);
    for_each_link_entry (node, &root->nodes, root_link)
    {
        if (node->id == id)
        {
            aud_mutex_lock (&node->lock);
            aud_mutex_unlock (&root->lock);
            return node;
        }
    }
    aud_mutex_unlock (&root->lock);

    return NULL;
}

/* will _unlock(root->lock) */
static int _foreach_node (struct aud_link_root *root, void *arg, int (*callback) (void *arg,
        void *data), int *ids)
{
    struct aud_link_node *node;
    int i;
    int ids_count;

    i = 0;
    for_each_link_entry (node, &root->nodes, root_link)
    {
        ids[i] = node->id;
        i++;
    }
    ids_count = i;
    if (ids_count != root->node_count)
    {
        error ("?? %d != %d\n", ids_count, root->node_count);
        aud_mutex_unlock (&root->lock);
        return -1;
    }
    aud_mutex_unlock (&root->lock);

    for (i = 0; i < ids_count; i++)
    {
        int ret;

        node = search_node (root, ids[i]);
        if (!node)
            continue;

        ret = callback (arg, node->data);
        if (ret != 0)
            break;
    }

    return 0;
}

int aud_link_foreach_node (struct aud_link_root *root, void *arg, int (*callback) (void *arg,
        void *data))
{
    aud_mutex_lock (&root->lock);

    if (root->node_count > 256)
    {
        int ret;
        int *ids;

        ids = malloc (root->node_count * sizeof (int));
        if (!ids)
        {
            error ("no mem\n");
            aud_mutex_unlock (&root->lock);
            return -1;
        }

        ret = _foreach_node (root, arg, callback, ids);

        free (ids);
        return ret;
    }
    else
    {
        int ids[root->node_count];

        return _foreach_node (root, arg, callback, ids);
    }
}
