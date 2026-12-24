/******************************************************************************
 *   DTV LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 *   COPYRIGHT(c) 1998-2010 by LG Electronics Inc.
 *
 *   All rights reserved. No part of this work covered by this copyright hereon
 *   may be reproduced, stored in a retrieval system, in any form
 *   or by any means, electronic, mechanical, photocopying, recording
 *   or otherwise, without the prior written  permission of LG Electronics.
 ******************************************************************************/

/** @file
 *
 *  Brief description.
 *  Detailed description starts here.
 *
 *  @author		root
 *  @version	1.0
 *  @date		2010-01-03
 *  @note		Additional information.
 */

/*------------------------------------------------------------------------------
	Control Constants
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
	File Inclusions
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
	Constant Definitions
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
	Macro Definitions
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
	Type Definitions
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
	External Function Prototype Declarations
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
	External Variables
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
	global Variables
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
	Static Function Prototypes Declarations
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
	Static Variables
------------------------------------------------------------------------------*/

LX_AFE_PCMODE_MODETABLE_T E60Ax_Default_ModeTable[] =
{
    // 720x400 70Hz (VGA)           --> 0	// 20080806 swwoo LGE 위치 옮겨서 640x350 70hz도 720x400 70hz로 먼저 인식시킨다.
    {//925FS_40 41
    LX_RES_720X400,    // resolution index
    315, 700,       // HFreq, VFreq
	0xa5, 0x23,     // HStart, VStart		- 20160107 : signage RGB-PC
    900, 449,       // HTotal, VTotal
    5,              // VTotalTorance
    0x0,           // ADC phase		- 20160302 : signage RGB-PC
	12,	// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,// | AFE_PCMODE_FLAG_POR_HNVN | AFE_PCMODE_FLAG_POR_HPVP | AFE_PCMODE_FLAG_POR_HPVN,	//0622 dws
    },

    // 640x350 70Hz (IBM VGA)       --> 1
    {//925FS_31/32
    LX_RES_640X350,    // resolution index, use 640x400 resolution
    315, 700,       // HFreq, VFreq
    0x93, 0x3c,     // HStart, VStart		- 20160107 : signage RGB-PC
    800, 449,       // HTotal, VTotal
    5,              // VTotalTorance
    0x74,           // ADC phase		- 20160302 : signage RGB-PC
	12,				// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVN,
    },

    // 640x350 60Hz ()              --> 2
    {
    LX_RES_640X350,    // resolution index, use 640x400 resolution
    //314, 592,       // HFreq, VFreq
    0, 0,       // HFreq, VFreq
    80, 3,          // HStart, VStart
    800, 369,       // HTotal, VTotal
    5,              // VTotalTorance
    0x3F,           // ADC phase
	12,				// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 640x400 70Hz (IBM VGA)       --> 3
    {
    LX_RES_640X400,    // resolution index
    //315, 700,       // HFreq, VFreq
    0, 0,       // HFreq, VFreq
    156, 33,        // HStart, VStart
    800, 449,       // HTotal, VTotal
    5,              // VTotalTorance
    0x3F,           // ADC phase
	12,				// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 640x480 60Hz                 --> 4
    {//925FS_35
    LX_RES_640X480,    // resolution index
    315, 599,       // HFreq, VFreq
    0x91, 0x21,     // HStart, VStart		- 20160107 : signage RGB-PC
    800, 525,       // HTotal, VTotal
    5,              // VTotalTorance
    0x13,           // ADC phase		- 20160302 : signage RGB-PC
	12,				// VSync Shift
	2,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

    // 640x480 66Hz                 --> 5
    {//925FS_36
    LX_RES_640X480,    // resolution index
    350, 667,       // HFreq, VFreq
    0x2a + 7, 22,        // HStart, VStart			- 20110113	Modified for Vsync Shift
    864, 525,       // HTotal, VTotal
    5,              // VTotalTorance
    //0x189,           // ADC phase		//MUST USE UINT16
    0x21,           // ADC phase
	19,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

    // 640x480 72Hz                 --> 6
    {//master : 37
    LX_RES_640X480,    // resolution index
    379, 728,       // HFreq, VFreq
    0xa9, 0x1c,     // HStart, VStart		- 20160107 : signage RGB-PC
    832, 520,       // HTotal, VTotal
    5,              // VTotalTorance
    //0x148,           // ADC phase	//MUST USE UINT16
    0xd5,           // ADC phase		- 20160302 : signage RGB-PC
	11,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

    // 640x480 75Hz (VESA)          --> 7
    {//master : 38
    LX_RES_640X480,    // resolution index
    375, 750,       // HFreq, VFreq
    0xb9, 0x10,     // HStart, VStart		- 20160107 : signage RGB-PC
    840, 500,       // HTotal, VTotal
    5,              // VTotalTorance
    0xd5,           // ADC phase		- 20160302 : signage RGB-PC
	9,				// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

    // 800x600 56Hz (VESA)          --> 8
    {//925FS_44
    LX_RES_800X600,    // resolution index
    352, 562,       // HFreq, VFreq
    0xcb, 0x16,     // HStart, VStart		- 20160107 : signage RGB-PC
    1024, 625,      // HTotal, VTotal
    5,              // VTotalTorance
    0x87,           // ADC phase		- 20160302 : signage RGB-PC
	11,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 800x600 60Hz (VESA)          --> 9
    {//925FS_46
    LX_RES_800X600,    // resolution index
    379, 603,       // HFreq, VFreq
    0xdb, 0x17,     // HStart, VStart		- 20160107 : signage RGB-PC
    1056, 628,      // HTotal, VTotal
    5,              // VTotalTorance
    0x76,           // ADC phase		- 20160302 : signage RGB-PC
	13,				// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 800x600 72Hz (VESA)          --> 10
    {//925FS_47
    LX_RES_800X600,    // resolution index
    481, 722,       // HFreq, VFreq
    0xbb, 0x17,     // HStart, VStart		- 20160107 : signage RGB-PC
    1040, 666,      // HTotal, VTotal
    5,              // VTotalTorance
    0x6f,           // ADC phase		- 20160302 : signage RGB-PC
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 800x600 75Hz (VESA)          --> 11
    {	//m:48
    LX_RES_800X600,    // resolution index
    469, 750,       // HFreq, VFreq
    0xf3, 0x14,     // HStart, VStart		- 20160107 : signage RGB-PC
    1056, 625,      // HTotal, VTotal
    5,              // VTotalTorance
    0x71,           // ADC phase		- 20160302 : signage RGB-PC
	11,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 832x624 75Hz (MAC)           --> 12
    {	//m:53
    LX_RES_832X624,    // resolution index
    497, 746,       // HFreq, VFreq
    0x123, 25,     // HStart, VStart		- 20160107 : signage RGB-PC
    1152, 667,      // HTotal, VTotal
    5,              // VTotalTorance
    0x86,           // ADC phase		- 20160302 : signage RGB-PC
	18,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

    // 848x480 60Hz                 --> 13
    {//925FS_54
    LX_RES_848X480,    // resolution index
    295, 597,       // HFreq, VFreq
    0x171, 0x8,     // HStart, VStart		- 20160107 : signage RGB-PC
    1008, 494,      // HTotal, VTotal
    5,              // VTotalTorance
    0x7a,           // ADC phase		- 20160302 : signage RGB-PC
	4,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVN,
    },

    // 848x480 60Hz                 --> 14
    {//925FS_55
    LX_RES_848X480,    // resolution index
    298, 596,       // HFreq, VFreq
    0xb9, 0xc,     // HStart, VStart		- 20160107 : signage RGB-PC
    1056, 500,      // HTotal, VTotal
    5,              // VTotalTorance
    //0x14d,           // ADC phase
    0xd5,           // ADC phase		- 20160302 : signage RGB-PC
	7,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1024x768 60Hz (VESA)         --> 15
    {//925FS_59
	LX_RES_1024X768,   // resolution index
    478, 599,       // HFreq, VFreq
    0x103, 0x17,     // HStart, VStart		- 20160107 : signage RGB-PC
    1328, 798,      // HTotal, VTotal
    10,             // VTotalTorance
    0xd,           // ADC phase		- 20160302 : signage RGB-PC
	12,					// VSync Shift
    //AFE_PCMODE_FLAG_POR_HNVN,
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1024x768 60Hz (VESA)         --> 16
    {//925FS_60
	LX_RES_1024X768,   // resolution index
    484, 600,       // HFreq, VFreq
    0x12b, 0x1d,     // HStart, VStart		- 20160107 : signage RGB-PC
    1344, 806,      // HTotal, VTotal
    5,              // VTotalTorance
    0x77,           // ADC phase		- 20160302 : signage RGB-PC
	16,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

    // 1024x768 70Hz (VESA)         --> 17
    {//925FS_62
    LX_RES_1024X768,   // resolution index
    565, 700,       // HFreq, VFreq
    0x11b, 0x1d,     // HStart, VStart		- 20160107 : signage RGB-PC
    1328, 806,      // HTotal, VTotal
    5,              // VTotalTorance
    0x47,           // ADC phase		- 20160302 : signage RGB-PC
	16,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

    // 1024x768 75Hz (VESA)         --> 18
    {//master:64,65
    LX_RES_1024X768,   // resolution index
    600, 750,       // HFreq, VFreq
    0x113, 0x1c,     // HStart, VStart		- 20160107 : signage RGB-PC
	1312, 801,		// HTotal, VTotal	// LGE 20080923 swwoo 1024와 1280 x768의 구분을 하기 위해서 신호의 유사성을 높임.(5보다 간격이 작아야함.)
    5,              // VTotalTorance
    0x3a,           // ADC phase		- 20160302 : signage RGB-PC
	15,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP|AFE_PCMODE_FLAG_POR_HNVN,
    },

    // 1152x864 60Hz (VESA)         --> 19
    {//925FS_71		========>>>> No Format Index in video_fmt!!!!!
    LX_RES_1152X864,   // resolution index
    543, 600,       // HFreq, VFreq
    0x123, 0x25,     // HStart, VStart		- 20160107 : signage RGB-PC
    1472, 905,      // HTotal, VTotal
    5,              // VTotalTorance
    //0x63,           // ADC phase
    0x13,           // ADC phase		- 20160302 : signage RGB-PC
	19,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1152x864 70Hz (VESA)         --> 20
    {///?????
    LX_RES_1152X864,   // resolution index
    //639, 702,       // HFreq, VFreq
    0, 0,       // HFreq, VFreq
    0, 0,        // HStart, VStart
    1472, 912,      // HTotal, VTotal
    5,              // VTotalTorance
    0x0,           // ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1152x864 75Hz (VESA)         --> 21
    {//master 72
    LX_RES_1152X864,   // resolution index
    675, 750,       // HFreq, VFreq
    0x183, 0x20,     // HStart, VStart		- 20160107 : signage RGB-PC
    1600, 900,      // HTotal, VTotal
    5,              // VTotalTorance
    0x3d,           // ADC phase		- 20160302 : signage RGB-PC
	17,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1152x870 75Hz (MAC)          --> 22
    {//master 74
    LX_RES_1152X870,   // resolution index
    689, 751,       // HFreq, VFreq
    0x113, 0x27,     // HStart, VStart		- 20160107 : signage RGB-PC
    1456, 916,      // HTotal, VTotal
    5,              // VTotalTorance
    0x38,           // ADC phase		- 20160302 : signage RGB-PC
	19,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

    // 1280x720 59Hz				--> 23
    {//925FS_79 80	68번 1152x720과 같은 모드(96번).
    LX_RES_1280X720,   // resolution index
    448, 599,       // HFreq, VFreq
    0x143, 0x14,     // HStart, VStart		- 20160107 : signage RGB-PC
    1664, 748,      // HTotal, VTotal
    5,              // VTotalTorance
    0x4e,           // ADC phase		- 20160302 : signage RGB-PC
	11,					// VSync Shift
	0,				// VSync_Width
	41,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP | AFE_PCMODE_FLAG_POR_HNVP| AFE_PCMODE_FLAG_HDTV_BIT,   // flags
    },

    // 1280x768 59Hz				--> 24
    {//925FS_84
    LX_RES_1280X768,   // resolution index
    474, 599,       // HFreq, VFreq
    0x73, 0xc,     // HStart, VStart		- 20160107 : signage RGB-PC
    1440, 790,      // HTotal, VTotal
    5,				// VTotalTorance
    0x20,           // ADC phase		- 20160302 : signage RGB-PC
	9,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVN,	//0622 dws
    },

    // 1280x768 60Hz (VESA-GTF)     --> 25
    {//925FS_85 86 87 88
    LX_RES_1280X768,   // resolution index
    478, 599,       // HFreq, VFreq
    0x143, 0x14,     // HStart, VStart		- 20160107 : signage RGB-PC
    1664, 798,      // HTotal, VTotal
    5,				// VTotalTorance
    0x0,           // ADC phase		- 20160302 : signage RGB-PC
	12,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP|AFE_PCMODE_FLAG_POR_HPVN|AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1280x768 75Hz (VESA-GTF)     --> 26
    { //master:89, 90
    LX_RES_1280X768,   // resolution index
    602, 748,       // HFreq, VFreq
    0x153, 0x1b,     // HStart, VStart		- 20160107 : signage RGB-PC
	1696, 804,		// HTotal, VTotal	// LGE 20080923 swwoo 1024와 1280 x768의 구분을 하기 위해서 신호의 유사성을 높임.
    5,              // VTotalTorance
    0x43,           // ADC phase		- 20160302 : signage RGB-PC
	15,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1280x960 59Hz 1025D 93         --> 27
    {//925FS_93
    LX_RES_1280X960,   // resolution index
    597, 599,       // HFreq, VFreq
    0x153, 0x1d,     // HStart, VStart		- 20160107 : signage RGB-PC
    1696, 996,		// HTotal, VTotal
    5,              // VTotalTorance
    0x47,           // ADC phase		- 20160302 : signage RGB-PC
	15,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1280x960 60Hz (VESA)         --> 28
    {//925FS_94
    LX_RES_1280X960,   // resolution index
    600, 600,       // HFreq, VFreq
    0x1aa, 0x24,     // HStart, VStart		- 20160107 : signage RGB-PC
    1800, 1000,     // HTotal, VTotal
    5,              // VTotalTorance
    0x41,           // ADC phase		- 20160302 : signage RGB-PC
	19,					// VSync Shift
	0,				// VSync_Width
	0x1b,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1280x960 75Hz (VESA)         --> 29
    {//master 95 ========>>>> No Format Index in video_fmt!!!!!
    LX_RES_1280X960,   // resolution index
    750, 750,       // HFreq, VFreq
    0x182, 0x24,        // HStart, VStart			- 20110113	Modified for Vsync Shift
    1728, 1002-3,     // HTotal, VTotal		//0624 dws
    5,              // VTotalTorance
    0x25,           // ADC phase
	19,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1280x1024 60Hz (VESA)        --> 30
    {//925FS_99
    LX_RES_1280X1024,  // resolution index
    640, 600,       // HFreq, VFreq
    0x16c, 0x26,     // HStart, VStart		- 20160107 : signage RGB-PC
    1688, 1066,     // HTotal, VTotal
    5,              // VTotalTorance
    0x44,           // ADC phase		- 20160302 : signage RGB-PC
	20,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1280x1024 59Hz (VESA)        --> 31
    {//925FS_98
    LX_RES_1280X1024,  // resolution index
    //633, 599,       // HFreq, VFreq
    637, 599,       // HFreq, VFreq	//0706 dws to match Master
    0x164, 0x1d,     // HStart, VStart		- 20160107 : signage RGB-PC
    1712, 1063,     // HTotal, VTotal
    5,              // VTotalTorance
    0x38,           // ADC phase		- 20160302 : signage RGB-PC
	16, //16,					// VSync Shift
	0,				// VSync_Width
	7,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1280x1024 72Hz (VESA)        --> 32
    {///???? => M:101
    LX_RES_1280X1024,  // resolution index
    //760, 720,       // HFreq, VFreq
    781, 720,       // HFreq, VFreq
    0x183, 0x37,     // HStart, VStart		- 20160107 : signage RGB-PC
    //1712, 1064,     // HTotal, VTotal
    1728, 1085,     // HTotal, VTotal
    5,              // VTotalTorance
    0x1b,           // ADC phase		- 20160302 : signage RGB-PC
	27,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1280x1024 75Hz (VESA)        --> 33
    {//master:102
    LX_RES_1280X1024,  // resolution index
    800, 750,       // HFreq, VFreq
    0x188, 0x26,     // HStart, VStart		- 20160107 : signage RGB-PC
    1688, 1066,     // HTotal, VTotal
    5,              // VTotalTorance
    0x5,           // ADC phase		- 20160302 : signage RGB-PC
	20,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1280x1024 76Hz (VESA)        --> 34
    {//master:103
    LX_RES_1280X1024,  // resolution index
    811, 760,       // HFreq, VFreq
    0x162, 0x20,     // HStart, VStart		- 20160107 : signage RGB-PC
    1664, 1066,     // HTotal, VTotal
    5,              // VTotalTorance
    0x19,           // ADC phase		- 20160302 : signage RGB-PC
	19,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

    // 1360x768 60Hz (VESA)        --> 35
    {//925FS_107 108 + 109
    LX_RES_1360X768,	// resolution index
    477, 598,       // HFreq, VFreq
    0x15b, 0x16,     // HStart, VStart		- 20160107 : signage RGB-PC
    1776, 798,		// HTotal, VTotal
    10,				// VTotalTorance 10 => 20
    0x0,           // ADC phase		- 20160302 : signage RGB-PC
	12,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1360x768 60Hz (VESA)        --> 36
    {//925FS_109
    LX_RES_1360X768,	// resolution index
    477, 600,       // HFreq, VFreq
    0x172, 0x12,     // HStart, VStart		- 20160107 : signage RGB-PC
    1792, 795,		// HTotal, VTotal
    10,				// VTotalTorance 10 => 20
    0x31,           // ADC phase		- 20160302 : signage RGB-PC
	12,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1366x768 60Hz (VESA)        --> 37
    {//925FS_106
    LX_RES_1366X768,	// resolution index
    471, 595,		// HFreq, VFreq
    0x73, 0xf,     // HStart, VStart		- 20160107 : signage RGB-PC
    1528, 790,		// HTotal, VTotal
    5,              // VTotalTorance
    0x26,           // ADC phase		- 20160302 : signage RGB-PC
	9,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

	// 1600x1200 60Hz 1025D 117		--> 38
    {//925FS_117
    LX_RES_1600X1200,  // resolution index
    735, 600,       // HFreq, VFreq
    0xa1, 0x15,     // HStart, VStart		- 20160107 : signage RGB-PC
	1780, 1225-1, 	// HTotal, VTotal		//0624 dws
    5,              // VTotalTorance
    0x3b,			// ADC phase		- 20160302 : signage RGB-PC
	11,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

	// 1600x1200 59Hz (R.B) 		--> 39
    {//925FS_118
    LX_RES_1600X1200,  // resolution index
    750, 605,       // HFreq, VFreq
    0x93, 0x18,     // HStart, VStart		- 20160107 : signage RGB-PC
	1760, 1240, 	// HTotal, VTotal
    5,              // VTotalTorance
    0xb,			// ADC phase		- 20160302 : signage RGB-PC
	12,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVN,
    },

    // 1600x1200 60Hz (VESA)        --> 40
    {//925FS_120
    LX_RES_1600X1200,  // resolution index
    750, 600,       // HFreq, VFreq
    0x1f1, 0x2e,     // HStart, VStart		- 20160107 : signage RGB-PC
    2160, 1250,		// HTotal, VTotal
    5,              // VTotalTorance
    0x25,           // ADC phase		- 20160302 : signage RGB-PC
	24,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP|AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1600x1200 65Hz (VESA)        --> 41
   {
    LX_RES_1600X1200,  // resolution index
    //813, 650,       // HFreq, VFreq
    0, 0,       // HFreq, VFreq
    496, 49,        // HStart, VStart
    2160, 1250,     // HTotal, VTotal
    5,              // VTotalTorance
    0x39,           // ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1600x1200 70Hz (VESA)        --> 42
    {
    LX_RES_1600X1200,  // resolution index
    //875, 700,       // HFreq, VFreq
    0, 0,       // HFreq, VFreq
    496, 49,        // HStart, VStart
    2160, 1250,     // HTotal, VTotal
    5,              // VTotalTorance
    0x3F,           // ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1600x1200 75Hz (VESA)        --> 43
    {
    LX_RES_1600X1200,  // resolution index
	//Do not support this format (202.5MHz)
    //938, 750,       // HFreq, VFreq
    0, 0,       // HFreq, VFreq
    493, 45,        // HStart, VStart
    2160, 1250,     // HTotal, VTotal
    5,              // VTotalTorance
    0x11,           // ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1920x1080 60Hz ()            --> 44
    {//925FS_126
    LX_RES_1920X1080,  // resolution index
    666, 599,       // HFreq, VFreq
    0x73, 0x17,     // HStart, VStart		- 20160107 : signage RGB-PC
    2080, 1111,     // HTotal, VTotal
    15,				// VTotalTorance	// 20080827 swwoo LGE MSPG-1025D를 HDMI 1920x1080 60Hz로 설정해놓고 RGB-RGB신호 연결시에도 비디오 보여달라는 SQE의 요청으로 변경함.
    0xb,			// ADC phase
	12,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVN,
    },

    // 1920x1200 59Hz (R.B)         --> 45
    {//925FS_127
    LX_RES_1920X1200,  // resolution index
    740, 599,       // HFreq, VFreq
    0x73, 0x1a,     // HStart, VStart		- 20160107 : signage RGB-PC
    2080, 1235,     // HTotal, VTotal
    5,              // VTotalTorance
    0x2a,           // ADC phase		- 20160302 : signage RGB-PC
	14,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVN,
    },

    // 1920x1200 60Hz ()            --> 46
    {//925FS_128		///4:3 에서 나옴
    LX_RES_1920X1200,  // resolution index
    726, 599,       // HFreq, VFreq
    0xc7, 0x2,     // HStart, VStart		- 20160107 : signage RGB-PC
    2144, 1212,     // HTotal, VTotal
    5,              // VTotalTorance
    0x25,           // ADC phase		- 20160302 : signage RGB-PC
	2,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

    // 1600x1200 60Hz 161M //1920x1200 60Hz ()            --> 47
    {//Change to Master #119 from 925FS_129	193MHz
    LX_RES_1600X1200,  // resolution index
    745, 599,       // HFreq, VFreq
    0x1c2, 0x26,        // HStart, VStart			- 20160107
    2160, 1245,     // HTotal, VTotal
    5,              // VTotalTorance
    0x21,           // ADC phase		- 20160302 : signage RGB-PC
	19,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1920x1200 65Hz ()            --> 48
    {///????? : no device to test
    LX_RES_1920X1200,  // resolution index
    0, 0,       // HFreq, VFreq     - 20160107 : signage RGB-PC
    0, 0,        // HStart, VStart
    2592, 1248,     // HTotal, VTotal
    5,              // VTotalTorance
    0x0,           // ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1920x1200 75Hz ()            --> 49
    {
    LX_RES_1920X1200,  // resolution index
	//Do not support this format
    //940, 749,       // HFreq, VFreq
    0, 0,       // HFreq, VFreq
    344, 49,        // HStart, VStart
    2608, 1255,     // HTotal, VTotal
    5,              // VTotalTorance
    0x3F,           // ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1400x1050 59Hz (R.B)         --> 50
    {// PC 1400x1050 @59Hz(GTF), not for master : 122
    LX_RES_1400X1050,  // resolution index
    642, 590,       // HFreq, VFreq
	0x18e, 0x20,     // HStart, VStart		- 20160107 : signage RGB-PC
    1880, 1086,     // HTotal, VTotal
    5,              // VTotalTorance
    0x3F,           // ADC phase
	4,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1400x1050 60Hz ()            --> 51
    {//925FS_110, not for 123
    LX_RES_1400X1050,  // resolution index
    653, 599,       // HFreq, VFreq
    0x17c, 0x20,     // HStart, VStart		- 20160107 : signage RGB-PC
    1864, 1089,     // HTotal, VTotal
    5,              // VTotalTorance
    0x24,           // ADC phase		- 20160302 : signage RGB-PC
	16,					// VSync Shift
	4,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1400x1050 75Hz ()            --> 52
    {//master 111		===> No Format Index in video_fmt.c
    LX_RES_1400X1050,  // resolution index
    823, 748,       // HFreq, VFreq
    0x18c, 0x2a,     // HStart, VStart		- 20160107 : signage RGB-PC
    //246, 42,        // HStart, VStart	//0624 dws
    1896, 1099,     // HTotal, VTotal
    5,              // VTotalTorance
    0x26,           // ADC phase
	21,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1440x900 60Hz (RB)           --> 53
    {//925FS_112
    LX_RES_1440X900,   // resolution index
    555, 599,       // HFreq, VFreq
    0x73, 0x11,     // HStart, VStart		- 20160107 : signage RGB-PC
    1600, 926,      // HTotal, VTotal
    5,              // VTotalTorance
    0x1c,           // ADC phase		- 20160302 : signage RGB-PC
	10,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVN,
    },

    // 1440x900 60Hz (RB)           --> 54
    {//925FS_113
    LX_RES_1440X900,   // resolution index
    559, 599,       // HFreq, VFreq
    0x183, 0x19,     // HStart, VStart		- 20160107 : signage RGB-PC
    1904, 934,      // HTotal, VTotal
    5,              // VTotalTorance
    0x44,           // ADC phase		- 20160302 : signage RGB-PC
	14,					// VSync Shift
	6,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP/*0624 dws for notebook*/ | AFE_PCMODE_FLAG_POR_HPVN,
    },

    // 1440x900 75Hz ()             --> 55
    {
    LX_RES_1440X900,   // resolution index
    //706, 749,       // HFreq, VFreq
    0, 0,       // HFreq, VFreq
    248, 33,        // HStart, VStart
    1936, 942,      // HTotal, VTotal
    5,              // VTotalTorance
    0x3F,           // ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1680x1050 59Hz (R.B)         --> 56
    {// for master : 122 --;
    LX_RES_1680X1050,  // resolution index
    646, 598,       // HFreq, VFreq
    0x73, 0x15,     // HStart, VStart		- 20160107 : signage RGB-PC
    1840, 1080,     // HTotal, VTotal
    5,              // VTotalTorance
    //32,             // ADC phase
    0x3e,             // ADC phase			- 20160302 : signage RGB-PC
	12,					// VSync Shift
	6,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVN | AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1680x1050 60Hz ()            --> 57
    {// for master : 123 --;
    LX_RES_1680X1050,  // resolution index
    653, 599,       // HFreq, VFreq
    0x1ca, 0x1e,     // HStart, VStart		- 20160107 : signage RGB-PC
    2240, 1089,     // HTotal, VTotal
    5,              // VTotalTorance
    //6,              // ADC phase
    0x34,              // ADC phase			- 20160302 : signage RGB-PC
	16,					// VSync Shift
	6,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1680x1050 75Hz ()            --> 58
    {
    LX_RES_1680X1050,  // resolution index
    0, 0,       // HFreq, VFreq     	- 20160107 : signage RGB-PC
    296, 40,        // HStart, VStart
    2272, 1099,     // HTotal, VTotal
    5,              // VTotalTorance
    0x3f,           // ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },
    //--------------------------------------------------COMP START------------------------
    // 720x480I 60Hz (YPbPr)       --> 59  Start of YPbPr
    { 	//MSPG:209
    LX_RES_720X480,    // resolution index
    157, 599,       // HFreq, VFreq		//0707 dws
	0x43 , 14,      // HStart, VStart	//O20 : 191202
    //858, 525,       // HTotal, VTotal
    858, 273,       // HTotal, VTotal
    7*2,              // VTotalTorance		//0614 dws
    0x1a,		// M16 new value
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_YPBPR_BIT | AFE_PCMODE_FLAG_INTERLACE,  // flags
    },

    // 720x480P 60Hz (YPbPr)        --> 60
    {//MSPG:212
    LX_RES_720X480,    // resolution index
    315, 599,       // HFreq, VFreq		//0611 dws
    0x42, 29,         // HStart, VStart	//20131022 M14B0
    858, 525,       // HTotal, VTotal
    5*2,              // VTotalTorance
    0xa7, //0x0,// 0x3b, //0x2E,           // ADC phase	//adjusted 171107 M16 value
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_YPBPR_BIT,  // flags
    },

    // 720x576I 50Hz (YPbPr)        --> 61
    {//MSPG:210
    LX_RES_720X576,    // resolution index
    156, 500,       // HFreq, VFreq
    0x4c, 17,         // HStart, VStart	//M17
    864, 320,       // HTotal, VTotal
    //5,              // VTotalTorance
    7*2,              // VTotalTorance
    0x30, 	//M16
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_YPBPR_BIT | AFE_PCMODE_FLAG_INTERLACE,  // flags
    },

    // 720x576P 50Hz (YPbPr)        --> 62
    {//MSPG:211
    LX_RES_720X576,    // resolution index
    312, 500,       // HFreq, VFreq
	0x4b, 37,      // HStart, VStart		//20131022 M14B0
    864, 625,       // HTotal, VTotal
    5*2,              // VTotalTorance
    0xa7,//0x0, //171107 M16 value
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_YPBPR_BIT,  // flags
    },

    // 1280x720P 50Hz (YPbPr)       --> 63
    {//MSPG:215
    LX_RES_1280X720,   // resolution index
    375, 500,       // HFreq, VFreq
	0xe3, 18,      // HStart, VStart	//O20
    1980, 755,      // HTotal, VTotal	//0611 dws
    5*2,              // VTotalTorance
    0x68,//0x0, //0x21,           // ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_YPBPR_BIT | AFE_PCMODE_FLAG_HDTV_BIT,   // flags
    },

    // 1280x720P 60Hz (YPbPr)       --> 64
    {//MSPG:216,217
    LX_RES_1280X720,   // resolution index
    450, 600,       // HFreq, VFreq
	0xe2, 18,      // HStart, VStart	//M17
    1650, 755,      // HTotal, VTotal	//0611 dws
    5*2,              // VTotalTorance
    0x07,//0x0, //0x29,			// ADC phase	 	//0928 10bit reg_value
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_YPBPR_BIT | AFE_PCMODE_FLAG_HDTV_BIT,   // flags
    },

    // 1920x1080i 50Hz (YPbPr)      --> 65
    {//MSPG:221
    LX_RES_1920X1080,  // resolution index
    281, 500,       // HFreq, VFreq
	0x9b, 13,      // HStart, VStart	//O20
    2640, 578,     // HTotal, VTotal (patch)	//0611 dws
    //2640, 1125,     // HTotal, VTotal (patch)
    5*2,              // VTotalTorance
    0x0a,//0x0, 			// ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_YPBPR_BIT | AFE_PCMODE_FLAG_HDTV_BIT | AFE_PCMODE_FLAG_INTERLACE,   // flags
    },

    // 1920x1080i 60Hz (YPbPr)      --> 66       [1920x1035i 60Hz  table.]
    {//MSPG:222,223,226
    LX_RES_1920X1080,  // resolution index
    337, 600,       // HFreq, VFreq
	0x9B, 13,      // HStart, VStart	//O20
    2200, 578,     // HTotal, VTotal (patch)	//0611 dws
    //5*2,              // VTotalTorance
    80,              // VTotalTorance : 25->80 : QEVENTSEVT-25018(small vtotal)
    0x0b,//0x0,//0x29,			// ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_YPBPR_BIT | AFE_PCMODE_FLAG_HDTV_BIT | AFE_PCMODE_FLAG_INTERLACE,   // flags
    },

    // 1920x1080P 24Hz (YPbPr)      --> 67
    {//MSPG:218
    LX_RES_1920X1080P, // resolution index
    270, 240,       // HFreq, VFreq
	0x9B,	34,	     // HStart, VStart	//O20
    2750, 1130,     // HTotal, VTotal (patch) 135Hz		//0611 dws
    5*2,              // VTotalTorance
    0x0c,//0x0,//0x23,           // ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_YPBPR_BIT | AFE_PCMODE_FLAG_HDTV_BIT,   // flags
    },

    // 1920x1080P 30Hz (YPbPr)      --> 68
    {//MSPG:220
    LX_RES_1920X1080P, // resolution index
    337, 300,       // HFreq, VFreq
	0x9A,	34,	     // HStart, VStart	//O20
    2200, 1130,     // HTotal, VTotal (patch)  135		//0611 dws
    5*2,              // VTotalTorance
    0x0c,//0x0,//0x27,			// ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_YPBPR_BIT | AFE_PCMODE_FLAG_HDTV_BIT,   // flags
    },

    // 1920x1080P 50Hz (YPbPr)      --> 69
    {//MSPG:224
    LX_RES_1920X1080P, // resolution index
    562, 500,       // HFreq, VFreq
    0x9B, 34,     // HStart, VStart		//O20
	2640, 1130, 	// HTotal, VTotal //0609 dws
    5*2,              // VTotalTorance
    0x0c,//0x21, //0x3A,			// ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_YPBPR_BIT | AFE_PCMODE_FLAG_HDTV_BIT,   // flags
    },

    // 1920x1080P 60Hz (YPbPr)      --> 70
    {//MSPG:225
    LX_RES_1920X1080P, // resolution index
    675, 600,       // HFreq, VFreq
    0x9B, 34,     // HStart, VStart		//O20
    2200, 1130,     // HTotal, VTotal (patch)  148MHz		//0611 dws
    5*2,              // VTotalTorance
    0x0c,//0x1e, //0x3A,			// ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_YPBPR_BIT | AFE_PCMODE_FLAG_HDTV_BIT,   // flags
    },
	//----------------------------------------------------COMP END-------------------------------
    // 1280x768 60Hz 1025D 88     --> 71
    {//??? for master 88???
    LX_RES_1280X768,   // resolution index
    477, 600,       // HFreq, VFreq
    0xC5 + 7, 13,        // HStart, VStart			- 20110113	Modified for Vsync Shift
    1680, 795,      // HTotal, VTotal
    5,              // VTotalTorance
    0x16,           // ADC phase
	12,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1920x1080 60Hz 1025D 24            --> 72
    {// modified for notebook 0707 ==>> for master 24 (148.5MHz)
    LX_RES_1920X1080,  // resolution index
    675, 600,       // HFreq, VFreq
    0xc3, 0x24,     // HStart, VStart		- 20160107 : signage RGB-PC
    2200, 1125,     // HTotal, VTotal
    5,              // VTotalTorance
    0x9,           // ADC phase		- 20160302 : signage RGB-PC
	18,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP | AFE_PCMODE_FLAG_POR_HNVN | AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1280x800 60Hz				--> 73
    { //notebook & for GTS250
    LX_RES_1280X800,	// resolution index
    497, 600,       // HFreq, VFreq
    0x134, 0x1b,     // HStart, VStart		- 20160107 : signage RGB-PC
    1680, 831,		// HTotal, VTotal
    5,              // VTotalTorance
    0x15,           // ADC phase
	12,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,/*AFE_PCMODE_FLAG_POR_HPVN,*/  //0624 dws
    },

    // 1280x800 59Hz				--> 74
    {//925FS_130
    LX_RES_1280X800,	// resolution index
    493, 599,       // HFreq, VFreq
    0x73, 0xf,     // HStart, VStart		- 20160107 : signage RGB-PC
    1440, 822,		// HTotal, VTotal
    5,              // VTotalTorance
    0x5a,           // ADC phase		- 20160302 : signage RGB-PC
	9,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },
    // 720x480 60Hz				--> 75
    {//master:43 NO format index
    LX_RES_720X480,    // resolution index
    351, 599,       // HFreq, VFreq
    0x8f, 0x5d,     // HStart, VStart		- 20160107 : signage RGB-PC
    896, 587,       // HTotal, VTotal
    5,              // VTotalTorance
    0x22,           // ADC phase	//0622 dws
	41,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    //AFE_PCMODE_FLAG_POR_HPVN,  // flags
    AFE_PCMODE_FLAG_POR_HNVN,  // flags
    },

    // 1600x1024 60Hz			--> 76
    {//925FS_114 115
    LX_RES_1600X1024,	// resolution index
    621, 597,       // HFreq, VFreq
    0x79, 0xc,     // HStart, VStart		- 20160107 : signage RGB-PC
    1808, 1040,		// HTotal, VTotal
    5,              // VTotalTorance
    0x35,           // ADC phase		- 20160302 : signage RGB-PC
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP | AFE_PCMODE_FLAG_POR_HNVN,  // flags
    },

    // 1152x864 60Hz          --> 77
    {	// LG note book & GTS250
    LX_RES_1152X864,   // resolution index
    535, 600,       // HFreq, VFreq
    0x134, 0x1b,     // HStart, VStart		- 20160107 : signage RGB-PC
    1520, 895,      // HTotal, VTotal
    5,              // VTotalTorance
    0x11,           // ADC phase
	14,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP | AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1280x800 58Hz				--> 78
    {//PC38306 1280*800 58Hz(DO NOT USE THIS RESOLUTION)
	LX_RES_1280X800,	// resolution index
//	480, 583,		// HFreq, VFreq
	0, 0,		// HFreq, VFreq
	0, 0,		// HStart, VStart
	1440, 823,		// HTotal, VTotal
	3,				// VTotalTorance
	0x0,			// ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
	AFE_PCMODE_FLAG_POR_HPVP | AFE_PCMODE_FLAG_POR_HPVN,
	},

    // 848x480 75Hz                 --> 79
    {//MSPG-6100_56
    LX_RES_848X480,    // resolution index
    377, 748,       // HFreq, VFreq
    0xc9, 0x10,     // HStart, VStart		- 20160107 : signage RGB-PC
    1088, 504,      // HTotal, VTotal
    5,              // VTotalTorance
    //0x14d,           // ADC phase
    0x2c,           // ADC phase
	9,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 800x600 59.9Hz           --> 80
    {//MSPG-6100_45
    LX_RES_800X600,    // resolution index
    373, 599,       // HFreq, VFreq
    0xc3, 0x11,     // HStart, VStart		- 20160107 : signage RGB-PC
    1024, 624,      // HTotal, VTotal
    5,              // VTotalTorance
    0xac,           // ADC phase		- 20160302 : signage RGB-PC
	9,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

    // 1024x768 75Hz  80MHz     --> 81
    {//MSPG-6100_63
    LX_RES_1024X768,   // resolution index
    602, 749,       // HFreq, VFreq
    0x113, 0x1e,     // HStart, VStart		- 20160107 : signage RGB-PC
	1328, 804,		// HTotal, VTotal
    5,              // VTotalTorance
    0x36,           // ADC phase		- 20160302 : signage RGB-PC
	15,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

    // 1280x720 60Hz				--> 82
    {//MSPG-6100_22, 303 timing
    LX_RES_1280X720,   // resolution index
    450, 600,       // HFreq, VFreq
    0x107, 0x14,     // HStart, VStart		- 20160107 : signage RGB-PC
    1650, 750,      // HTotal, VTotal
    5,              // VTotalTorance
    0x16,           // ADC phase		- 20160302 : signage RGB-PC
	10,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,   // flags
    },

	//20110121 added
    // 1024x768 66Hz  71.64MHz     --> 83
    {//MSPG-6100_61
    LX_RES_1024X768,   // resolution index
    539, 661,       // HFreq, VFreq
    0x123, 0x24,     // HStart, VStart		- 20160107 : signage RGB-PC
	1328, 816,		// HTotal, VTotal
    5,              // VTotalTorance
    0x0,           // ADC phase		- 20160302 : signage RGB-PC
	16,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

	//added to support Component 1920*1080P 25Hz Resolution
    // 1920x1080P 25Hz (YPbPr)      --> 84       [1920x1080P 25Hz  table.]
    {//MSPG:219
    LX_RES_1920X1080P, // resolution index
    281, 250,       // HFreq, VFreq
    0x9a, 34,        // HStart, VStart	//M17
    2640, 1125,     // HTotal, VTotal
    5*2,              // VTotalTorance
    0x0c,           // ADC phase
	0,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_YPBPR_BIT | AFE_PCMODE_FLAG_HDTV_BIT,   // flags
    },

	//20110411 added
    // 1280x800 59Hz  82.07MHz     --> 85
    {//GF310, GTS250(GTF)
    LX_RES_1280X800,   // resolution index
    489, 590,       // HFreq, VFreq
    0x154, 0x18,     // HStart, VStart		- 20160107 : signage RGB-PC
	1680, 828,		// HTotal, VTotal
    5,              // VTotalTorance
    0x0,           // ADC phase
	13,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

	//20110411 added
    // 1440x900 59Hz  104.58MHz     --> 86
    {//GF310, GTS250(GTF)
    LX_RES_1440X900,   // resolution index
    549, 590,       // HFreq, VFreq
    0x184, 0x1b,     // HStart, VStart		- 20160107 : signage RGB-PC
	1904, 931,		// HTotal, VTotal
    5,              // VTotalTorance
    0x0,           // ADC phase
	14,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

	//20110411 added
    // 1360x768 59Hz  83.3MHz     --> 87
    {//GF310, GTS250(GTF)
    LX_RES_1360X768,   // resolution index
    469, 590,       // HFreq, VFreq
    0x164, 0x17,     // HStart, VStart		- 20160107 : signage RGB-PC
	1776, 795,		// HTotal, VTotal
    5,              // VTotalTorance
    0x0,           // ADC phase
	12,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,
    },

	//20110411 added
    // 1600x900 60Hz          --> 88
    {//MSPG_132
    LX_RES_1600X900,   // resolution index
    600, 600,       // HFreq, VFreq
    0xb3, 0x60,     // HStart, VStart		- 20160107 : signage RGB-PC
    1800, 1000,     // HTotal, VTotal
    5,              // VTotalTorance
    0x44,           // ADC phase		- 20160302 : signage RGB-PC
	19,					// VSync Shift
	0,				// VSync_Width
	0x13,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

	//20110411 added
    // 1600x1024 60Hz			--> 89
    {//GF310 1600x1024 60Hz
    LX_RES_1600X1024,	// resolution index
    636, 600,       // HFreq, VFreq
    0xa3 + 7, 17,        // HStart, VStart
    2144, 1060,		// HTotal, VTotal
    5,              // VTotalTorance
    0x0,           // ADC phase
	17,					// VSync Shift
	0,				// VSync_Width
	3,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,  // flags
    },

	//20110412 added
    // 1600x900 60Hz			--> 90
    {//GF310 1600x900 60Hz
    LX_RES_1600X900,	// resolution index
    559, 600,       // HFreq, VFreq
    0xa3 + 7, 15,        // HStart, VStart
    2128, 932,		// HTotal, VTotal
    5,              // VTotalTorance
    0x0,           // ADC phase
	15,					// VSync Shift
	3,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,  // flags
    },

    // 1280x1024 70Hz         --> 91
    {//MSPG 100 timing
    LX_RES_1280X1024,  // resolution index
    744, 700,       // HFreq, VFreq
    0x171, 0x23,     // HStart, VStart		- 20160107 : signage RGB-PC
    1680, 1063,     // HTotal, VTotal
    5,              // VTotalTorance
    0x0,           // ADC phase
	18,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HPVP,
    },

    // 1280x720 75Hz				--> 92
    {//MSPG 81 timing
    LX_RES_1280X720,   // resolution index
    565, 748,       // HFreq, VFreq
    0x153, 0x1b,     // HStart, VStart		- 20160107 : signage RGB-PC
    1696, 755,      // HTotal, VTotal
    5,              // VTotalTorance
    0x2c,           // ADC phase		- 20160302 : signage RGB-PC
	17,					// VSync Shift
	0,				// VSync_Width
	30,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,   // flags
    },

    // 1152x900 66Hz				--> 93
    {//MSPG 75,76 timing
    LX_RES_1152X900,   // resolution index
    618, 660,       // HFreq, VFreq
    0x145, 0x1f,     // HStart, VStart		- 20160107 : signage RGB-PC
    1504, 937,      // HTotal, VTotal
    5,              // VTotalTorance
    0x2e,           // ADC phase		- 20160302 : signage RGB-PC
	16,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,   // flags
    },

    // 1152x720 75Hz				--> 94
    {//MSPG 69 timing
    LX_RES_1152X720,   // resolution index
    565, 747,       // HFreq, VFreq
    0x133, 0x1a,     // HStart, VStart		- 20160107 : signage RGB-PC
    1520, 754,      // HTotal, VTotal
    5,              // VTotalTorance
    0x0,           // ADC phase
	14,					// VSync Shift
	0,				// VSync_Width
	33,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,   // flags
    },

    // 720x480 60Hz                 --> 95
    {//MSPG #21 timing
    LX_RES_720X480,    // resolution index
    315, 600,       // HFreq, VFreq
    0x7b, 0x1e,     // HStart, VStart		- 20160107 : signage RGB-PC
    858, 525,       // HTotal, VTotal
    5,              // VTotalTorance
    0x0,           // ADC phase
	13,				// VSync Shift
	6,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

    // 1152x720 59.972Hz			--> 96
    {//MSPG : 68, 925FS_79 80	1280x720과 같은 모드(#23).
    LX_RES_1152X720,   // resolution index
    449, 600,       // HFreq, VFreq
    0x11b, 0x13,     // HStart, VStart		- 20160107 : signage RGB-PC
    1664, 748,      // HTotal, VTotal
    5,              // VTotalTorance
    0x6f,           // ADC phase		- 20160302 : signage RGB-PC
	11,					// VSync Shift
	0,				// VSync_Width
	39,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,   // flags
    },

    // 1728x1080 59.941Hz			--> 97
    {//MSPG : 125
    LX_RES_1728X1080,  // resolution index
    672, 600,       // HFreq, VFreq
    0x1e3, 0x1f,     // HStart, VStart		- 20160107 : signage RGB-PC
    2320, 1120,      // HTotal, VTotal
    5,              // VTotalTorance
    0,           // ADC phase
	17,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVP,   // flags
    },

	//20120206 added
    // 1366x768 60Hz  87.354MHz     --> 98
    {//MSPG : 315 timing(and 312 timing)
    LX_RES_1366X768,   // resolution index
    491, 600,       // HFreq, VFreq
    0x161, 0x22,     // HStart, VStart		- 20160107 : signage RGB-PC
	1782, 817,		// HTotal, VTotal
    5,              // VTotalTorance
    0x37,           // ADC phase		- 20160302 : signage RGB-PC
	14,					// VSync Shift
	0,				// VSync_Width
	0,			// HSync_Width
    AFE_PCMODE_FLAG_POR_HNVN,
    },

};

/*========================================================================================
	Implementation Group
========================================================================================*/
