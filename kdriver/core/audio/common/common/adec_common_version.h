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

#ifndef __ADEC_COMMON_VERSION_H__
#define __ADEC_COMMON_VERSION_H__

#include "adec_version.h"

#define ADEC_COMMON_VER_MAJOR       0x4
#define ADEC_COMMON_VER_MINOR       0x5
#define ADEC_COMMON_VER_FIX         0x05
#define ADEC_COMMON_VER_FLAG        (' ')   // ('T') for Test
                                            // ('D') for Debug
                                            // ('G') for google only (not recommended)
                                            // ('N') for NC (not recommended)
                                            // etc...
#define ADEC_COMMON_VER_EXT         0x0     // Extended identifier for special usage

#define ADEC_COMMON_VER         _ADEC_VER_INT(ADEC_COMMON_VER_MAJOR,\
                                              ADEC_COMMON_VER_MINOR,\
                                              ADEC_COMMON_VER_FIX,\
                                              ADEC_COMMON_VER_FLAG,\
                                              ADEC_COMMON_VER_EXT)

#define ADEC_COMMON_VER_STR     _ADEC_VER_STR(ADEC_COMMON_VER_MAJOR,\
                                              ADEC_COMMON_VER_MINOR,\
                                              ADEC_COMMON_VER_FIX,\
                                              ADEC_COMMON_VER_FLAG,\
                                              ADEC_COMMON_VER_EXT)

#endif
