/*
 *   DTV LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 *   Copyright(c) 1999 by LG Electronics Inc.
 */

/** @file pvr-ext.h
 *
 *  LGE PVR header file.
 *
 *  @author     Hwachin Lee(hwachin.lee@lge.com)
 *  @version    0.1
 *  @date       2019.2.12
 */

#ifndef _UAPI_DVB_EXT_PVR_H_
#define _UAPI_DVB_EXT_PVR_H_

#include <linux/dvb/dmx.h>
#include <linux/linuxtv-ext-ver.h>

#define PVR_EXT_CID_SETRATE 1
#define PVR_EXT_CID_RESET 2
#define PVR_EXT_CID_CERT 3

#ifndef __user
#define __user
#endif

/*
* PVR struct for PVR_EXT_S_CTL or  PVR_EXT_G_CTL
* @id   PVR control id
* @size If this is 0, value64 is chosen and the data of value64 can be set or
* get.
*       If this is not 0, ptr is chosen and the data of multiyple bytes can be
* set or get.
* @value64 this is the int64 data value.
* @*ptr this is data address of "size" bytes
*
* use union struct for memory alignment
*/
struct pvr_ext_control {
    __u32 id;
    __u32 size;

    union {
        __s64 value64;
        void __user *ptr;
    };
};

/*set parameter to PVR , 0 can be changed. */
#define PVR_EXT_S_CTL _IOW('p', 0, struct pvr_ext_control)

/* get parameter from PVR , 1 can be changed. */
#define PVR_EXT_G_CTL _IOWR('p', 1, struct pvr_ext_control)

#endif /* _UAPI_DVB_EXT_DMX_H_ */
