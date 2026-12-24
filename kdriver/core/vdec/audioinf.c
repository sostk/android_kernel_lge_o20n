/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2013 by LG Electronics Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <linux/kernel.h>

#include "vds/pts_drv.h"

#include "audioinf.h"

#define LOG_NAME vdec_audioinf
#include "log.h"

#if defined(__XTENSA__)
#define HAVE_AUDIO_IPC
#endif

#if defined(HAVE_AUDIO_IPC)
#include "ipc/ipc_vdec.h"
#include "ipc/call.h"
extern struct ipc *vdec_ipc;
#endif

int audioinf_set_basetime(int port, uint64_t base_stc, uint64_t base_pts)
{
	if (port < 0) {
		log_warning("wrong audio port %d\n", port);
		return -1;
	}

	{
#if defined(HAVE_AUDIO_IPC)
		ipc_send_noirq(vdec_ipc, ipc_vdec_type_audioinf_set_basetime_stc, 0,
					   port, base_stc & 0xffffffff, NULL);
		ipc_send(vdec_ipc, ipc_vdec_type_audioinf_set_basetime_pts, 0, port,
				 base_pts & 0xffffffff, NULL);
#endif
	}

	log_noti("audio%d, set basetime. "
			 "basestc: 0x%08llx, basepts: 0x%08llx\n",
			 port, base_stc, base_pts);

	return 0;
}

int audioinf_get_basetime(int port, uint32_t *base_stc, uint32_t *base_pts)
{
	int ret = -1;

	if (port < 0) {
		log_warning("wrong audio port %d\n", port);
		return -1;
	}

	log_noti("audio%d, get basetime...\n", port);

	{
#if defined(HAVE_AUDIO_IPC)
		uint32_t args[4] = {
			0,
		};
		int call_ret;

		args[0] = port;
		call_ret = ipc_call(vdec_ipc, 0, ipc_audioinf_get_basetime, args,
							sizeof(args),
							IPC_CALL_DATA_DIR_WR | IPC_CALL_DATA_DIR_RD, &ret);
		if (call_ret < 0) {
			log_warning("call failed. %d\n", call_ret);
			ret = call_ret;
		} else {
			*base_stc = args[2];
			*base_pts = args[3];

			ret = 0;
		}
#endif
	}

	if (ret >= 0)
		log_noti("audio%d, get basetime. "
				 "basestc: 0x%08u, basepts: 0x%08u\n",
				 port, *base_stc, *base_pts);
	else
		log_warning("audio%d, cannot get basetime\n", port);

	return ret;
}

int audioinf_playto(int port, uint64_t pts)
{
	if (port < 0) {
		log_warning("wrong audio port %d\n", port);
		return -1;
	}

	{
#if defined(HAVE_AUDIO_IPC)
		ipc_send(vdec_ipc, ipc_vdec_type_audioinf_playto, 0, port,
				 pts & 0xffffffff, NULL);
#endif
	}

	log_noti("audio%d play to 0x%08llx\n", port, pts);

	return 0;
}
