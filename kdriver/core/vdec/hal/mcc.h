/* ****************************************************************************************
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 1998-2010 by LG Electronics Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version 2
 * as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 * *****************************************************************************************/

#ifndef _MCC_HAL_API_H_
#define _MCC_HAL_API_H_

#include <linux/types.h>
#include "hal/vdec_base.h"

void mcc_hal_init(void);
void mcc_hal_deinit(void);

bool mcc_hal_set_config(unsigned int vn, user_type ut, bool on);
void mcc_hal_invalidate(unsigned int vn, user_type ut);

#endif // endif of _MCC_HAL_API_H_
