/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _FBDEV_SCREENBUF_H_
#define _FBDEV_SCREENBUF_H_

#include <linux/types.h>

struct dma_buf;

int				FBDEV_ScreenBufAlloc	(size_t size);
struct dma_buf*	FBDEV_ScreenBufGet		(int fd, size_t need, u32* phys);
void			FBDEV_ScreenBufPut		(struct dma_buf* d);
void			FBDEV_ScreenBufShown	(struct dma_buf* d);
int				FBDEV_ScreenBufIsShown	(void);

/* chip/o20: red and blue change places in the display, for pictures in Android's order */
void			FBDEV_O20_CMN_SetRGBA	(int fb_dev_id, int on);

#endif
