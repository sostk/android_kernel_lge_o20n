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

#ifndef _ADEC_BUF_REG_API_H_
#define _ADEC_BUF_REG_API_H_

#include "common/adec_config.h"
#include "common/adec_reg_api.h"

#define BUF_REG_READ_WRITE_OFFSET(_BASE_, _VAL_)
#define BUF_REG_READ_READ_OFFSET(_BASE_, _VAL_)
#define BUF_REG_READ_WRITE_INDEX(_BASE_, _VAL_)
#define BUF_REG_READ_READ_INDEX(_BASE_, _VAL_)
#define BUF_REG_READ_IS_ALLOCATED(_BASE_, _VAL_)

#define BUF_REG_WRITE_WRITE_OFFSET(_BASE_, _VAL_)
#define BUF_REG_WRITE_READ_OFFSET(_BASE_, _VAL_)
#define BUF_REG_WRITE_WRITE_INDEX(_BASE_, _VAL_)
#define BUF_REG_WRITE_READ_INDEX(_BASE_, _VAL_)
#define BUF_REG_WRITE_IS_ALLOCATED(_BASE_, _VAL_)


#define READ_WRITE_INDEX()      BUF_REG_READ_WRITE_INDEX(intBuf->regBase,intBuf->status.writeIndex)
#define READ_READ_INDEX()       BUF_REG_READ_READ_INDEX(intBuf->regBase,intBuf->status.readIndex)
#define READ_IS_ALLOCATED()     BUF_REG_READ_IS_ALLOCATED(intBuf->regBase,intBuf->status.indexAllocated)
#define READ_WRITE_OFFSET()     BUF_REG_READ_WRITE_OFFSET(intBuf->regBase,intBuf->status.writeOffset)
#define READ_READ_OFFSET()      BUF_REG_READ_READ_OFFSET(intBuf->regBase,intBuf->status.readOffset)

#define WRITE_WRITE_INDEX()     BUF_REG_WRITE_WRITE_INDEX(intBuf->regBase,intBuf->status.writeIndex)
#define WRITE_READ_INDEX()      BUF_REG_WRITE_READ_INDEX(intBuf->regBase,intBuf->status.readIndex)
#define WRITE_IS_ALLOCATED()    BUF_REG_WRITE_IS_ALLOCATED(intBuf->regBase,intBuf->status.indexAllocated)
#define WRITE_WRITE_OFFSET()    BUF_REG_WRITE_WRITE_OFFSET(intBuf->regBase,intBuf->status.writeOffset)
#define WRITE_READ_OFFSET()     BUF_REG_WRITE_READ_OFFSET(intBuf->regBase,intBuf->status.readOffset)

#define READ_TOTAL_READ()
#define WRITE_TOTAL_READ()
#define READ_TOTAL_WRITE()
#define WRITE_TOTAL_WRITE()


#endif
