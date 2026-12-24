/*
*  Copyright (c) 2016 MediaTek Inc.
*
*  This program is free software; you can redistribute it and/or modify
*  it under the terms of the GNU General Public License version 2 as
*  published by the Free Software Foundation.
*
*  This program is distributed in the hope that it will be useful,
*  but WITHOUT ANY WARRANTY; without even the implied warranty of
*  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
*  GNU General Public License for more details.
*/

#include <net/sock.h> 
#include <linux/netlink.h>

#include "btmtk_usb_main.h"
#include "btmtk_usb_netlink.h"

/**
 * Definition
 */
#define NETLINK_USER 29 // MAX_LINKS 32

/**
 * Type Definitions
 */
typedef struct btmtk_nl_state_t {
    int btmtk_nl_usb_state;
    int btmtk_nl_fops_state;
} btmtk_nl_state_t;

/**
 * Global variable
 */
struct sock *btmtk_nl_sk = NULL;
int btmtk_nl_pid = -1;

/**
 * Internal variable
 */
static btmtk_nl_state_t btmtk_nl_state;
static u8 btmtk_nl_btmngr[] = {'b', 't', 'm', 'n', 'g', 'r'};

/**
 * Function prototype
 */
static void btmtk_nl_recv_msg(struct sk_buff *skb);

static void btmtk_nl_recv_msg(struct sk_buff *skb)
{
    //BTUSB_INFO("%s", __func__);

    struct nlmsghdr *nlh = NULL;

    nlh = (struct nlmsghdr *)skb->data;

    if (nlh == NULL)
    {
        BTUSB_ERR("%s: nlh is NULL", __func__);
        return;
    }

    if (nlmsg_data(nlh) == NULL)
    {
        BTUSB_ERR("%s: nlmsg_data(nlh) is NULL", __func__);
        return;
    }

    //BTUSB_INFO("%s: received msg payload:%s", __func__, (char *)nlmsg_data(nlh));

    if (memcmp(btmtk_nl_btmngr, (unsigned char *)nlmsg_data(nlh), sizeof(btmtk_nl_btmngr)) == 0)
    {
        btmtk_nl_pid = nlh->nlmsg_pid; /*pid of sending process */
        BTUSB_INFO("%s: btmngr(%d) is linked!!", __func__, btmtk_nl_pid);
        btmtk_nl_unicast(btmtk_nl_state.btmtk_nl_usb_state, btmtk_nl_state.btmtk_nl_fops_state);
    }
}

void btmtk_nl_init(void)
{
    struct netlink_kernel_cfg cfg = {
        .input = btmtk_nl_recv_msg,
    };

    UNUSED(btmtk_usb_table);    /* clear warning */

    BTUSB_INFO("%s", __func__);

    btmtk_nl_state.btmtk_nl_usb_state = BTMTK_USB_STATE_UNKNOWN;
    btmtk_nl_state.btmtk_nl_fops_state = BTMTK_FOPS_STATE_UNKNOWN;

    btmtk_nl_sk = netlink_kernel_create(&init_net, NETLINK_USER, &cfg);
    if (!btmtk_nl_sk)
    {
        BTUSB_ERR("%s: Error creating socket", __func__);
    }
}

void btmtk_nl_exit(void)
{
    netlink_kernel_release(btmtk_nl_sk);
}

void btmtk_nl_unicast(int usb_state, int fops_state)
{
    btmtk_nl_state.btmtk_nl_usb_state = usb_state;
    btmtk_nl_state.btmtk_nl_fops_state = fops_state;

    if (btmtk_nl_sk != NULL)
    {
        if (btmtk_nl_pid != -1)
        {
            struct nlmsghdr *nlh = NULL;
            struct sk_buff *skb_out;
            int res;

            BTUSB_INFO("%s: Send usb state(%d), fops state(%d)", __func__, usb_state, fops_state);

            skb_out = nlmsg_new(sizeof(btmtk_nl_state), 0);
            if (!skb_out)
            {
                BTUSB_ERR("%s: Failed to allocate new skb", __func__);
                return;
            }

            nlh = nlmsg_put(skb_out, 0, 0, NLMSG_DONE, sizeof(btmtk_nl_state), 0);
            NETLINK_CB(skb_out).dst_group = 0; /* not in mcast group */
            memcpy(nlmsg_data(nlh), &btmtk_nl_state, sizeof(btmtk_nl_state));

            res = nlmsg_unicast(btmtk_nl_sk, skb_out, btmtk_nl_pid);
            if (res < 0)
                BTUSB_ERR("%s: Error while sending bak to user", __func__);
        }
    }
}
