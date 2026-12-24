
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/wait.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/slab.h>
#include <linux/poll.h>
#include <linux/uaccess.h>
#include <linux/io.h>
#include <linux/platform_device.h>
#include <linux/dma-mapping.h>
#include <linux/namei.h>

#include <asm/cacheflush.h>

#include <media/v4l2-ctrls.h>
#include <media/v4l2-device.h>
#include <media/v4l2-event.h>
#include <media/v4l2-ioctl.h>
#include <media/videobuf2-v4l2.h>

#include "include/vdec_kapi.h"
#include "include/vo_kapi.h"

#include "fwload.h"
#include "hma_alloc.h"

#include "hal/vdec_base.h"
#include "hal/av_lipsync.h"
#include "hal/syntop.h"
#include "ipc.h"
#include "ipc_vdec.h"
#include "ipc_util.h"
#include "call.h"
#include "audio_kapi_renderer.h"
#include "pm_kapi.h"
#include "os_util.h"
#include "vdec_internal_types.h"

#include "local/hmalist.h"
#include "local/ipc_local_common.h"
#include "local/proc.h"
#include "local/v4l2_vdec.h"

//#define LOG_PRINTK
#include "log.h"

#ifndef CONFIG_VDEC_ON_FPGA
#if defined(CHIP_NAME_o18)
typedef unsigned int UINT32;
#include "chip/o18/sys/ctop_ctrl_reg_o18.h"
#define BTOP_VDEC1_M1 (0xC9861EA0)
#elif defined(CHIP_NAME_m17)
typedef unsigned int UINT32;
#include "chip/m17/sys/ctop_ctrl_reg_m17.h"
#define BTOP_VDEC1_M1 (0xC98242A0)
#elif defined(CHIP_NAME_m19)
typedef unsigned int UINT32;
#include "chip/m19/sys/ctop_ctrl_reg_m19.h"
#define BTOP_VDEC1_M1 (0xC98242A0)
#elif defined(CHIP_NAME_o20)
typedef unsigned int UINT32;
#include "chip/o20/sys/ctop_ctrl_reg_o20.h"
#define BTOP_VDEC1_M1 (0xC98242A0)
#elif defined(CHIP_NAME_e60)
typedef unsigned int UINT32;
#include "chip/e60/sys/ctop_ctrl_reg_e60.h"
#define BTOP_VDEC1_M1 (0xC98242A0)
#endif
#else
#define BTOP_VDEC1_M1 (0x0)
#endif /* CONFIG_VDEC_ON_FPGA */

logm_define(ipc_vdummy, log_level_warning);
logm_define(vdecd, log_level_warning);
logm_define(vod, log_level_warning);

#define V4L2_VDEC_MINOR_NUMBER 20
#define C(a, b, c, d) ((a << 0) | (b << 8) | (c << 16) | (d << 24))

struct ipc *ipc;

// Samples with Gaussian distribution in the range of [-2048, 2047] (12 bits)
// with zero mean and standard deviation of about 512.
// should be divided by 4 for 10-bit range and 16 for 8-bit range.
static const int gaussian_sequence[2048] = {
	56,	568,   -180,  172,   124,   -84,   172,   -64,   -900,  24,   820,
	224,   1248,  996,   272,   -8,	-916,  -388,  -732,  -104,  -188, 800,
	112,   -652,  -320,  -376,  140,   -252,  492,   -168,  44,	-788, 588,
	-584,  500,   -228,  12,	680,   272,   -476,  972,   -100,  652,  368,
	432,   -196,  -720,  -192,  1000,  -332,  652,   -136,  -552,  -604, -4,
	192,   -220,  -136,  1000,  -52,   372,   -96,   -624,  124,   -24,  396,
	540,   -12,   -104,  640,   464,   244,   -208,  -84,   368,   -528, -740,
	248,   -968,  -848,  608,   376,   -60,   -292,  -40,   -156,  252,  -292,
	248,   224,   -280,  400,   -244,  244,   -60,   76,	-80,   212,  532,
	340,   128,   -36,   824,   -352,  -60,   -264,  -96,   -612,  416,  -704,
	220,   -204,  640,   -160,  1220,  -408,  900,   336,   20,	-336, -96,
	-792,  304,   48,	-28,   -1232, -1172, -448,  104,   -292,  -520, 244,
	60,	-948,  0,	 -708,  268,   108,   356,   -548,  488,   -344, -136,
	488,   -196,  -224,  656,   -236,  -1128, 60,	4,		140,   276,  -676,
	-376,  168,   -108,  464,   8,	 564,   64,	240,   308,   -300, -400,
	-456,  -136,  56,	120,   -408,  -116,  436,   504,   -232,  328,  844,
	-164,  -84,   784,   -168,  232,   -224,  348,   -376,  128,   568,  96,
	-1244, -288,  276,   848,   832,   -360,  656,   464,   -384,  -332, -356,
	728,   -388,  160,   -192,  468,   296,   224,   140,   -776,  -100, 280,
	4,	 196,   44,	-36,   -648,  932,   16,	1428,  28,	528,  808,
	772,   20,	268,   88,	-332,  -284,  124,   -384,  -448,  208,  -228,
	-1044, -328,  660,   380,   -148,  -300,  588,   240,   540,   28,   136,
	-88,   -436,  256,   296,   -1000, 1400,  0,	 -48,   1056,  -136, 264,
	-528,  -1108, 632,   -484,  -592,  -344,  796,   124,   -668,  -768, 388,
	1296,  -232,  -188,  -200,  -288,  -4,	308,   100,   -168,  256,  -500,
	204,   -508,  648,   -136,  372,   -272,  -120,  -1004, -552,  -548, -384,
	548,   -296,  428,   -108,  -8,	-912,  -324,  -224,  -88,   -112, -220,
	-100,  996,   -796,  548,   360,   -216,  180,   428,   -200,  -212, 148,
	96,	148,   284,   216,   -412,  -320,  120,   -300,  -384,  -604, -572,
	-332,  -8,	-180,  -176,  696,   116,   -88,   628,   76,	44,   -516,
	240,   -208,  -40,   100,   -592,  344,   -308,  -452,  -228,  20,   916,
	-1752, -136,  -340,  -804,  140,   40,	512,   340,   248,   184,  -492,
	896,   -156,  932,   -628,  328,   -688,  -448,  -616,  -752,  -100, 560,
	-1020, 180,   -800,  -64,   76,	576,   1068,  396,   660,   552,  -108,
	-28,   320,   -628,  312,   -92,   -92,   -472,  268,   16,	560,  516,
	-672,  -52,   492,   -100,  260,   384,   284,   292,   304,   -148, 88,
	-152,  1012,  1064,  -228,  164,   -376,  -684,  592,   -392,  156,  196,
	-524,  -64,   -884,  160,   -176,  636,   648,   404,   -396,  -436, 864,
	424,   -728,  988,   -604,  904,   -592,  296,   -224,  536,   -176, -920,
	436,   -48,   1176,  -884,  416,   -776,  -824,  -884,  524,   -548, -564,
	-68,   -164,  -96,   692,   364,   -692,  -1012, -68,   260,   -480, 876,
	-1116, 452,   -332,  -352,  892,   -1088, 1220,  -676,  12,	-292, 244,
	496,   372,   -32,   280,   200,   112,   -440,  -96,   24,	-644, -184,
	56,	-432,  224,   -980,  272,   -260,  144,   -436,  420,   356,  364,
	-528,  76,	172,   -744,  -368,  404,   -752,  -416,  684,   -688, 72,
	540,   416,   92,	444,   480,   -72,   -1416, 164,   -1172, -68,  24,
	424,   264,   1040,  128,   -912,  -524,  -356,  64,	876,   -12,  4,
	-88,   532,   272,   -524,  320,   276,   -508,  940,   24,	-400, -120,
	756,   60,	236,   -412,  100,   376,   -484,  400,   -100,  -740, -108,
	-260,  328,   -268,  224,   -200,  -416,  184,   -604,  -564,  -20,  296,
	60,	892,   -888,  60,	164,   68,	-760,  216,   -296,  904,  -336,
	-28,   404,   -356,  -568,  -208,  -1480, -512,  296,   328,   -360, -164,
	-1560, -776,  1156,  -428,  164,   -504,  -112,  120,   -216,  -148, -264,
	308,   32,	64,	-72,   72,	116,   176,   -64,   -272,  460,  -536,
	-784,  -280,  348,   108,   -752,  -132,  524,   -540,  -776,  116,  -296,
	-1196, -288,  -560,  1040,  -472,  116,   -848,  -1116, 116,   636,  696,
	284,   -176,  1016,  204,   -864,  -648,  -248,  356,   972,   -584, -204,
	264,   880,   528,   -24,   -184,  116,   448,   -144,  828,   524,  212,
	-212,  52,	12,	200,   268,   -488,  -404,  -880,  824,   -672, -40,
	908,   -248,  500,   716,   -576,  492,   -576,  16,	720,   -108, 384,
	124,   344,   280,   576,   -500,  252,   104,   -308,  196,   -188, -8,
	1268,  296,   1032,  -1196, 436,   316,   372,   -432,  -200,  -660, 704,
	-224,  596,   -132,  268,   32,	-452,  884,   104,   -1008, 424,  -1348,
	-280,  4,	 -1168, 368,   476,   696,   300,   -8,	24,	180,  -592,
	-196,  388,   304,   500,   724,   -160,  244,   -84,   272,   -256, -420,
	320,   208,   -144,  -156,  156,   364,   452,   28,	540,   316,  220,
	-644,  -248,  464,   72,	360,   32,	-388,  496,   -680,  -48,  208,
	-116,  -408,  60,	-604,  -392,  548,   -840,  784,   -460,  656,  -544,
	-388,  -264,  908,   -800,  -628,  -612,  -568,  572,   -220,  164,  288,
	-16,   -308,  308,   -112,  -636,  -760,  280,   -668,  432,   364,  240,
	-196,  604,   340,   384,   196,   592,   -44,   -500,  432,   -580, -132,
	636,   -76,   392,   4,		-412,  540,   508,   328,   -356,  -36,  16,
	-220,  -64,   -248,  -60,   24,	-192,  368,   1040,  92,	-24,  -1044,
	-32,   40,	104,   148,   192,   -136,  -520,  56,	-816,  -224, 732,
	392,   356,   212,   -80,   -424,  -1008, -324,  588,   -1496, 576,  460,
	-816,  -848,  56,	-580,  -92,   -1372, -112,  -496,  200,   364,  52,
	-140,  48,	-48,   -60,   84,	72,	40,	132,   -356,  -268, -104,
	-284,  -404,  732,   -520,  164,   -304,  -540,  120,   328,   -76,  -460,
	756,   388,   588,   236,   -436,  -72,   -176,  -404,  -316,  -148, 716,
	-604,  404,   -72,   -88,   -888,  -68,   944,   88,	-220,  -344, 960,
	472,   460,   -232,  704,   120,   832,   -228,  692,   -508,  132,  -476,
	844,   -748,  -364,  -44,   1116,  -1104, -1056, 76,	428,   552,  -692,
	60,	356,   96,	-384,  -188,  -612,  -576,  736,   508,   892,  352,
	-1132, 504,   -24,   -352,  324,   332,   -600,  -312,  292,   508,  -144,
	-8,	484,   48,	284,   -260,  -240,  256,   -100,  -292,  -204, -44,
	472,   -204,  908,   -188,  -1000, -256,  92,	1164,  -392,  564,  356,
	652,   -28,   -884,  256,   484,   -192,  760,   -176,  376,   -524, -452,
	-436,  860,   -736,  212,   124,   504,   -476,  468,   76,	-472, 552,
	-692,  -944,  -620,  740,   -240,  400,   132,   20,	192,   -196, 264,
	-668,  -1012, -60,   296,   -316,  -828,  76,	-156,  284,   -768, -448,
	-832,  148,   248,   652,   616,   1236,  288,   -328,  -400,  -124, 588,
	220,   520,   -696,  1032,  768,   -740,  -92,   -272,  296,   448,  -464,
	412,   -200,  392,   440,   -200,  264,   -152,  -260,  320,   1032, 216,
	320,   -8,	-64,   156,   -1016, 1084,  1172,  536,   484,   -432, 132,
	372,   -52,   -256,  84,	116,   -352,  48,	116,   304,   -384, 412,
	924,   -300,  528,   628,   180,   648,   44,	-980,  -220,  1320, 48,
	332,   748,   524,   -268,  -720,  540,   -276,  564,   -344,  -208, -196,
	436,   896,   88,	-392,  132,   80,	-964,  -288,  568,   56,   -48,
	-456,  888,   8,	 552,   -156,  -292,  948,   288,   128,   -716, -292,
	1192,  -152,  876,   352,   -600,  -260,  -812,  -468,  -28,   -120, -32,
	-44,   1284,  496,   192,   464,   312,   -76,   -516,  -380,  -456, -1012,
	-48,   308,   -156,  36,	492,   -156,  -808,  188,   1652,  68,   -120,
	-116,  316,   160,   -140,  352,   808,   -416,  592,   316,   -480, 56,
	528,   -204,  -568,  372,   -232,  752,   -344,  744,   -4,	324,  -416,
	-600,  768,   268,   -248,  -88,   -132,  -420,  -432,  80,	-288, 404,
	-316,  -1216, -588,  520,   -108,  92,	-320,  368,   -480,  -216, -92,
	1688,  -300,  180,   1020,  -176,  820,   -68,   -228,  -260,  436,  -904,
	20,	40,	-508,  440,   -736,  312,   332,   204,   760,   -372, 728,
	96,	-20,   -632,  -520,  -560,  336,   1076,  -64,   -532,  776,  584,
	192,   396,   -728,  -520,  276,   -188,  80,	-52,   -612,  -252, -48,
	648,   212,   -688,  228,   -52,   -260,  428,   -412,  -272,  -404, 180,
	816,   -796,  48,	152,   484,   -88,   -216,  988,   696,   188,  -528,
	648,   -116,  -180,  316,   476,   12,	-564,  96,	476,   -252, -364,
	-376,  -392,  556,   -256,  -576,  260,   -352,  120,   -16,   -136, -260,
	-492,  72,	556,   660,   580,   616,   772,   436,   424,   -32,  -324,
	-1268, 416,   -324,  -80,   920,   160,   228,   724,   32,	-516, 64,
	384,   68,	-128,  136,   240,   248,   -204,  -68,   252,   -932, -120,
	-480,  -628,  -84,   192,   852,   -404,  -288,  -132,  204,   100,  168,
	-68,   -196,  -868,  460,   1080,  380,   -80,   244,   0,	 484,  -888,
	64,	184,   352,   600,   460,   164,   604,   -196,  320,   -64,  588,
	-184,  228,   12,	372,   48,	-848,  -344,  224,   208,   -200, 484,
	128,   -20,   272,   -468,  -840,  384,   256,   -720,  -520,  -464, -580,
	112,   -120,  644,   -356,  -208,  -608,  -528,  704,   560,   -424, 392,
	828,   40,	84,	200,   -152,  0,	 -144,  584,   280,   -120, 80,
	-556,  -972,  -196,  -472,  724,   80,	168,   -32,   88,	160,  -688,
	0,	 160,   356,   372,   -776,  740,   -128,  676,   -248,  -480, 4,
	-364,  96,	544,   232,   -1032, 956,   236,   356,   20,	-40,  300,
	24,	-676,  -596,  132,   1120,  -104,  532,   -1096, 568,   648,  444,
	508,   380,   188,   -376,  -604,  1488,  424,   24,	756,   -220, -192,
	716,   120,   920,   688,   168,   44,	-460,  568,   284,   1144, 1160,
	600,   424,   888,   656,   -356,  -320,  220,   316,   -176,  -724, -188,
	-816,  -628,  -348,  -228,  -380,  1012,  -452,  -660,  736,   928,  404,
	-696,  -72,   -268,  -892,  128,   184,   -344,  -780,  360,   336,  400,
	344,   428,   548,   -112,  136,   -228,  -216,  -820,  -516,  340,  92,
	-136,  116,   -300,  376,   -244,  100,   -316,  -520,  -284,  -12,  824,
	164,   -548,  -180,  -128,  116,   -924,  -828,  268,   -368,  -580, 620,
	192,   160,   0,	 -1676, 1068,  424,   -56,   -360,  468,   -156, 720,
	288,   -528,  556,   -364,  548,   -148,  504,   316,   152,   -648, -620,
	-684,  -24,   -376,  -384,  -108,  -920,  -1032, 768,   180,   -264, -508,
	-1268, -260,  -60,   300,   -240,  988,   724,   -376,  -576,  -212, -736,
	556,   192,   1092,  -620,  -880,  376,   -56,   -4,	-216,  -32,  836,
	268,   396,   1332,  864,   -600,  100,   56,	-412,  -92,   356,  180,
	884,   -468,  -436,  292,   -388,  -804,  -704,  -840,  368,   -348, 140,
	-724,  1536,  940,   372,   112,   -372,  436,   -480,  1136,  296,  -32,
	-228,  132,   -48,   -220,  868,   -1016, -60,   -1044, -464,  328,  916,
	244,   12,	-736,  -296,  360,   468,   -376,  -108,  -92,   788,  368,
	-56,   544,   400,   -672,  -420,  728,   16,	320,   44,	-284, -380,
	-796,  488,   132,   204,   -596,  -372,  88,	-152,  -908,  -636, -572,
	-624,  -116,  -692,  -200,  -56,   276,   -88,   484,   -324,  948,  864,
	1000,  -456,  -184,  -276,  292,   -296,  156,   676,   320,   160,  908,
	-84,   -1236, -288,  -116,  260,   -372,  -644,  732,   -756,  -96,  84,
	344,   -520,  348,   -688,  240,   -84,   216,   -1044, -136,  -676, -396,
	-1500, 960,   -40,   176,   168,   1516,  420,   -504,  -344,  -364, -360,
	1216,  -940,  -380,  -212,  252,   -660,  -708,  484,   -444,  -152, 928,
	-120,  1112,  476,   -260,  560,   -148,  -344,  108,   -196,  228,  -288,
	504,   560,   -328,  -88,   288,   -1008, 460,   -228,  468,   -836, -196,
	76,	388,   232,   412,   -1168, -716,  -644,  756,   -172,  -356, -504,
	116,   432,   528,   48,	476,   -168,  -608,  448,   160,   -532, -272,
	28,	-676,  -12,   828,   980,   456,   520,   104,   -104,  256,  -344,
	-4,	-28,   -368,  -52,   -524,  -572,  -556,  -200,  768,   1124, -208,
	-512,  176,   232,   248,   -148,  -888,  604,   -600,  -304,  804,  -156,
	-212,  488,   -192,  -804,  -256,  368,   -360,  -916,  -328,  228,  -240,
	-448,  -472,  856,   -556,  -364,  572,   -12,   -156,  -368,  -340, 432,
	252,   -752,  -152,  288,   268,   -580,  -848,  -592,  108,   -76,  244,
	312,   -716,  592,   -80,   436,   360,   4,	 -248,  160,   516,  584,
	732,   44,	-468,  -280,  -292,  -156,  -588,  28,	308,   912,  24,
	124,   156,   180,   -252,  944,   -924,  -772,  -520,  -428,  -624, 300,
	-212,  -1144, 32,	-724,  800,   -1128, -212,  -1288, -848,  180,  -416,
	440,   192,   -576,  -792,  -76,   -1080, 80,	-532,  -352,  -132, 380,
	-820,  148,   1112,  128,   164,   456,   700,   -924,  144,   -668, -384,
	648,   -832,  508,   552,   -52,   -100,  -656,  208,   -568,  748,  -88,
	680,   232,   300,   192,   -408,  -1012, -152,  -252,  -268,  272,  -876,
	-664,  -648,  -332,  -136,  16,	12,	1152,  -28,   332,   -536, 320,
	-672,  -460,  -316,  532,   -260,  228,   -40,   1052,  -816,  180,  88,
	-496,  -556,  -672,  -368,  428,   92,	356,   404,   -408,  252,  196,
	-176,  -556,  792,   268,   32,	372,   40,	96,	-332,  328,  120,
	372,   -900,  -40,   472,   -264,  -592,  952,   128,   656,   112,  664,
	-232,  420,   4,	 -344,  -464,  556,   244,   -416,  -32,   252,  0,
	-412,  188,   -696,  508,   -476,  324,   -1096, 656,   -312,  560,  264,
	-136,  304,   160,   -64,   -580,  248,   336,   -720,  560,   -348, -288,
	-276,  -196,  -500,  852,   -544,  -236,  -1128, -992,  -776,  116,  56,
	52,	860,   884,   212,   -12,   168,   1020,  512,   -552,  924,  -148,
	716,   188,   164,   -340,  -520,  -184,  880,   -152,  -680,  -208, -1156,
	-300,  -528,  -472,  364,   100,   -744,  -1056, -32,   540,   280,  144,
	-676,  -32,   -232,  -280,  -224,  96,	568,   -76,   172,   148,  148,
	104,   32,	-296,  -32,   788,   -80,   32,	-16,   280,   288,  944,
	428,   -484
};

struct grain_block {
	int32_t luma[LUMA_GRAIN_BLOCK_ROW][LUMA_GRAIN_BLOCK_COL];
	int32_t cb[CB_GRAIN_BLOCK_ROW][CB_GRAIN_BLOCK_COL];
	int32_t cr[CB_GRAIN_BLOCK_ROW][CB_GRAIN_BLOCK_COL];
};

struct ar_coeffs {
	int32_t ar_coeffs_y[24];
	int32_t ar_coeffs_cb[25];
	int32_t ar_coeffs_cr[25];
};

static inline int _clamp(int value, int low, int high)
{
	return value < low ? low : (value > high ? high : value);
}

static inline int round_power_of_two(const int val, int n)
{
	const int a = (int)(1) << (n - 1);
	return (val + a) >> n;
}

static void init_random_generator(uint8_t luma_num, uint16_t seed,
								  uint16_t *random_register)
{
	(*random_register) = seed;
	(*random_register) ^= ((luma_num * 37 + 178) & 255) << 8;
	(*random_register) ^= ((luma_num * 173 + 105) & 255);
}

static inline void update_random_register(uint16_t *random_register)
{
	uint16_t bit;
	bit = (((*random_register) >> 0) ^ ((*random_register) >> 1) ^
		   ((*random_register) >> 3) ^ ((*random_register) >> 12)) &
		  1;
	(*random_register) = ((*random_register) >> 1) | (bit << 15);
}

static inline int get_random_number(uint16_t *random_register)
{
	return ((*random_register) >> 5) & ((1 << 11) - 1);
}

static void generate_luma_grain_block(struct grain_block *gb, int bit_depth,
									  uint8_t num_y_points,
									  int grain_scale_shift, int ar_coeff_lag,
									  struct ar_coeffs *ac, int ar_coeff_shift,
									  int grain_min, int grain_max,
									  uint16_t random_seed)
{
	int i, j, delta_row, delta_col;
	int gauss_sec_shift = 12 - bit_depth + grain_scale_shift;
	uint16_t grain_random_register = random_seed;

	for (i = 0; i < LUMA_GRAIN_BLOCK_ROW; i++) {
		for (j = 0; j < LUMA_GRAIN_BLOCK_COL; j++) {
			if (num_y_points > 0) {
				update_random_register(&grain_random_register);
				gb->luma[i][j] =
						round_power_of_two(gaussian_sequence[get_random_number(
												   &grain_random_register)],
										   gauss_sec_shift);
			} else {
				gb->luma[i][j] = 0;
			}
		}
	}

	for (i = 3; i < LUMA_GRAIN_BLOCK_ROW; i++) {
		for (j = 3; j < LUMA_GRAIN_BLOCK_COL - 3; j++) {
			int pos = 0;
			int wsum = 0;
			for (delta_row = -ar_coeff_lag; delta_row <= 0; delta_row++) {
				for (delta_col = -ar_coeff_lag; delta_col <= ar_coeff_lag;
					 delta_col++) {
					if (delta_row == 0 && delta_col == 0)
						break;
					wsum = wsum +
						   ac->ar_coeffs_y[pos] *
								   gb->luma[i + delta_row][j + delta_col];
					++pos;
				}
			}
			gb->luma[i][j] = _clamp(
					gb->luma[i][j] + round_power_of_two(wsum, ar_coeff_shift),
					grain_min, grain_max);
		}
	}
}

static void generate_chroma_grain_block(
		struct grain_block *gb, int bit_depth, uint8_t num_y_points,
		uint8_t num_cb_points, uint8_t num_cr_points, int grain_scale_shift,
		int ar_coeff_lag, struct ar_coeffs *ac, int ar_coeff_shift,
		int grain_min, int grain_max, uint8_t chroma_scaling_from_luma,
		uint16_t random_seed)

{
	int i, j;
	int gauss_sec_shift = 12 - bit_depth + grain_scale_shift;
	uint16_t grain_random_register = 0;

	init_random_generator(7, random_seed, &grain_random_register);
	for (i = 0; i < CB_GRAIN_BLOCK_ROW; i++) {
		for (j = 0; j < CB_GRAIN_BLOCK_COL; j++) {
			if (num_cb_points || chroma_scaling_from_luma) {
				update_random_register(&grain_random_register);
				gb->cb[i][j] =
						round_power_of_two(gaussian_sequence[get_random_number(
												   &grain_random_register)],
										   gauss_sec_shift);
			} else {
				gb->cb[i][j] = 0;
			}
		}
	}

	init_random_generator(11, random_seed, &grain_random_register);
	for (i = 0; i < CB_GRAIN_BLOCK_ROW; i++) {
		for (j = 0; j < CB_GRAIN_BLOCK_COL; j++) {
			if (num_cr_points || chroma_scaling_from_luma) {
				update_random_register(&grain_random_register);
				gb->cr[i][j] =
						round_power_of_two(gaussian_sequence[get_random_number(
												   &grain_random_register)],
										   gauss_sec_shift);
			} else {
				gb->cr[i][j] = 0;
			}
		}
	}

	for (i = 3; i < CB_GRAIN_BLOCK_ROW; i++) {
		for (j = 3; j < CB_GRAIN_BLOCK_COL - 3; j++) {
			int wsum_cb = 0;
			int wsum_cr = 0;
			int pos = 0;
			int delta_row, delta_col;
			for (delta_row = -ar_coeff_lag; delta_row <= 0; delta_row++) {
				for (delta_col = -ar_coeff_lag; delta_col <= ar_coeff_lag;
					 delta_col++) {
					if (delta_row == 0 && delta_col == 0)
						break;
					wsum_cb = wsum_cb +
							  ac->ar_coeffs_cb[pos] *
									  gb->cb[i + delta_row][j + delta_col];
					wsum_cr = wsum_cr +
							  ac->ar_coeffs_cr[pos] *
									  gb->cr[i + delta_row][j + delta_col];
					++pos;
				}
			}

			if (num_y_points > 0) {
				int av_luma = 0;
				int luma_coord_y = (i << 1) - 3;
				int luma_coord_x = (j << 1) - 3;

				av_luma += gb->luma[luma_coord_y][luma_coord_x];
				av_luma += gb->luma[luma_coord_y][luma_coord_x + 1];
				av_luma += gb->luma[luma_coord_y + 1][luma_coord_x];
				av_luma += gb->luma[luma_coord_y + 1][luma_coord_x + 1];
				av_luma = round_power_of_two(av_luma, 2);

				wsum_cb = wsum_cb + ac->ar_coeffs_cb[pos] * av_luma;
				wsum_cr = wsum_cr + ac->ar_coeffs_cr[pos] * av_luma;
			}

			if (num_cb_points || chroma_scaling_from_luma) {
				gb->cb[i][j] =
						_clamp(gb->cb[i][j] + round_power_of_two(
													  wsum_cb, ar_coeff_shift),
							   grain_min, grain_max);
			}
			if (num_cr_points || chroma_scaling_from_luma) {
				gb->cr[i][j] =
						_clamp(gb->cr[i][j] + round_power_of_two(
													  wsum_cr, ar_coeff_shift),
							   grain_min, grain_max);
			}
		}
	}
}

/* grain block mem address */
/* page unaligned addresses */
static void *gi_orig;
static void *gb_orig;
static void *ac_orig;

/* page aligned addresses */
static struct generate_grain_block_info *gi;
static struct grain_block *gb;
static struct ar_coeffs *ac;

/* map grain block address */
int ipc_map_grain_block_mem(uint32_t call, uint32_t *ipc_arg, int size)
{
	size_t gi_page_offset, gb_page_offset, ac_page_offset;

	phys_addr_t gi_addr = (phys_addr_t)ipc_arg[0];

	logm_trace(ipc_vdummy, "gi:%llx\n", gi_addr);

	gi_page_offset = gi_addr & ~PAGE_MASK;
	gi_orig = hma_map_cache(gi_addr & PAGE_MASK,
							sizeof(struct generate_grain_block_info) +
									gi_page_offset);
	gi = (struct generate_grain_block_info *)(gi_orig + gi_page_offset);

	gb_page_offset = gi->grain_block & ~PAGE_MASK;
	gb_orig = hma_map_cache(gi->grain_block & PAGE_MASK,
							sizeof(struct grain_block) + gb_page_offset);
	gb = (struct grain_block *)(gb_orig + gb_page_offset);

	ac_page_offset = gi->ar_coeffs & ~PAGE_MASK;
	ac_orig = hma_map_cache(gi->ar_coeffs & PAGE_MASK,
							sizeof(struct ar_coeffs) + ac_page_offset);
	ac = (struct ar_coeffs *)(ac_orig + ac_page_offset);

	return 0;
}

/* actual work is progress here */
int ipc_generate_grain_block(uint32_t call, uint32_t *ipc_arg, int size)
{
	/* cache control (from device ) */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 3)
	__dma_map_area((void *)gi, sizeof(struct generate_grain_block_info),
				   DMA_FROM_DEVICE);
	__dma_map_area((void *)ac, sizeof(struct ar_coeffs), DMA_FROM_DEVICE);
#else
	dmac_map_area((void *)gi, sizeof(struct generate_grain_block_info),
				  DMA_FROM_DEVICE);
	dmac_map_area((void *)ac, sizeof(struct ar_coeffs), DMA_FROM_DEVICE);
#endif

	logm_trace(
			ipc_vdummy,
			"gb:%x(%lu) ac:%x(%lu) bitdepth:%d random_seed:%d points(y:%d cb:%d cr:%d) \n",
			gi->grain_block, sizeof(struct grain_block), gi->ar_coeffs,
			sizeof(struct ar_coeffs), gi->bitdepth, gi->random_seed,
			gi->num_y_points, gi->num_cb_points, gi->num_cr_points);

	/* Do generate grain block */
	generate_luma_grain_block(gb, gi->bitdepth, gi->num_y_points,
							  gi->grain_scale_shift, gi->ar_coeff_lag, ac,
							  gi->ar_coeff_shift, gi->grain_min, gi->grain_max,
							  gi->random_seed);

	generate_chroma_grain_block(gb, gi->bitdepth, gi->num_y_points,
								gi->num_cb_points, gi->num_cr_points,
								gi->grain_scale_shift, gi->ar_coeff_lag, ac,
								gi->ar_coeff_shift, gi->grain_min,
								gi->grain_max, gi->chroma_scaling_from_luma,
								gi->random_seed);

	/* cache control (to device) */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 3)
	__dma_map_area((void *)gb, sizeof(struct grain_block), DMA_TO_DEVICE);
#else
	dmac_map_area((void *)gb, sizeof(struct grain_block), DMA_TO_DEVICE);
#endif

	return 0;
}

int ipc_unmap_grain_block_mem(uint32_t call, uint32_t *ipc_arg, int size)
{
	hma_unmap(ac_orig);
	hma_unmap(gb_orig);
	hma_unmap(gi_orig);

	return 0;
}

#define TE_INTR_BASE (VDEC_REG_RC0_BASE + 0xD0)
int ipc_kick_te(uint32_t call, uint32_t *ipc_arg, int size)
{
	void *tereg_remapped;
	void *teintr_remapped;
	const unsigned int tereg_base = 0xc9a101a0;
	const unsigned int teintr_base = TE_INTR_BASE;
	unsigned int pdec = ipc_arg[0];
	unsigned int checker;
	unsigned int intr_val;

	tereg_remapped = ioremap(tereg_base, 4);
	teintr_remapped = ioremap(teintr_base, 4);

	/* write pdec num to te register */
	writel(pdec, tereg_remapped);
	checker = readl(tereg_remapped);

	logm_info(ipc_vdummy, "pdec:%d read reg val:%d\n", pdec, checker);

	/* send interrupt to te by toggle least bit */
	intr_val = readl(teintr_remapped);
	intr_val ^= (1 << 0);
	writel(intr_val, teintr_remapped);

	iounmap(tereg_remapped);
	iounmap(teintr_remapped);

	return 0;
}

int ipc_bus_port_set(uint32_t call, uint32_t *ipc_arg, int size)
{
	unsigned int val;
	void *vdec_remapped;
	unsigned int on = !!ipc_arg[0];

	if (BTOP_VDEC1_M1 == 0x0)
		return 0;

	vdec_remapped = ioremap(BTOP_VDEC1_M1, 16);

	if (on) {
		/* btop vdec1_m1 */
		val = ioread32(vdec_remapped);
		val |= (0x44 << 20) | (0x44 << 4);
		iowrite32(val, vdec_remapped);
		val = ioread32(vdec_remapped + 8);
		val |= (0x22 << 16);
		iowrite32(val, vdec_remapped + 8);
		val = ioread32(vdec_remapped + 12);
		val |= (0x22 << 16);
		iowrite32(val, vdec_remapped + 12);
	} else {
		/* btop vdec1_m1 */
		val = ioread32(vdec_remapped + 8);
		val &= ~(0x22 << 16);
		iowrite32(val, vdec_remapped + 8);
		val = ioread32(vdec_remapped + 12);
		val &= ~(0x22 << 16);
		iowrite32(val, vdec_remapped + 12);
	}

	iounmap(vdec_remapped);

	return 0;
}

int ipc_clockgate(uint32_t call, uint32_t *ipc_arg, int size)
{
	unsigned int mod = ipc_arg[0];
	int on = !!ipc_arg[1];
	unsigned int offset = ipc_arg[2];

	/* select */
	if (offset == E_CLOCK_SEL) {
		if (vdec_chip() == VDEC_CHIP_E60 && mod == vdec_clockgate_vdec0_g1) {
			unsigned int vdec0_syn_base = 0xc9803000;
			unsigned int val;
			void *remapped;
			remapped = ioremap(vdec0_syn_base, 16);

			val = ioread32(remapped + offset);
			val &= ~(0x2 << 8 | 0x3 << 0);
			val |= on ? (0x0) : (0x2 << 8 | 0x3 << 0); /* on=h264, !on=mpeg2 */
			iowrite32(val, remapped + offset);

			iounmap(remapped);
		}
	}
	/* reset */
	else if (offset == E_SWRST) {
		if (vdec_chip() == VDEC_CHIP_O20 && mod == vdec_rst_vdec2_av1) {
			/* crg reset on hangup : SICDTV-7396 */
			unsigned int flush_base = 0xc9c20530;
			unsigned int status;
			unsigned int base = 0xc9c20000;
			void *remapped = NULL;
			void *flush_remapped = NULL;

			remapped = ioremap(base, 16);
			if (!remapped) {
				logm_warning(ipc_vdummy, "remap failed\n");
				return -1;
			}

			flush_remapped = ioremap(flush_base, 16);
			if (!flush_remapped) {
				logm_warning(ipc_vdummy, "flush remap failed\n");
				iounmap(remapped);
				return -1;
			}

			iowrite32(0x0, flush_remapped);
			iowrite32(0x1, flush_remapped + 8);
			do {
				status = ioread32(flush_remapped + 0xc);
			} while (status == 0);

			iowrite32(0x3, remapped + offset);
			iowrite32(0x0, remapped + offset);
			iounmap(remapped);

			iowrite32(0x0, flush_remapped + 8);
			iowrite32(0x11, flush_remapped);
			iounmap(flush_remapped);
		} else if (mod < vdec_rst_mod_max) {
			/* O20 reset guide : SDVDEC-193(hevc) */
			/* E60 reset guide : SDVDEC-163(av1)/193(hevc)/277(vp9) */
			const struct {
				uint32_t m0;
				uint32_t m1;
				uint32_t crg;
				uint32_t ip_gat;
				uint32_t ip_rst;
			} syn[vdec_rst_mod_max] =
			/* clang-format off */
#if defined(CHIP_NAME_o20)
			{
				/* vdec0_vd vdec0_hevc vdec1_g1 */
				{ 0, }, { 0, }, { 0, },
				/* vdec1_hevc */
				{ 0xc9c71330, 0xc9c71530, 0xc9c71000, 0x6c1, 0x8f },
				/* vdec2_av1 vdec2a_hevc vdec2b_hevc vdec3a_av1 vdec3b_av1 */
				{ 0, }, { 0, }, { 0, }, { 0, }, { 0, }
			};
#elif defined(CHIP_NAME_e60)
			{
				/* vdec0_vd vdec0_hevc vdec1_g1 */
				{ 0, }, { 0, }, { 0, },
				/* vdec1_hevc */
				{ 0xc9812930, 0xc9813130, 0xc9812000, 0x58d, 0x18f },
				/* vdec2_av1 */
				{ 0, },
				/* vdec2a_hevc */
				{ 0xc9862930, 0xc9863130, 0xc9862000, 0x24e, 0x48e },
				/* vdec2b_hevc */
				{ 0xc9872930, 0xc9873130, 0xc9872000, 0x24e, 0x48e },
				/* vdec3a_av1 */
				{ 0xc9881930, 0xc9882130, 0xc9881000, 0x0, 0x5 },
				/* vdec3b_av1 */
				{ 0xc9891930, 0xc9892130, 0xc9891000, 0x0, 0x5 },
			};
#else
			{ 0, };
#endif
			/* clang-format on */
			if (syn[mod].m0 != 0) {
				uint32_t val;
				unsigned int status_m0;
				unsigned int status_m1;
				void *flush_m0_remapped = NULL;
				void *flush_m1_remapped = NULL;
				void *remapped = NULL;

				flush_m0_remapped = ioremap(syn[mod].m0, 16);
				if (!flush_m0_remapped) {
					logm_warning(ipc_vdummy, "flush m0 remap failed\n");
					return -1;
				}

				flush_m1_remapped = ioremap(syn[mod].m1, 16);
				if (!flush_m1_remapped) {
					logm_warning(ipc_vdummy, "flush m1 remap failed\n");
					iounmap(flush_m0_remapped);
					return -1;
				}

				remapped = ioremap(syn[mod].crg, 16);
				if (!remapped) {
					logm_warning(ipc_vdummy, "remap failed\n");
					iounmap(flush_m1_remapped);
					iounmap(flush_m0_remapped);
					return -1;
				}

				logm_warning(ipc_vdummy, "b4 rst %d flush m0:%x m1:%x\n", mod,
							 ioread32(flush_m0_remapped),
							 ioread32(flush_m1_remapped));

				/* 1. flush gating enable */
				iowrite32(0x0, flush_m0_remapped);
				iowrite32(0x0, flush_m1_remapped);
				logm_info(ipc_vdummy, "gating enable\n");

				/* 2. axi flush enable */
				iowrite32(0x1, flush_m0_remapped + 0x8);
				iowrite32(0x1, flush_m1_remapped + 0x8);
				logm_info(ipc_vdummy, "flush enable\n");

				/* 3. wait for flush done */
				do {
					status_m0 = ioread32(flush_m0_remapped + 0xc);
					status_m1 = ioread32(flush_m1_remapped + 0xc);
				} while (status_m0 == 0 || status_m1 == 0);
				logm_info(ipc_vdummy, "flush done\n");

				/* 4. ip gating */
				val = ioread32(remapped);
				val |= syn[mod].ip_gat;
				iowrite32(val, remapped);
				logm_info(ipc_vdummy, "ip gating done\n");

				/* 5. ip reset */
				iowrite32(syn[mod].ip_rst, remapped + offset);
				iowrite32(0x0, remapped + offset);
				logm_info(ipc_vdummy, "ip reset done\n");

				/* 6. ip release */
				val &= (~syn[mod].ip_gat);
				iowrite32(val, remapped);
				logm_info(ipc_vdummy, "ip release done\n");

				/* 7. axi flush disable */
				iowrite32(0x0, flush_m0_remapped + 0x8);
				iowrite32(0x0, flush_m1_remapped + 0x8);
				logm_info(ipc_vdummy, "flush disable\n");

				/* 8. flush gating disable */
				iowrite32(0x11, flush_m0_remapped);
				iowrite32(0x11, flush_m1_remapped);
				logm_info(ipc_vdummy, "gating disable\n");

				status_m0 = ioread32(flush_m0_remapped);
				status_m1 = ioread32(flush_m1_remapped);
				logm_warning(ipc_vdummy, "after rst %d flush m0:%x m1:%x\n",
							 mod, status_m0, status_m1);

				iounmap(remapped);
				iounmap(flush_m1_remapped);
				iounmap(flush_m0_remapped);
			}
		}
	}

	logm_info(ipc_vdummy, "mod%d on%d offset%d\n", mod, on, offset);

	return 0;
}

int ipc_audioinf_get_basetime(unsigned int *priv, unsigned int *arg, int size)
{
	int port;
	unsigned int stc, pts;

	port = arg[0];
	stc = pts = 0;

#ifndef CONFIG_VDEC_ON_FPGA
	AV_LipSync_HAL_Adec_GetBase(port, &stc, &pts);
#endif

	arg[2] = stc;
	arg[3] = pts;
	logm_info(ipc_vdummy, "audio%d, basestc 0x%08x, basepts 0x%08x\n", port,
			  stc, pts);

	return 0;
}

static int ipc_handler(struct ipc *ipc, void *data, int size)
{
	struct ipc_param_arg *arg = data;

	if (size < sizeof(struct ipc_param_arg)) {
		logm_error(ipc_vdummy, "Oops? size %d\n", size);
		return -1;
	}

	logm_debug(ipc_vdummy, "got %c%c%c%c(%x), priv %x, size %d\n",
			   (arg->call >> 0) & 0xff, (arg->call >> 8) & 0xff,
			   (arg->call >> 16) & 0xff, (arg->call >> 24) & 0xff, arg->call,
			   arg->priv, size);

	if (arg->call < ipc_remote_call_last) {
		ipc_call_func_t func;
		unsigned int *ipc_arg = (unsigned int *)(arg + 1);
		int ret;

		func = ipc_remote_call_func(arg->call);

		logm_debug(ipc_vdummy, "call %s()\n", ipc_remote_call_name(arg->call));
		ret = func(arg->priv, ipc_arg, size - sizeof(uint32_t) * 2);
		logm_debug(ipc_vdummy, "call %s(). ret:%x\n",
				   ipc_remote_call_name(arg->call), ret);

		return ret;
	}

	ipc_dump(data, size);

	return 0;
}

static int reset_count;
module_param(reset_count, int, 0444);

static int reset_vdec(void)
{
	logm_info(ipc_vdummy, "vdec mcu reset. count %d\n", reset_count);
	reset_count++;

	remove_hmalist_all();
	ipc_reset(ipc);

	/* wake up all polling process */
	wake_up_all_priv_list();

	return 0;
}

static void fwload_event(const char *name, fwload_event_t event)
{
	if (event != fwload_event_reset)
		return;

	reset_vdec();

	return;
}

static int ping_number, ping_number_received;
static int ping_timeout_count;
static int ping_gap = 3000;
module_param(ping_gap, int, 0644);
static void ping_expired(unsigned long arg);
static DEFINE_TIMER(ping_timer, ping_expired, 0, 0);
static DEFINE_SPINLOCK(ping_lock);

static void send_ping(void)
{
	volatile unsigned int *ipc_base = ipc->ipc_base;

	if (ipc_base[0]) {
		ping_number++;
		logm_noti(ipc_vdummy, "send ping %d\n", ping_number);

		ipc_send(ipc, ipc_vdec_type_ping, 0, ping_number, 0, NULL);
	} else
		logm_noti(ipc_vdummy, "mcu is not running.\n");

	mod_timer(&ping_timer, jiffies + HZ * ping_gap * VDEC_HW_RATE / 1000);
}

static int do_reset = 1;
module_param(do_reset, int, 0644);

static void ping_check(struct work_struct *work)
{
	if (do_reset && ping_timeout_count >= 2) {
		volatile unsigned int *ipc_base = ipc->ipc_base;
		if (ipc_base[0])
			logm_error(ipc_vdummy, "reset vdec MCU...\n");

		fwload_reset("vdec");
	}

	send_ping();
}
static DECLARE_WORK(ping_check_work, ping_check);

static void ping_expired(unsigned long arg)
{
	volatile unsigned int *ipc_base = ipc->ipc_base;
	unsigned long flag;

	spin_lock_irqsave(&ping_lock, flag);

	if (ping_number != ping_number_received) {
		ping_timeout_count++;
		logm_error(ipc_vdummy, "MCU ping timeout. number:%d, count:%d\n",
				   ping_number, ping_timeout_count);

		ping_number_received = ping_number;
	} else if (!ipc_base[0]) {
		ping_timeout_count++;
	} else
		ping_timeout_count = 0;

	queue_work(system_freezable_wq, &ping_check_work);

	spin_unlock_irqrestore(&ping_lock, flag);
}

static int ipc_handler_irq(struct ipc *ipc, uint32_t type,
						   uint32_t target_number, uint32_t offs, uint32_t size)
{
	uint32_t vdec = target_number;
	unsigned long flag;
	struct vdec_priv *p = NULL;

	static uint32_t audio_stc[4];

	logm_debug(ipc_vdummy, "got??!! type%d, target%d, offs%d, size%d\n", type,
			   target_number, offs, size);

	if (!vdec) {
		switch (type) {
		case ipc_vdec_type_pong:
			spin_lock_irqsave(&ping_lock, flag);
			logm_noti(ipc_vdummy, "got pong. %d\n", offs);
			if (offs != ping_number)
				logm_warning(ipc_vdummy,
							 "got wrong ping number. "
							 "got %d, expected %d\n",
							 offs, ping_number);

			ping_number_received = offs;
			spin_unlock_irqrestore(&ping_lock, flag);
			break;

		case ipc_vdec_type_audioinf_set_basetime_stc:
			if (offs < ARRAY_SIZE(audio_stc)) {
				logm_info(vdecd, "audio%d stc 0x%08x\n", offs, size);
				audio_stc[offs] = size;
			} else
				logm_warning(vdecd, "wrong audio stc index. %08x, %08x\n", offs,
							 size);

			break;
		case ipc_vdec_type_audioinf_set_basetime_pts:
			if (offs < ARRAY_SIZE(audio_stc)) {
#ifdef INCLUDE_KDRV_AUDIO
				extern SINT32 KDRV_AUDIO_SetBasetime(
						UINT32 index,
						LX_AUD_RENDER_PARAM_BASETIME_T * pParamBasetime);
				LX_AUD_RENDER_PARAM_BASETIME_T param;

				memset(&param, 0, sizeof(param));
				param.ui64ClockBaseTime = audio_stc[offs];
				param.ui64StreamBaseTime = size;

				logm_info(vdecd, "audio%d, basestc %08llx, basepts %08llx\n",
						  offs, param.ui64ClockBaseTime,
						  param.ui64StreamBaseTime);

				KDRV_AUDIO_SetBasetime(offs, &param);
#endif
			} else
				logm_warning(vdecd, "wrong audio pts index. %08x, %08x\n", offs,
							 size);

			break;

		case ipc_vdec_type_audioinf_playto: {
#ifdef INCLUDE_KDRV_AUDIO
			extern SINT32 KDRV_AUDIO_SetPlayToPts(UINT32 index, UINT32 pts);

			logm_info(vdecd, "audio%d, play to 0x%08x\n", offs, size);

			KDRV_AUDIO_SetPlayToPts(offs, size);
#endif
			break;
		}
		default:
			logm_warning(ipc_vdummy, "unknown type. %d\n", type);
			break;
		}

		return 0;
	}

	/* vdec, vo driver actions */
	p = query_priv_list(vdec);

	if (p == NULL) {
		logm_warning(ipc_vdummy, "unknown vdec or vo instance. %x\n", vdec);
		return -1;
	}

	switch (type) {
	case ipc_vdec_type_poll_vdec:
		logm_debug(vdecd, "vdec:%x, change poll. %x->%x(%s%s%s%s%s)\n", p->vdec,
				   p->vdec_poll, offs, (offs & POLLIN) ? "IN" : "",
				   (offs & POLLIN) && (offs & POLLOUT) ? "," : "",
				   (offs & POLLOUT) ? "OUT" : "",
				   (offs & POLLOUT) && (offs & POLLERR) ? "," : "",
				   (offs & POLLERR) ? "ERR" : "");
		p->vdec_poll = offs;

		if (p->process_poll)
			p->process_poll(p);
		else
			wake_up_all(&p->vdec_poll_wq);

		break;

	case ipc_vdec_type_poll_vo:
		logm_debug(vod, "vo:%x, change poll. %x->%x(%s%s%s%s%s)\n", p->vo,
				   p->vo_poll, offs, (offs & POLLIN) ? "IN" : "",
				   (offs & POLLIN) && (offs & POLLOUT) ? "," : "",
				   (offs & POLLOUT) ? "OUT" : "",
				   (offs & POLLOUT) && (offs & POLLERR) ? "," : "",
				   (offs & POLLERR) ? "ERR" : "");
		p->vo_poll = offs;
		wake_up_all(&p->vo_poll_wq);
		break;

	default:
		logm_warning(ipc_vdummy, "unknown type. %d\n", type);
		break;
	}

	return 0;
}

static int ipc_handler_ioctl(struct ipc *ipc, unsigned int cmd,
							 unsigned long arg)
{
	logm_debug(ipc_vdummy, "cmd %08x, arg %08lx\n", cmd, arg);

	switch (cmd) {
	default:
		logm_warning(ipc_vdummy, "unknown cmd. %08x, %08lx\n", cmd, arg);
		return -1;

	case C('u', 'a', 'r', 't'):
		logm_noti(ipc_vdummy, "switch uart to ARM\n");
#ifndef CONFIG_VDEC_ON_FPGA
#if defined(CHIP_NAME_o18)
		CTOP_CTRL_O18A0_RdFL(CTOP_SRE, ctr01);
		CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr01, uart0_sel, 1);
		CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr01, rx_sel_vdec0, 0);
		CTOP_CTRL_O18A0_WrFL(CTOP_SRE, ctr01);
#elif defined(CHIP_NAME_m17)
		CTOP_CTRL_M17A0_RdFL(FMS, ctop_fms_r04);
		CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r04, uart0_sel, 1);
		CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r04, rx_sel_vdec0, 0);
		CTOP_CTRL_M17A0_WrFL(FMS, ctop_fms_r04);
#elif defined(CHIP_NAME_m19)
		CTOP_CTRL_M19Ax_RdFL(CTOP_GBM, ctop_gbm0_r04);
		CTOP_CTRL_M19Ax_Wr01(CTOP_GBM, ctop_gbm0_r04, reg_uart0_sel, 1);
		CTOP_CTRL_M19Ax_WrFL(CTOP_GBM, ctop_gbm0_r04);
#elif defined(CHIP_NAME_o20)
		CTOP_CTRL_O20Ax_RdFL(CTOP_ATG, uart_mux);
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, uart_mux, reg_uart0_sel, 1);
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, uart_mux, reg_uart1_sel, 0);
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, uart_mux, reg_uart2_sel, 1);
		CTOP_CTRL_O20Ax_WrFL(CTOP_ATG, uart_mux);
#elif defined(CHIP_NAME_e60)
		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_WOV, syn_wov37);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov37, reg_micom_uart_sel0, 0);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_WOV, syn_wov37);
		switch (arg) {
		case 0:
			CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_SRE, syn_sre_05);
			if ((lx_chip_rev() & 0xff) < 0xb0) {
				CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_05,
									 reg_main_uart_sel0, 1);
			} else {
				CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_05,
									 reg_main_uart_sel3, 1);
			}
			CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_SRE, syn_sre_05);
			break;
		case 3:
			CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_SRE, syn_sre_05);
			if ((lx_chip_rev() & 0xff) < 0xb0) {
				CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_05,
									 reg_main_uart_sel0, 1);
			} else {
				CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_05,
									 reg_main_uart_sel0, 0);
			}
			CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_SRE, syn_sre_05);
			break;
		default:
			break;
		}
#endif
#endif /* CONFIG_VDEC_ON_FPGA */
		return 0;

	case C('j', 't', 'a', 'g'):
		logm_noti(ipc_vdummy, "switch jtag port %ld\n", arg);
#ifndef CONFIG_VDEC_ON_FPGA
#if defined(CHIP_NAME_o18)
		CTOP_CTRL_O18A0_RdFL(CTOP_SRE, ctr00);

		switch (arg) {
		default:
			CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr00, jtag0_sel, 0);
			CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr00, jtag_sel_vdec, 0);
			break;
		case 0:
			CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr00, jtag0_sel, 4);
			CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr00, jtag_sel_vdec, 1);
			break;
		case 1:
			CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr00, jtag1_sel, 0);
			CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr00, jtag_sel_vdec, 0);
			break;
		case 2: // Only enable jtag for ARM
			break;
		}
		CTOP_CTRL_O18A0_WrFL(CTOP_SRE, ctr00);
#elif defined(CHIP_NAME_m17)
		CTOP_CTRL_M17A0_RdFL(FMS, ctop_fms_r05);
		switch (arg) {
		default:
			CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r05, jtag0_sel, 0);
			CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r05, jtag_sel_vdec0, 0);
			break;
		case 0:
			CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r05, jtag0_sel, 3);
			CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r05, jtag_sel_vdec0, 1);
			break;
		case 1:
			CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r05, jtag0_sel, 0);
			CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r05, jtag_sel_vdec0, 0);
			break;
		}
		CTOP_CTRL_M17A0_WrFL(FMS, ctop_fms_r05);
#elif defined(CHIP_NAME_m19)
		CTOP_CTRL_M19Ax_RdFL(CTOP_GBM, ctop_gbm0_r01);
		switch (arg) {
		default:
			CTOP_CTRL_M19Ax_Wr01(CTOP_GBM, ctop_gbm0_r01, reg_jtag0_sel, 0);
			break;
		case 0:
			CTOP_CTRL_M19Ax_Wr01(CTOP_GBM, ctop_gbm0_r01, reg_jtag0_sel, 3);
			break;
		case 1:
			CTOP_CTRL_M19Ax_Wr01(CTOP_GBM, ctop_gbm0_r01, reg_jtag0_sel, 0);
			break;
		}
		CTOP_CTRL_M19Ax_WrFL(CTOP_GBM, ctop_gbm0_r01);
#elif defined(CHIP_NAME_o20)
		CTOP_CTRL_O20Ax_RdFL(CTOP_ATG, jtag_mux);
		switch (arg) {
		default:
			CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, jtag_mux, reg_jtag0_sel, 0);
			CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, jtag_mux, reg_jtag1_sel, 0);
			CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, jtag_mux, reg_jtag2_sel, 0);
			break;
		case 0:
			CTOP_CTRL_O20Ax_RdFL(CTOP_ND0, enable01);
			CTOP_CTRL_O20Ax_Wr01(CTOP_ND0, enable01, reg_jtag0_disable, 0);
			CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, jtag_mux, reg_jtag0_sel, 2);
			CTOP_CTRL_O20Ax_WrFL(CTOP_ND0, enable01);
			break;
		case 1:
			CTOP_CTRL_O20Ax_RdFL(CTOP_FMS, iosel);
			CTOP_CTRL_O20Ax_Wr01(CTOP_FMS, iosel, reg_jtag1_disable, 0);
			CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, jtag_mux, reg_jtag1_sel, 2);
			CTOP_CTRL_O20Ax_WrFL(CTOP_FMS, iosel);
			break;
		case 2:
			CTOP_CTRL_O20Ax_RdFL(CTOP_FME1, iomux_disable01);
			CTOP_CTRL_O20Ax_Wr01(CTOP_FME1, iomux_disable01, reg_jtag2_disable,
								 0);
			CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, jtag_mux, reg_jtag2_sel, 2);
			CTOP_CTRL_O20Ax_WrFL(CTOP_FME1, iomux_disable01);
			break;
		}
		CTOP_CTRL_O20Ax_WrFL(CTOP_ATG, jtag_mux);
#elif defined(CHIP_NAME_e60)
		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_SRE, syn_sre_06);
		switch (arg) {
		default:
			CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_06, reg_main_jtag_sel0,
								 0);
			CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_06, reg_main_jtag_sel1,
								 0);
			CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_06, reg_main_jtag_sel2,
								 0);
			break;
		case 0:
			CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_06, reg_main_jtag_sel0,
								 11);
			break;
		case 1:
			CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_06, reg_main_jtag_sel1,
								 11);
			break;
		case 2:
			CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_06, reg_main_jtag_sel2,
								 11);

			break;
		}
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_SRE, syn_sre_06);

#endif
#endif /* CONFIG_VDEC_ON_FPGA */
		return 0;
	}
}

static int vdec_major = 161;
module_param(vdec_major, int, 0644);

static int vo_major = 1818;
module_param(vo_major, int, 0644);

extern int v4l2_vdo_device_init(struct v4l2_vdec *vdec);
extern struct v4l2_file_operations v4l2_vdec_fops;
extern struct v4l2_ioctl_ops v4l2_vdec_ioctl_ops;
struct workqueue_struct *v4l2_vdec_wq;

static int probe(struct platform_device *dev)
{
	int ret;
	struct v4l2_vdec *vdec;
	struct proc_dir_entry *proc_entry = NULL;
	extern struct proc_dir_entry *OS_PROC_GetLinuxTvEntry(void);

	logm_info(ipc_vdummy, "ipc probe\n");

	v4l2_vdec_wq = alloc_workqueue("v4l2_vdec",
#ifdef __XTENSA__
								   0,
#else
								   WQ_HIGHPRI,
#endif
								   0);
	BUG_ON(!v4l2_vdec_wq);

	vdec = kzalloc(sizeof(struct v4l2_vdec), GFP_KERNEL);
	if (!vdec) {
		logm_error(ipc_vdummy, "kzalloc fail\n");
		return -ENOMEM;
	}

	ret = v4l2_device_register(&dev->dev, &vdec->v4l2_vdec_dev);
	if (ret) {
		logm_error(ipc_vdummy, "v4l2_device_register failed %d\n", ret);
		return ret;
	}

	vdec->vdec_vdev = video_device_alloc();
	if (!vdec->vdec_vdev) {
		logm_error(ipc_vdummy, "video_device_alloc fail\n");
		ret = -ENOMEM;
		goto fail;
	}

	memset(&vdec->vdec_info, 0, sizeof(struct vdec_info));
	vdec->vdec_info.vtp = 0xff;
	vdec->vdec_info.vdec = 0xff;

	platform_set_drvdata(dev, vdec);
	video_set_drvdata(vdec->vdec_vdev, vdec);

	vdec->vdec_vdev->release = video_device_release;
	vdec->vdec_vdev->fops = &v4l2_vdec_fops;
	vdec->vdec_vdev->ioctl_ops = &v4l2_vdec_ioctl_ops;
	vdec->vdec_vdev->v4l2_dev = &vdec->v4l2_vdec_dev;
	vdec->vdec_vdev->vfl_dir = VFL_DIR_M2M;
	strlcpy(vdec->vdec_vdev->name, "v4l2_vdec", sizeof(vdec->vdec_vdev->name));

	ret = video_register_device(vdec->vdec_vdev, VFL_TYPE_GRABBER,
								V4L2_VDEC_MINOR_NUMBER);
	if (ret) {
		logm_error(ipc_vdummy, "video_register_device fail\n");
		goto fail;
	}
	logm_info(ipc_vdummy, "%s device registered as /dev/video%d\n",
			  vdec->vdec_vdev->name, vdec->vdec_vdev->num);

	v4l2_vdo_device_init(vdec);

	proc_entry = OS_PROC_GetLinuxTvEntry();

	vdec->vdec_proc_entry = proc_mkdir("v4l2_vdec", proc_entry);

	return ret;

fail:
	if (vdec->vdec_vdev)
		kfree(vdec->vdec_vdev);

	v4l2_device_unregister(&vdec->v4l2_vdec_dev);

	return ret;
}

static int remove(struct platform_device *dev)
{
	struct v4l2_vdec *vdec;

	logm_info(ipc_vdummy, "...\n");

	vdec = platform_get_drvdata(dev);

	video_unregister_device(vdec->vdec_vdev);

	v4l2_device_unregister(&vdec->v4l2_vdec_dev);

	return 0;
}

/* suspend to ram */
static uint32_t *ipc_registers;
static int suspend_noirq(void)
{
	unsigned long start, now;

	printk("vdec: suspend_noirq...\n");

	/* send ipc to xtensa */
	ipc_send(ipc, ipc_vdec_type_suspend, 0, 0, 0, NULL);

	/* wait xtensa suspend... */
	start = jiffies;
	do {
		volatile uint32_t *resume_addr;

		resume_addr = ((uint32_t *)ipc->ipc_base) + 0x80 / 4;

		if (*resume_addr != 0) {
			printk("vdec: xtensa suspended. resume at 0x%x\n", *resume_addr);
			break;
		}

		now = jiffies;
		if (now - start > HZ) {
			printk(KERN_ERR "vdec: cannot stop xtensa. failed.\n");
			return -1;
		}
	} while (1);

	/* xtensa ipc register backup */
	ipc_registers = kmalloc(0x100, GFP_ATOMIC);
	if (!ipc_registers) {
		printk(KERN_ERR "vdec: cannot allocate register backup memory.\n");
		return -ENOMEM;
	}

	memcpy(ipc_registers, ipc->ipc_base, 0x100);

	printk("vdec: suspend_noirq done.\n");

	return 0;
}

static int resume_noirq(void)
{
	printk("vdec: resume_noirq...\n");

	/* restore ipc register */
	if (!ipc_registers) {
		printk(KERN_ERR "vdec: Oops\n");
		return -1;
	}
	memcpy(ipc->ipc_base, ipc_registers, 0x100);
	kfree(ipc_registers);
	ipc_registers = NULL;

	/* kick xtensa */

	printk("vdec: resume_noirq done.\n");

	return 0;
}

/* hivernation */
static uint32_t *freeze_backup;

static int force_freeze = 0;
module_param(force_freeze, int, 0644);

static int freeze(void)
{
	printk("vdec: freeze...\n");

	if (empty_priv_list())
		goto proceed_freeze;

	if (force_freeze) {
		printk(KERN_INFO "vdec: force freeze.\n");
		goto proceed_freeze;
	}

	/* cannot freeze */
	printk(KERN_ERR "vdec: Cannot freeze!\n");
	return -1;

proceed_freeze:
	freeze_backup = kmalloc(0x100, GFP_ATOMIC);
	if (!freeze_backup) {
		printk(KERN_ERR "vdec: no memory. failed.\n");
		return -1;
	}

	/* backup all IPC registers */
	memcpy(freeze_backup, ipc->ipc_base, 0x100);

	printk("vdec: freeze done.\n");

	return 0;
}

static int thaw(void)
{
	printk("vdec: thaw...\n");

	if (!freeze_backup) {
		printk(KERN_ERR "vdec: Oops\n");
		return -1;
	}

	kfree(freeze_backup);
	freeze_backup = NULL;

	return 0;
}

static int restore_noirq(void)
{
	printk("vdec: restore_noirq...\n");
	reset_vdec();

	/* restore all IPC registers */
	memcpy(ipc->ipc_base, freeze_backup, 0x100);
	kfree(freeze_backup);
	freeze_backup = NULL;

	return 0;
}

/* common prepare/complete for suspend_to_ram/hivernation */
static int prepare(void)
{
	printk("vdec: prepare...\n");

	printk("vdec: stop ping\n");
	del_timer(&ping_timer);
	flush_workqueue(system_wq);

	return 0;
}

static void _complete(void)
{
	printk("vdec: complete...\n");

	printk("vdec: send ping\n");
	ping_number_received = ping_number;
	ping_timeout_count = 0;
	send_ping();

	return;
}

extern int v4l2_vdec_suspend(struct device *dev);
static int vdec__prepare(struct device *dev)
{
	printk("%s\n", __func__);
	return prepare();
}
static void vdec__complete(struct device *dev)
{
	printk("%s\n", __func__);
	_complete();
}
static int vdec__suspend(struct device *dev)
{
	v4l2_vdec_suspend(dev);
	printk("%s\n", __func__);
	return 0;
}
static int vdec__resume(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}
static int vdec__freeze(struct device *dev)
{
	printk("%s\n", __func__);
	return freeze();
}
static int vdec__thaw(struct device *dev)
{
	printk("%s\n", __func__);
	return thaw();
}
static int vdec__poweroff(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}
static int vdec__restore(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}
static int vdec__suspend_late(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}
static int vdec__resume_early(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}
static int vdec__freeze_late(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}
static int vdec__thaw_early(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}
static int vdec__poweroff_late(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}
static int vdec__restore_early(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}
static int vdec__suspend_noirq(struct device *dev)
{
	printk("%s\n", __func__);
	return suspend_noirq();
}
static int vdec__resume_noirq(struct device *dev)
{
	printk("%s\n", __func__);
	return resume_noirq();
}
static int vdec__freeze_noirq(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}
static int vdec__thaw_noirq(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}
static int vdec__poweroff_noirq(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}
static int vdec__restore_noirq(struct device *dev)
{
	printk("%s\n", __func__);
	return restore_noirq();
}
static int vdec__runtime_suspend(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}
static int vdec__runtime_resume(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}
static int vdec__runtime_idle(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static struct dev_pm_ops pm_ops = {
	.prepare = vdec__prepare,
	.complete = vdec__complete,
	.suspend = vdec__suspend,
	.resume = vdec__resume,
	.freeze = vdec__freeze,
	.thaw = vdec__thaw,
	.poweroff = vdec__poweroff,
	.restore = vdec__restore,
	.suspend_late = vdec__suspend_late,
	.resume_early = vdec__resume_early,
	.freeze_late = vdec__freeze_late,
	.thaw_early = vdec__thaw_early,
	.poweroff_late = vdec__poweroff_late,
	.restore_early = vdec__restore_early,
	.suspend_noirq = vdec__suspend_noirq,
	.resume_noirq = vdec__resume_noirq,
	.freeze_noirq = vdec__freeze_noirq,
	.thaw_noirq = vdec__thaw_noirq,
	.poweroff_noirq = vdec__poweroff_noirq,
	.restore_noirq = vdec__restore_noirq,
	.runtime_suspend = vdec__runtime_suspend,
	.runtime_resume = vdec__runtime_resume,
	.runtime_idle = vdec__runtime_idle,
};

static struct platform_driver platform_driver =
{
	.probe = probe,
	.remove = remove,
	//.suspend = suspend,
	//.resume = resume,
	.driver =
	{
		.name = "vdec",
		.pm = &pm_ops,
	},
};

static struct platform_device platform_device = {
	.name = "vdec",
	.id = -1,
};

static int init = 1;
module_param(init, int, 0640);

extern struct file_operations vdec_fops;
extern struct file_operations vo_fops;

static int init_driver(void)
{
	int ret;
	volatile unsigned int *ipc_base;

	printk("vdec dummy init.\n");

	if (!init) {
		logm_error(ipc_vdummy, "no init flag. do not init.\n");
		return -1;
	}

	/* character device */
	ret = register_chrdev(vdec_major, "vdec", &vdec_fops);
	if (ret < 0) {
		logm_error(ipc_vdummy, "vdec register_chrdev failed.\n");
		return ret;
	}
	if (vdec_major == 0) {
		vdec_major = ret;
		logm_info(ipc_vdummy, "vdec major %d\n", ret);
	}

	ret = register_chrdev(vo_major, "vo", &vo_fops);
	if (ret < 0) {
		logm_error(ipc_vdummy, "vo register_chrdev failed.\n");
		return ret;
	}
	if (vo_major == 0) {
		vo_major = ret;
		logm_info(ipc_vdummy, "vo major %d\n", ret);
	}

	{
		struct class *class = NULL;

		class = class_create(THIS_MODULE, "vdec");
		device_create(class, NULL, MKDEV(vdec_major, 0), NULL, "vdec");

		class = class_create(THIS_MODULE, "vo");
		device_create(class, NULL, MKDEV(vo_major, 0), NULL, "vo");
	}

	ret = platform_device_register(&platform_device);
	if (ret) {
		logm_error(ipc_vdummy, "platform_device_register failed, %d\n", ret);
		goto failed;
	}

	ret = platform_driver_register(&platform_driver);
	if (ret) {
		logm_error(ipc_vdummy, "platform_driver_register failed, %d\n", ret);
		goto failed;
	}

#ifndef CONFIG_VDEC_ON_FPGA
	AV_LipSync_HAL_Init();
#endif

	ipc = ipc_vdec_init(ipc_handler, ipc_handler_irq, ipc_handler_ioctl, NULL);
	if (ipc == NULL) {
		logm_error(ipc_vdummy, "Oops\n");
		goto failed;
	}

	ipc_base = ipc->ipc_base;
	ipc_base[0x0c / 4] = lx_chip_rev() & 0x00ff;

	lproc_init(ipc);

	fwload_register_callback("vdec", fwload_event);

	/* send ping */
	send_ping();

	return 0;

failed:
	unregister_chrdev(vdec_major, "vdec");

	return ret;
}

static void exit_driver(void)
{
	printk("vdec dummy exit.\n");

	ipc_vdec_exit();

	unregister_chrdev(vdec_major, "vdec");
}

module_init(init_driver);
module_exit(exit_driver);

MODULE_AUTHOR("LGE");
MODULE_DESCRIPTION("LG IPC driver");
MODULE_LICENSE("GPL");
