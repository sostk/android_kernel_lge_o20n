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


/**
 *  @file adec_error.c
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-03-15
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC_COMMON
 *  @{
 */

#include "adec_common.h"


static const char *gAdecErrString[ADEC_ERR_MAX] = {
    "No Error",
#ifdef ADEC_ERR_DEF
#undef ADEC_ERR_DEF
#endif
#define ADEC_ERR_DEF(_TYPE_NAME,_ERR_STR) _ERR_STR,
#include "adec_error_def.h"
#undef ADEC_ERR_DEF
};


void ADEC_PrintError (ADEC_RESULT _errorType)
{
    if (_errorType < 0 || _errorType >= ADEC_ERR_MAX)
    {
        return;
    }

    ADEC_DBG_ERR (ADEC_DBG_INDEX_ASSERT, "%s\n", gAdecErrString[_errorType]);
}

const char *ADEC_GetErrorString (ADEC_RESULT _errorType)
{
    if (_errorType >= 0 && _errorType < ADEC_ERR_MAX)
    {
        return gAdecErrString[_errorType];
    }
    return "Unknown Error Code";
}

/** @} */
