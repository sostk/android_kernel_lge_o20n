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

/** @file
 *
 *  main configuration file for pvr device
 *	pvr device will teach you how to make device driver with new platform.
 *
 *  author		kyungbin.pak
 *  author		modified by ki beom kim (kibeom.kim@lge.com)
 *  version		1.0
 *  date		2010.02.05
 *  note		Additional information.
 *
 *  @addtogroup lg1150_pvr
 *	@{
 */

#include "os_util.h"
#include "pvr_impl.h"

static struct pvr_config config_old = {
	.num_dn = 2,
	.num_up = 2,
	.no_pie = 1,
};
static struct pvr_config config_new = {
	.num_dn = 2,
	.num_up = 2,
	.no_pie = 1,
	.use_shared_mem = true,
};

static struct pvr_config *config;

void pvr_cfg_init(void)
{
	switch (lx_chip()) {
	case LX_CHIP_O22:
		config = &config_new;
		break;
	default:
		config = &config_old;
		break;
	}
}

struct pvr_config *pvr_get_config(void)
{
	return config;
}

/** @} */
