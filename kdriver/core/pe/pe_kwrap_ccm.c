/*
    SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
    Copyright(c) 2020 by LG Electronics Inc.

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public License
    version 2 as published by the Free Software Foundation.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU General Public License for more details.
*/

/** @file pe_kwrap_ccm.c
 *
 *	application interface functions for picture enhancement.
 *	These include following functions.
 *	- color correction management
 *
 *	@author		Seung-Jun, Youm(sj.youm@lge.com)
 *	@modified	Kanthiraj, S(kanthiraj.s@lge.com)
 *	@version	0.1
 *	@note
 *	@date			2011.06.11
 *	@modified date	2015.05.20
 *	@see
 */

/*----------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/semaphore.h>
#include <linux/interrupt.h>
#include <asm/io.h>
		
#include "base_types.h"
#include "os_util.h"
#include "debug_util.h"
		
#include "pe_def.h"

#include "pe_ccm.h"

#include "pe_kwrap.h"
#include "pe_kwrap_def.h"

/*----------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------*/
extern UINT32 g_pe_kwrap_ver_mask;

/*----------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------*/
const UINT32 g_pe_kwrap_p_gamma195[PE_KWRAP_CCM_TBL_SIZE] = {
	0,    2,    4,    6,    8,    9,   11,   12,
	14,   15,   17,   18,   20,   21,   23,   24,
	26,   27,   28,   30,   31,   33,   34,   35,
	37,   38,   39,   41,   42,   43,   45,   46,
	47,   49,   50,   51,   53,   54,   55,   57,
	58,   59,   60,   62,   63,   64,   65,   67,
	68,   69,   70,   72,   73,   74,   75,   77,
	78,   79,   80,   82,   83,   84,   85,   86,
	88,   89,   90,   91,   93,   94,   95,   96,
	97,   99,  100,  101,  102,  103,  104,  106,
	107,  108,  109,  110,  112,  113,  114,  115,
	116,  117,  119,  120,  121,  122,  123,  124,
	126,  127,  128,  129,  130,  131,  133,  134,
	135,  136,  137,  138,  139,  141,  142,  143,
	144,  145,  146,  147,  149,  150,  151,  152,
	153,  154,  155,  156,  158,  159,  160,  161,
	162,  163,  164,  165,  167,  168,  169,  170,
	171,  172,  173,  174,  176,  177,  178,  179,
	180,  181,  182,  183,  184,  185,  187,  188,
	189,  190,  191,  192,  193,  194,  195,  196,
	198,  199,  200,  201,  202,  203,  204,  205,
	206,  207,  208,  210,  211,  212,  213,  214,
	215,  216,  217,  218,  219,  220,  221,  223,
	224,  225,  226,  227,  228,  229,  230,  231,
	232,  233,  234,  235,  236,  238,  239,  240,
	241,  242,  243,  244,  245,  246,  247,  248,
	249,  250,  251,  252,  254,  255,  256,  257,
	258,  259,  260,  261,  262,  263,  264,  265,
	266,  267,  268,  269,  270,  271,  273,  274,
	275,  276,  277,  278,  279,  280,  281,  282,
	283,  284,  285,  286,  287,  288,  289,  290,
	291,  292,  293,  294,  295,  297,  298,  299,
	300,  301,  302,  303,  304,  305,  306,  307,
	308,  309,  310,  311,  312,  313,  314,  315,
	316,  317,  318,  319,  320,  321,  322,  323,
	324,  325,  326,  327,  329,  330,  331,  332,
	333,  334,  335,  336,  337,  338,  339,  340,
	341,  342,  343,  344,  345,  346,  347,  348,
	349,  350,  351,  352,  353,  354,  355,  356,
	357,  358,  359,  360,  361,  362,  363,  364,
	365,  366,  367,  368,  369,  370,  371,  372,
	373,  374,  375,  376,  377,  378,  379,  380,
	381,  382,  383,  384,  385,  386,  387,  388,
	389,  390,  391,  392,  393,  394,  395,  396,
	397,  398,  399,  400,  401,  402,  403,  404,
	405,  406,  407,  408,  409,  410,  411,  412,
	413,  414,  415,  416,  417,  418,  419,  420,
	421,  422,  423,  424,  425,  426,  427,  428,
	429,  430,  431,  432,  433,  434,  435,  436,
	437,  438,  439,  440,  441,  442,  443,  444,
	445,  446,  447,  448,  449,  450,  451,  452,
	453,  454,  455,  456,  457,  458,  459,  460,
	461,  462,  463,  464,  465,  466,  467,  468,
	469,  470,  471,  472,  473,  474,  475,  475,
	476,  477,  478,  479,  480,  481,  482,  483,
	484,  485,  486,  487,  488,  489,  490,  491,
	492,  493,  494,  495,  496,  497,  498,  499,
	500,  501,  502,  503,  504,  505,  506,  507,
	508,  509,  510,  511,  511,  512,  513,  514,
	515,  516,  517,  518,  519,  520,  521,  522,
	523,  524,  525,  526,  527,  528,  529,  530,
	531,  532,  533,  534,  535,  536,  537,  538,
	539,  539,  540,  541,  542,  543,  544,  545,
	546,  547,  548,  549,  550,  551,  552,  553,
	554,  555,  556,  557,  558,  559,  560,  561,
	562,  563,  563,  564,  565,  566,  567,  568,
	569,  570,  571,  572,  573,  574,  575,  576,
	577,  578,  579,  580,  581,  582,  583,  584,
	584,  585,  586,  587,  588,  589,  590,  591,
	592,  593,  594,  595,  596,  597,  598,  599,
	600,  601,  602,  603,  603,  604,  605,  606,
	607,  608,  609,  610,  611,  612,  613,  614,
	615,  616,  617,  618,  619,  620,  621,  621,
	622,  623,  624,  625,  626,  627,  628,  629,
	630,  631,  632,  633,  634,  635,  636,  637,
	638,  638,  639,  640,  641,  642,  643,  644,
	645,  646,  647,  648,  649,  650,  651,  652,
	653,  653,  654,  655,  656,  657,  658,  659,
	660,  661,  662,  663,  664,  665,  666,  667,
	668,  668,  669,  670,  671,  672,  673,  674,
	675,  676,  677,  678,  679,  680,  681,  682,
	683,  683,  684,  685,  686,  687,  688,  689,
	690,  691,  692,  693,  694,  695,  696,  696,
	697,  698,  699,  700,  701,  702,  703,  704,
	705,  706,  707,  708,  709,  710,  710,  711,
	712,  713,  714,  715,  716,  717,  718,  719,
	720,  721,  722,  723,  723,  724,  725,  726,
	727,  728,  729,  730,  731,  732,  733,  734,
	735,  735,  736,  737,  738,  739,  740,  741,
	742,  743,  744,  745,  746,  747,  747,  748,
	749,  750,  751,  752,  753,  754,  755,  756,
	757,  758,  759,  759,  760,  761,  762,  763,
	764,  765,  766,  767,  768,  769,  770,  770,
	771,  772,  773,  774,  775,  776,  777,  778,
	779,  780,  781,  782,  782,  783,  784,  785,
	786,  787,  788,  789,  790,  791,  792,  793,
	793,  794,  795,  796,  797,  798,  799,  800,
	801,  802,  803,  803,  804,  805,  806,  807,
	808,  809,  810,  811,  812,  813,  814,  814,
	815,  816,  817,  818,  819,  820,  821,  822,
	823,  824,  824,  825,  826,  827,  828,  829,
	830,  831,  832,  833,  834,  835,  835,  836,
	837,  838,  839,  840,  841,  842,  843,  844,
	845,  845,  846,  847,  848,  849,  850,  851,
	852,  853,  854,  854,  855,  856,  857,  858,
	859,  860,  861,  862,  863,  864,  864,  865,
	866,  867,  868,  869,  870,  871,  872,  873,
	874,  874,  875,  876,  877,  878,  879,  880,
	881,  882,  883,  883,  884,  885,  886,  887,
	888,  889,  890,  891,  892,  892,  893,  894,
	895,  896,  897,  898,  899,  900,  901,  901,
	902,  903,  904,  905,  906,  907,  908,  909,
	910,  910,  911,  912,  913,  914,  915,  916,
	917,  918,  919,  919,  920,  921,  922,  923,
	924,  925,  926,  927,  928,  928,  929,  930,
	931,  932,  933,  934,  935,  936,  937,  937,
	938,  939,  940,  941,  942,  943,  944,  945,
	946,  946,  947,  948,  949,  950,  951,  952,
	953,  954,  954,  955,  956,  957,  958,  959,
	960,  961,  962,  962,  963,  964,  965,  966,
	967,  968,  969,  970,  971,  971,  972,  973,
	974,  975,  976,  977,  978,  979,  979,  980,
	981,  982,  983,  984,  985,  986,  987,  987,
	988,  989,  990,  991,  992,  993,  994,  995,
	995,  996,  997,  998,  999,  1000, 1001, 1002,
	1003, 1003, 1004, 1005, 1006, 1007, 1008, 1009,
	1010, 1011, 1011, 1012, 1013, 1014, 1015, 1016,
	1017, 1018, 1019, 1019, 1020, 1021, 1022, 1023
};

const UINT32 g_pe_kwrap_p_gamma235[PE_KWRAP_CCM_TBL_SIZE] = {
	0,    1,    1,    2,    3,    3,    4,    5,
	6,    7,    7,    8,    9,    10,   10,   11,
	12,   13,   14,   14,   15,   16,   17,   18,
	19,   19,   20,   21,   22,   23,   24,   24,
	25,   26,   27,   28,   29,   30,   30,   31,
	32,   33,   34,   35,   36,   36,   37,   38,
	39,   40,   41,   42,   42,   43,   44,   45,
	46,   47,   48,   49,   49,   50,   51,   52,
	53,   54,   55,   56,   57,   57,   58,   59,
	60,   61,   62,   63,   64,   65,   65,   66,
	67,   68,   69,   70,   71,   72,   73,   74,
	74,   75,   76,   77,   78,   79,   80,   81,
	82,   83,   84,   84,   85,   86,   87,   88,
	89,   90,   91,   92,   93,   94,   94,   95,
	96,   97,   98,   99,   100,  101,  102,  103,
	104,  105,  106,  106,  107,  108,  109,  110,
	111,  112,  113,  114,  115,  116,  117,  118,
	119,  119,  120,  121,  122,  123,  124,  125,
	126,  127,  128,  129,  130,  131,  132,  133,
	133,  134,  135,  136,  137,  138,  139,  140,
	141,  142,  143,  144,  145,  146,  147,  148,
	149,  149,  150,  151,  152,  153,  154,  155,
	156,  157,  158,  159,  160,  161,  162,  163,
	164,  165,  166,  167,  167,  168,  169,  170,
	171,  172,  173,  174,  175,  176,  177,  178,
	179,  180,  181,  182,  183,  184,  185,  186,
	187,  188,  189,  189,  190,  191,  192,  193,
	194,  195,  196,  197,  198,  199,  200,  201,
	202,  203,  204,  205,  206,  207,  208,  209,
	210,  211,  212,  213,  214,  215,  215,  216,
	217,  218,  219,  220,  221,  222,  223,  224,
	225,  226,  227,  228,  229,  230,  231,  232,
	233,  234,  235,  236,  237,  238,  239,  240,
	241,  242,  243,  244,  245,  246,  247,  248,
	249,  249,  250,  251,  252,  253,  254,  255,
	256,  257,  258,  259,  260,  261,  262,  263,
	264,  265,  266,  267,  268,  269,  270,  271,
	272,  273,  274,  275,  276,  277,  278,  279,
	280,  281,  282,  283,  284,  285,  286,  287,
	288,  289,  290,  291,  292,  293,  294,  295,
	296,  297,  298,  299,  300,  301,  302,  303,
	304,  305,  306,  306,  307,  308,  309,  310,
	311,  312,  313,  314,  315,  316,  317,  318,
	319,  320,  321,  322,  323,  324,  325,  326,
	327,  328,  329,  330,  331,  332,  333,  334,
	335,  336,  337,  338,  339,  340,  341,  342,
	343,  344,  345,  346,  347,  348,  349,  350,
	351,  352,  353,  354,  355,  356,  357,  358,
	359,  360,  361,  362,  363,  364,  365,  366,
	367,  368,  369,  370,  371,  372,  373,  374,
	375,  376,  377,  378,  379,  380,  381,  382,
	383,  384,  385,  386,  387,  388,  389,  390,
	391,  392,  393,  394,  395,  396,  397,  398,
	399,  400,  401,  402,  403,  404,  405,  406,
	407,  408,  409,  410,  411,  412,  413,  414,
	415,  416,  417,  418,  419,  420,  421,  422,
	423,  424,  425,  427,  428,  429,  430,  431,
	432,  433,  434,  435,  436,  437,  438,  439,
	440,  441,  442,  443,  444,  445,  446,  447,
	448,  449,  450,  451,  452,  453,  454,  455,
	456,  457,  458,  459,  460,  461,  462,  463,
	464,  465,  466,  467,  468,  469,  470,  471,
	472,  473,  474,  475,  476,  477,  478,  479,
	480,  481,  482,  483,  484,  485,  486,  487,
	488,  489,  490,  491,  492,  493,  495,  496,
	497,  498,  499,  500,  501,  502,  503,  504,
	505,  506,  507,  508,  509,  510,  511,  512,
	513,  514,  515,  516,  517,  518,  519,  520,
	521,  522,  523,  524,  525,  526,  527,  528,
	529,  530,  531,  532,  533,  534,  535,  536,
	537,  538,  540,  541,  542,  543,  544,  545,
	546,  547,  548,  549,  550,  551,  552,  553,
	554,  555,  556,  557,  558,  559,  560,  561,
	562,  563,  564,  565,  566,  567,  568,  569,
	570,  571,  572,  573,  574,  575,  577,  578,
	579,  580,  581,  582,  583,  584,  585,  586,
	587,  588,  589,  590,  591,  592,  593,  594,
	595,  596,  597,  598,  599,  600,  601,  602,
	603,  604,  605,  606,  607,  608,  610,  611,
	612,  613,  614,  615,  616,  617,  618,  619,
	620,  621,  622,  623,  624,  625,  626,  627,
	628,  629,  630,  631,  632,  633,  634,  635,
	636,  637,  638,  640,  641,  642,  643,  644,
	645,  646,  647,  648,  649,  650,  651,  652,
	653,  654,  655,  656,  657,  658,  659,  660,
	661,  662,  663,  664,  665,  667,  668,  669,
	670,  671,  672,  673,  674,  675,  676,  677,
	678,  679,  680,  681,  682,  683,  684,  685,
	686,  687,  688,  689,  690,  691,  693,  694,
	695,  696,  697,  698,  699,  700,  701,  702,
	703,  704,  705,  706,  707,  708,  709,  710,
	711,  712,  713,  714,  715,  717,  718,  719,
	720,  721,  722,  723,  724,  725,  726,  727,
	728,  729,  730,  731,  732,  733,  734,  735,
	736,  737,  738,  740,  741,  742,  743,  744,
	745,  746,  747,  748,  749,  750,  751,  752,
	753,  754,  755,  756,  757,  758,  759,  760,
	762,  763,  764,  765,  766,  767,  768,  769,
	770,  771,  772,  773,  774,  775,  776,  777,
	778,  779,  780,  781,  782,  784,  785,  786,
	787,  788,  789,  790,  791,  792,  793,  794,
	795,  796,  797,  798,  799,  800,  801,  802,
	804,  805,  806,  807,  808,  809,  810,  811,
	812,  813,  814,  815,  816,  817,  818,  819,
	820,  821,  822,  824,  825,  826,  827,  828,
	829,  830,  831,  832,  833,  834,  835,  836,
	837,  838,  839,  840,  841,  842,  844,  845,
	846,  847,  848,  849,  850,  851,  852,  853,
	854,  855,  856,  857,  858,  859,  860,  861,
	863,  864,  865,  866,  867,  868,  869,  870,
	871,  872,  873,  874,  875,  876,  877,  878,
	879,  881,  882,  883,  884,  885,  886,  887,
	888,  889,  890,  891,  892,  893,  894,  895,
	896,  897,  899,  900,  901,  902,  903,  904,
	905,  906,  907,  908,  909,  910,  911,  912,
	913,  914,  915,  917,  918,  919,  920,  921,
	922,  923,  924,  925,  926,  927,  928,  929,
	930,  931,  932,  934,  935,  936,  937,  938,
	939,  940,  941,  942,  943,  944,  945,  946,
	947,  948,  949,  951,  952,  953,  954,  955,
	956,  957,  958,  959,  960,  961,  962,  963,
	964,  965,  966,  968,  969,  970,  971,  972,
	973,  974,  975,  976,  977,  978,  979,  980,
	981,  982,  984,  985,  986,  987,  988,  989,
	990,  991,  992,  993,  994,  995,  996,  997,
	998,  1000, 1001, 1002, 1003, 1004, 1005, 1006,
	1007, 1008, 1009, 1010, 1011, 1012, 1013, 1014,
	1016, 1017, 1018, 1019, 1020, 1021, 1022, 1023
};

/*----------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------*/

/*============================================================================
	Implementation Group
============================================================================*/

#define _KWRAP_PE_CCM_
/**
 * set gamma lut by specific value
 *	- input data : see PE_KWRAP_CCM_TBL_TYPE
 *
 * @param   *param [in] PE_KWRAP_CTRL_T
 * @return  OK if success, ERROR otherwise.
 * @see		func. description
 * @author
 */
int KWRAP_PE_SetGammaLutCtrl(PE_KWRAP_CTRL_T *param)
{
	int ret = RET_OK;
	UINT32 i=0, red=0, grn=0, blu=0;
	const UINT32 *p_tbl195 = g_pe_kwrap_p_gamma195;
	const UINT32 *p_tbl235 = g_pe_kwrap_p_gamma235;
	LX_PE_CCM_GAMMALUT_T ctrl;
	ctrl.data = NULL;
	do {
		CHECK_KNULL(ret, param);
		ctrl.win_id = (param->wid>LX_PE_WIN_NUM)? \
			LX_PE_WIN_0:(LX_PE_WIN_ID)param->wid;
		ctrl.size = PE_KWRAP_CCM_TBL_SIZE;
		ctrl.data = (UINT32 *)malloc(sizeof(UINT32)*ctrl.size);
		PE_CHECK_CODE(!ctrl.data, break, \
			"[%s,%d]malloc fail.\n", __F__, __L__);
		for (i=0;i<ctrl.size;i++)
		{
			switch (param->data)
			{
				case PE_KWRAP_CCM_TBL_BPS_10BIT:
					red=grn=blu=i;					break;
				case PE_KWRAP_CCM_TBL_195_10BIT:
					red=grn=blu=p_tbl195[i];			break;
				case PE_KWRAP_CCM_TBL_235_10BIT:
					red=grn=blu=p_tbl235[i];			break;
				case PE_KWRAP_CCM_TBL_RED_10BIT:
					red=i;grn=0;blu=0;				break;
				case PE_KWRAP_CCM_TBL_GRN_10BIT:
					red=0;grn=i;blu=0;				break;
				case PE_KWRAP_CCM_TBL_BLU_10BIT:
					red=0;grn=0;blu=i;				break;
				case PE_KWRAP_CCM_TBL_BPS_08BIT:
					red=grn=blu=(i>>2)<<2;			break;
				case PE_KWRAP_CCM_TBL_195_08BIT:
					red=grn=blu=(p_tbl195[i]>>2)<<2;	break;
				case PE_KWRAP_CCM_TBL_235_08BIT:
					red=grn=blu=(p_tbl235[i]>>2)<<2;	break;
				case PE_KWRAP_CCM_TBL_RED_08BIT:
					red=(i>>2)<<2;grn=0;blu=0;		break;
				case PE_KWRAP_CCM_TBL_GRN_08BIT:
					red=0;grn=(i>>2)<<2;blu=0;		break;
				case PE_KWRAP_CCM_TBL_BLU_08BIT:
					red=0;grn=0;blu=(i>>2)<<2;		break;
				default:
					red=grn=blu=i;					break;
			}
			ctrl.data[i]=(red<<20)+(grn<<10)+blu;
		}
		ret = KWRAP_PE_SetGammaLutParam((void *)&ctrl);
		PE_CHECK_CODE(ret!=RET_OK, break, \
			"[%s,%d]KWRAP_PE_SetGammaLutParam() error.\n", __F__, __L__);
	}while (0);
	if (ctrl.data)	free(ctrl.data);
	return ret;
}
/**
 * set gamma lut
 * - use input struct LX_PE_CCM_GAMMALUT_T for M14AX
 *
 * @param   *param [in] void
 * @return  OK if success, ERROR otherwise.
 * @see		func. description
 * @author
 */
int KWRAP_PE_SetGammaLutParam(void *param)
{
	int ret = RET_OK;
	PE_CHECK_KWRAP_FUNC_ON(CCM);
	PE_CHECK_OPENED();
	PE_LOCK();
	PE_TRACE_BEGIN();

	/* to avoid to make a static value too large size(UINT32 x 4 x 1024) */
	PE_KWRAP_NOTI_NOT_SUPPORTED();

	PE_TRACE_END();
	PE_UNLOCK();
	return ret;
}
/**
 * set gamma lut
 * - use input struct LX_PE_CCM_GAMMALUT_T for M14AX
 *
 * @param   *param [in/out] void
 * @return  OK if success, ERROR otherwise.
 * @see		func. description
 * @author
 */
int KWRAP_PE_GetGammaLutParam(void *param)
{
	int ret = RET_OK;
	PE_CHECK_OPENED();
	PE_LOCK();
	PE_TRACE_BEGIN();

	PE_KWRAP_NOTI_NOT_SUPPORTED();

	PE_TRACE_END();
	PE_UNLOCK();
	return ret;
}
/**
 * set pixel replacement
 * - use input struct LX_PE_CCM_PIXEL_REPLACE_T for H15, M14
 *
 * @param   *param [in] void
 * @return  OK if success, ERROR otherwise.
 * @see		func. description
 * @author
 */
int KWRAP_PE_SetPixelReplace(void *param)
{
	int ret = RET_OK;
	#ifdef PE_KWRAP_CHK_VALID_WIN_ID
	static UINT32 chk = 0x0;
	#endif
	PE_CHECK_KWRAP_FUNC_ON(CCM);
	PE_CHECK_OPENED();
	PE_LOCK();
	PE_TRACE_BEGIN();
	if (PE_KDRV_VER_O18 || PE_KDRV_VER_M17)
	{
		LX_PE_CCM_PIXEL_REPLACE_T *pp = NULL;
		#ifdef PE_KWRAP_CHK_VALID_WIN_ID
		static LX_PE_CCM_PIXEL_REPLACE_T prev[LX_PE_WIN_NUM];
		#endif
		do {
			CHECK_KNULL(ret, param);
			pp = (LX_PE_CCM_PIXEL_REPLACE_T *)param;
			PE_KWRAP_DBG_PRINT(CCM, \
				"wid:%d, r, g, b:%d, %d, %d\n", \
				pp->win_id, pp->pxl_rep_r, pp->pxl_rep_g, pp->pxl_rep_b);
			#ifdef PE_KWRAP_CHK_VALID_WIN_ID
			PE_KWRAP_CHECK_WINID(LX_PE_CCM_PIXEL_REPLACE_T, CCM);
			#endif
			ret = PE_CCM_SetPixelReplacement(pp);
			PE_CHECK_CODE(ret!=RET_OK, break, \
				"[%s,%d]PE_KWRAP_IOCTL.\n", __F__, __L__);
		}while (0);
	}
	else
	{
		PE_KWRAP_NOTI_NOT_SUPPORTED();
	}
	PE_TRACE_END();
	PE_UNLOCK();
	return ret;
}
/**
 * get pixel replacement
 * - use input struct LX_PE_CCM_PIXEL_REPLACE_T for H15, M14
 *
 * @param   *param [in/out] void
 * @return  OK if success, ERROR otherwise.
 * @see		func. description
 * @author
 */
int KWRAP_PE_GetPixelReplace(void *param)
{
	int ret = RET_OK;
	PE_CHECK_OPENED();
	PE_LOCK();
	PE_TRACE_BEGIN();
	if (PE_KDRV_VER_O18 || PE_KDRV_VER_M17)
	{
		ret = PE_CCM_GetPixelReplacement((LX_PE_CCM_PIXEL_REPLACE_T *)param);
	}
	else
	{
		PE_KWRAP_NOTI_NOT_SUPPORTED();
	}
	PE_TRACE_END();
	PE_UNLOCK();
	return ret;
}
/**
 * set white balance
 * - use input struct LX_PE_CCM_WB_T for M14AX
 *
 * @param   *param [in] void
 * @return  OK if success, ERROR otherwise.
 * @see		func. description
 * @author
 */
int KWRAP_PE_SetWhiteBalance(void *param)
{
	int ret = RET_OK;
	PE_CHECK_KWRAP_FUNC_ON(CCM);
	PE_CHECK_OPENED();
	PE_LOCK();
	PE_TRACE_BEGIN();

	PE_KWRAP_NOTI_NOT_SUPPORTED();

	PE_TRACE_END();
	PE_UNLOCK();
	return ret;
}
/**
 * get white balance
 * - use input struct LX_PE_CCM_WB_T for M14AX
 *
 * @param   *param [in/out] void
 * @return  OK if success, ERROR otherwise.
 * @see		func. description
 * @author
 */
int KWRAP_PE_GetWhiteBalance(void *param)
{
	int ret = RET_OK;
	PE_CHECK_OPENED();
	PE_LOCK();
	PE_TRACE_BEGIN();

	PE_KWRAP_NOTI_NOT_SUPPORTED();

	PE_TRACE_END();
	PE_UNLOCK();
	return ret;
}
/**
 * set auto correction
 * - use input struct LX_PE_CCM_AUTO_CR_T for H15, M14
 *
 * @param   *param [in] void
 * @return  OK if success, ERROR otherwise.
 * @see		func. description
 * @author
 */
int KWRAP_PE_SetAutoCorrection(void *param)
{
	int ret = RET_OK;
	PE_CHECK_KWRAP_FUNC_ON(CCM);
	PE_CHECK_OPENED();
	PE_LOCK();
	PE_TRACE_BEGIN();
	if (PE_KDRV_VER_O18 || PE_KDRV_VER_M17)
	{
		LX_PE_CCM_AUTO_CR_T *pp = NULL;
		#ifdef PE_KWRAP_CHK_VALID_WIN_ID
		UINT32 size=0, wid=0;
		static UINT32 chk = 0x0;
		static LX_PE_CCM_AUTO_CR_T prev[LX_PE_WIN_NUM];
		#endif
		do {
			CHECK_KNULL(ret, param);
			pp = (LX_PE_CCM_AUTO_CR_T *)param;
			PE_KWRAP_DBG_PRINT(CCM, \
				"en:%d, max_h:%d, val_b:%d, th0, 1:%d, %d\n", pp->enable, \
				pp->th_max_hist, pp->th_valid_bins, pp->adj_th0, pp->adj_th1);
			#ifdef PE_KWRAP_CHK_VALID_WIN_ID
			KWRAP_PE_UpdateCheckState(LX_PE_WIN_0, &chk, __F__, __L__);
			size = sizeof(LX_PE_CCM_AUTO_CR_T);
			wid = KWRAP_PE_CheckValidWinId(LX_PE_WIN_0, \
				&chk, (void *)prev, (void *)pp, size);
			PE_KWRAP_SHOW_CHK(CCM, wid, chk);
			PE_CHECK_ACTION(wid>LX_PE_WIN_ALL, ret=RET_OK;break);
			#endif
			ret = PE_CCM_SetAutoCorrection(pp);
			PE_CHECK_CODE(ret!=RET_OK, break, \
				"[%s,%d]PE_KWRAP_IOCTL.\n", __F__, __L__);
		}while (0);
	}
	else
	{
		PE_KWRAP_NOTI_NOT_SUPPORTED();
	}
	PE_TRACE_END();
	PE_UNLOCK();
	return ret;
}
/**
 * get auto correction
 * - use input struct LX_PE_CCM_AUTO_CR_T for H15, M14
 *
 * @param   *param [in/out] void
 * @return  OK if success, ERROR otherwise.
 * @see		func. description
 * @author
 */
int KWRAP_PE_GetAutoCorrection(void *param)
{
	int ret = RET_OK;
	PE_CHECK_OPENED();
	PE_LOCK();
	PE_TRACE_BEGIN();
	if (PE_KDRV_VER_O18 || PE_KDRV_VER_M17)
	{
		ret = PE_CCM_GetAutoCorrection((LX_PE_CCM_AUTO_CR_T *)param);
	}
	else
	{
		PE_KWRAP_NOTI_NOT_SUPPORTED();
	}
	PE_TRACE_END();
	PE_UNLOCK();
	return ret;
}

