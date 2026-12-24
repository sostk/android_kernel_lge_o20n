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

#ifndef __DSP1_MEMORY_H__
#define __DSP1_MEMORY_H__

#define MEM_TRANS_SIZE                  256         //sample per mono
#define MEM_ACCESS_SIZE                 (MEM_TRANS_SIZE*4*2)        // 4byte, 2ch   // maybe 0x800
#define MEM_BUF_SIZE                    (MEM_ACCESS_SIZE*3+4)

#define MEM_ACCESS_SIZEX2               (MEM_TRANS_SIZE*4*4)        // 4byte, 4ch   // maybe 0x1000
#define MEM_BUF_SIZEX2                  (MEM_ACCESS_SIZEX2*3+4)

#define MEM_ACCESS_SIZEX4               (MEM_TRANS_SIZE*4*8)        // 4byte, 8ch   // maybe 0x2000
#define MEM_BUF_SIZEX4                  (MEM_ACCESS_SIZEX4*3+4)

#define MEM_MAP_PCM_REN_OUT_BUF_SIZE            ((MEM_MAP_PCM_REN_OUT_MAX_ACCESS_SIZE * 2) + MEM_MAP_PCM_REN_OUT_MAX_ACCESS_SIZE + MEM_MAP_PCM_REN_OUT_MIN_ACCESS_SIZE)
#define MEM_MAP_PCM_REN_OUT_MIN_ACCESS_SIZE     (256 * 8 * 4)
#define MEM_MAP_PCM_REN_OUT_MAX_ACCESS_SIZE     (1536 * 10 * 4)
#define MEM_MAP_PCM_REN_OUT_AU_CNT              20  //((MEM_MAP_PCM_REN_OUT_BUF_SIZE/MEM_MAP_PCM_REN_OUT_MIN_ACCESS_SIZE) + 2)

#define MEM_MAP_PCMCVT_BUF_SIZE         MEM_BUF_SIZEX2  //sola 에서 두배수를 읽을 수 있어서 2배 [old 0x4000]
#define MEM_MAP_PCMCVT_ACCESS_SIZE      MEM_ACCESS_SIZEX2
#define MEM_MAP_PCMCVT_AU_CNT           (((MEM_MAP_PCMCVT_BUF_SIZE-MEM_MAP_PCMCVT_ACCESS_SIZE)/(MEM_TRANS_SIZE*4*2) + 2)*2)

#define MEM_MAP_SOLA_BUF_SIZE           MEM_BUF_SIZE    //[old 0x4000]      //added by HAM
#define MEM_MAP_SOLA_ACCESS_SIZE        MEM_ACCESS_SIZE //[old 0x1000]
#define MEM_MAP_SOLA_AU_CNT             10

#define MEM_MAP_LIP_BUF_SIZE            MEM_BUF_SIZE    //[old 0x4000]
#define MEM_MAP_LIP_ACCESS_SIZE         MEM_ACCESS_SIZE //[old 0x1000]
#define MEM_MAP_LIP_AU_CNT              10

#define MEM_MAP_INPUTCTRL_BUF_SIZE      0x6000
#define MEM_MAP_INPUTCTRL_ACCESS_SIZE   MEM_ACCESS_SIZE //[old 0x1000]
#define MEM_MAP_INPUTCTRL_AU_CNT        10

#define MEM_MAP_INPUTDELAY_BUF_SIZE     0x35000             //max delay : about 550ms //48k,2ch,32bit
#define MEM_MAP_INPUTDELAY_ACCESS_SIZE  MEM_ACCESS_SIZE //[old 0x1000]
#define MEM_MAP_INPUTDELAY_AU_CNT       256

#define MEM_MAP_ES_INPUTDELAY_BUF_SIZE      0x1AA00         //max delay : about 550ms //48k,2ch,16bit
#define MEM_MAP_ES_INPUTDELAY_ACCESS_SIZE   MEM_ACCESS_SIZE //

#define MEM_MAP_MIX_BUF_SIZE            MEM_BUF_SIZE    //[old 0x4000]
#define MEM_MAP_MIX_ACCESS_SIZE         MEM_ACCESS_SIZE //[old 0x1000]
#define MEM_MAP_MIX_AU_CNT              10

#define MEM_MAP_SE_BUF_SIZE             MEM_BUF_SIZEX4  //[old 0x4000]  8ch지원
#define MEM_MAP_SE_ACCESS_SIZE          MEM_ACCESS_SIZEX4   //[old 0x1000]
#define MEM_MAP_SE_AU_CNT               10

#define MEM_MAP_DAP_BUF_SIZE            MEM_BUF_SIZEX4  //[old 0x4000]  8ch지원
#define MEM_MAP_DAP_ACCESS_SIZE         MEM_ACCESS_SIZEX4   //[old 0x1000]
#define MEM_MAP_DAP_AU_CNT              10

#define MEM_MAP_DTSVIRTUALX_BUF_SIZE    MEM_BUF_SIZEX4  //[old 0x4000]  2ch, 32bit, 48kHz
#define MEM_MAP_DTSVIRTUALX_ACCESS_SIZE MEM_ACCESS_SIZEX4   //[old 0x1000]
#define MEM_MAP_DTSVIRTUALX_AU_CNT      10

#define MEM_MAP_OUTCTRL_BUF_SIZE        (MEM_ACCESS_SIZE*4+4)   //[old 0x4000]
#define MEM_MAP_OUTCTRL_ACCESS_SIZE     MEM_ACCESS_SIZE //[old 0x1000]
#define MEM_MAP_OUTCTRL_AU_CNT          10

#define MEM_MAP_SPK_OUTCTRL_BUF_SIZE    (MEM_ACCESS_SIZEX4*4+4)     // 실제로 3배수 buffering
#define MEM_MAP_SPK_OUTCTRL_ACCESS_SIZE MEM_ACCESS_SIZEX4   //[old 0x1000]
#define MEM_MAP_SPK_OUTCTRL_AU_CNT      10

#define MEM_MAP_ES_OUTCTRL_BUF_SIZE     MEM_BUF_SIZE    //[old 0x4000]
#define MEM_MAP_ES_OUTCTRL_ACCESS_SIZE  MEM_ACCESS_SIZE //[old 0x1000]
#define MEM_MAP_ES_OUTCTRL_AU_CNT       10

#define MEM_MAP_OUTPUTDELAY_BUF_SIZE    0x35000         //max delay : about 550ms //48k,2ch,32bit
#define MEM_MAP_OUTPUTDELAY_ACCESS_SIZE MEM_ACCESS_SIZE //[old 0x1000]
#define MEM_MAP_OUTPUTDELAY_AU_CNT      256

#define MEM_MAP_SPK_OUTPUTDELAY_BUF_SIZE    (MEM_MAP_OUTPUTDELAY_BUF_SIZE*4)    // outctrl 의 max delay size 를 고려해야함
#define MEM_MAP_SPK_OUTPUTDELAY_ACCESS_SIZE (MEM_MAP_OUTPUTDELAY_ACCESS_SIZE*4) // outctrl 의 max delay size 를 고려해야함
#define MEM_MAP_SPK_OUTPUTDELAY_AU_CNT      256

#define MEM_MAP_ES_SPDIF_OUTDLY_BUF_SIZE   0x1AA00         //max delay : about 550ms //48k,2ch,16bit
#define MEM_MAP_ES_ARC_OUTDLY_BUF_SIZE     0x6A800         //max delay : about 550ms //192k,2ch,16bit
#define MEM_MAP_ES_OUTPUTDELAY_ACCESS_SIZE MEM_ACCESS_SIZE //

#define MEM_MAP_DEF_BUF_SIZE            MEM_BUF_SIZE    //[old 0x4000]
#define MEM_MAP_DEF_ACCESS_SIZE         MEM_ACCESS_SIZE //[old 0x1000]
#define MEM_MAP_DEF_AU_CNT              10

#define MEM_MAP_AISOUND_BUF_SIZE        MEM_BUF_SIZEX4
#define MEM_MAP_AISOUND_ACCESS_SIZE     MEM_ACCESS_SIZEX4
#define MEM_MAP_AISOUND_AU_CNT          10
#endif
