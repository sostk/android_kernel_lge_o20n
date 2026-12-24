/******************************************************************************
*   TV LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
*   Copyright(c) 2019 by LG Electronics Inc.
*
*   All rights reserved. No part of this work may be reproduced, stored in a
*   retrieval system, or transmitted by any means without prior written
*   permission of LG Electronics Inc.
*****************************************************************************/

#ifndef _FB_EXT_H
#define _FB_EXT_H

#include <linux/linuxtv-ext-ver.h>
#include <linux/types.h>

#define LINUXTV_FB_EXT_VER_SUBMISSION (1)

/* ioctls
   0x46 is 'F'                                                          */
#define FBEXTIO_PUT_DISPLAYPOSITION 0x46e01
#define FBEXTIO_PUT_DISPLAYVISIBLE 0x46e02
#define FBEXTIO_PUT_DISPLAYREGION 0x46e03

struct fb_ext_displayposition {
    __u32 x;
    __u32 y;
};

struct fb_ext_displayvisible {
    __u8 visible;   //** 0 = unvisible, otherwise = visible
};

struct fb_ext_displayregion {
    __u32 x;
    __u32 y;
    __u32 width;
    __u32 height;
};

/* example code:
int handle_fb_ext()
{
    int fd = open("/dev/fb1");

    // change position
    fb_ext_displayposition position = {100, 100};
    ioctl(fd, FBEXTIO_PUT_DISPLAYPOSITION, &position);

    // set visibility
    fb_ext_displayvisible vis = {.visible = 0};
    ioctl(fd, FBEXTIO_PUT_DISPLAYVISIBLE, &vis);

    // set region
    fb_ext_displayregion region = {0, 0, 1024, 960};
    ioctl(fd, FBEXTIO_PUT_DISPLAYREGION, &region);
}
*/
#endif
