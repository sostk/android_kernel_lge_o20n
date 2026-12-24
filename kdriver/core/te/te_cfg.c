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
 *  TE(Transport Engine) Driver
 *
 *  @author	Kyungseok Hyun (ks.hyun@lge.com)
 *  @version	1.0
 *  @date		2015-02-27
 *  @note		Additional information.
 */

#include "te_impl.h"
#include "te_cfg.h"

#define TE_REG_SIZE			0x3000

#define TE_MCU0_REG_OFFSET		0x0000
#define TE_MCU1_REG_OFFSET		0x0400

#define TE_A3_REG_OFFSET		0x0800
#define TE_DUMPER_REG_OFFSET		0x0800
#define TE_ARIB_REG_OFFSET		0x0C00
#define TE_DEMOD_REG_OFFSET		0x1000
#define TE_TOP_REG_OFFSET		0x1100
#define TE_UPLOAD0_REG_OFFSET		0x1200
#define TE_UPLOAD1_REG_OFFSET		0x1300
#define TE_DSC_TOP_REG_OFFSET		0x1400
#define TE_BE_TOP_REG_OFFSET		0x1600
#define TE_CIPLUS_REG_OFFSET		0x1800
#define TE_FE_PIDF_REG_OFFSET		0x2000
#define TE_FE_TSBUF_REG_OFFSET		0x2500
#define TE_FE_STCC_REG_OFFSET		0x2600
#define TE_DSC2_TOP_REG_OFFSET		0x2A00

#define TE_MCU0_IRQ_OFFSET		0
#define TE_MCU1_IRQ_OFFSET		1
#define TE_HW_IRQ_OFFSET		2

/* M17 : LG1313 */
#ifdef CONFIG_TE_UNITBOARD	/* Unit FPGA */
#define M17_TE_REG_BASE			0xC0028000
#define M17_TE_IRQ_BASE			(32 + 43)
#else				/* ASIC (Integrated FPGA) */
#define M17_TE_REG_BASE			0xC9A10000
#define M17_TE_IRQ_BASE			(32 + 39)
#endif

#if CONFIG_LX_BOARD_FPGA
#define M17_TE_CLK_DIVIDER		50
#else
#define M17_TE_CLK_DIVIDER		1
#endif

/* O18 : LG1211 */
#ifdef CONFIG_TE_UNITBOARD	/* Unit FPGA */
#define O18_TE_REG_BASE			0xC0028000
#define O18_TE_IRQ_BASE			(32 + 43)
#else				/* ASIC (Integrated FPGA) */
#define O18_TE_REG_BASE			0xC9840000
#define O18_TE_IRQ_BASE			(32 + 60)
#endif

#if CONFIG_LX_BOARD_FPGA
#define O18_TE_CLK_DIVIDER		50
#else
#define O18_TE_CLK_DIVIDER		1
#endif

/* M19(M16P3) : LG1314 */
#ifdef CONFIG_TE_UNITBOARD	/* Unit FPGA */
#define M19_TE_REG_BASE			0xC0028000
#define M19_TE_IRQ_BASE			(32 + 43)
#else				/* ASIC (Integrated FPGA) */
#define M19_TE_REG_BASE			0xC9A10000
#define M19_TE_IRQ_BASE			(32 + 66)
#endif

#if CONFIG_LX_BOARD_FPGA
#define M19_TE_CLK_DIVIDER		50
#else
#define M19_TE_CLK_DIVIDER		1
#endif

/* O20 : LG1212 */
#define O20_TE_REG_BASE			0xC9A10000
#define O20_TE_IRQ_BASE			(32 + 66)

#if CONFIG_LX_BOARD_FPGA
#define O20_TE_CLK_DIVIDER		80
#else
#define O20_TE_CLK_DIVIDER		1
#endif

/* E60 : LG1811 */
#define E60_TE_REG_BASE			0xC98B0000
#define E60_TE_IRQ_BASE			(32 + 80)

#if CONFIG_LX_BOARD_FPGA
#define E60_TE_CLK_DIVIDER		80
#else
#define E60_TE_CLK_DIVIDER		1
#endif

/* O22 : LG1213 */
#define O22_TE_REG_BASE			0xCAB00000
#define O22_TE_IRQ_BASE			(32 + 80)

#if CONFIG_LX_BOARD_FPGA
#define O22_TE_CLK_DIVIDER		80
#else
#define O22_TE_CLK_DIVIDER		1
#endif


LX_MEMCFG_T gMemCfgTE[4] = {
	[TE_MEM_MCU]	= {.name = "mcu",},
	[TE_MEM_SDEC]	= {.name = "sdec",} ,
	[TE_MEM_SHARED]	= {.name = "shared",},
	[TE_MEM_PVR]	= {.name = "pvr",},
};

static const LX_TE_INPUT_PORT_T tpi_info_normal[] = {	/* O18, M16++ */
	LX_TE_INPUT_PORT_TPI_IN_DEMOD0,
	LX_TE_INPUT_PORT_TPI_EXT_INPUT0,
	LX_TE_INPUT_PORT_TPI_EXT_INPUT1,
	LX_TE_INPUT_PORT_TPI_CI_INPUT,
	LX_TE_INPUT_PORT_TPI_CI_OUTPUT,
};

static struct te_config config_o22 = {
	.reg_addr = {
		.base	= (O22_TE_REG_BASE),
		.dumper	= (O22_TE_REG_BASE + TE_DUMPER_REG_OFFSET),
		.tpi	= (O22_TE_REG_BASE + TE_DEMOD_REG_OFFSET),
		.top	= (O22_TE_REG_BASE + TE_TOP_REG_OFFSET),
		.pidf	= (O22_TE_REG_BASE + TE_FE_PIDF_REG_OFFSET),
		.tsbuf	= (O22_TE_REG_BASE + TE_FE_TSBUF_REG_OFFSET),
		.stcc	= (O22_TE_REG_BASE + TE_FE_STCC_REG_OFFSET),
		.be	= (O22_TE_REG_BASE + TE_BE_TOP_REG_OFFSET),
		.dsc	= {(O22_TE_REG_BASE + TE_DSC_TOP_REG_OFFSET),
			(O22_TE_REG_BASE + TE_DSC2_TOP_REG_OFFSET)},
		.upload	= {(O22_TE_REG_BASE + TE_UPLOAD0_REG_OFFSET),
			(O22_TE_REG_BASE + TE_UPLOAD1_REG_OFFSET)},
		.mcu	= {(O22_TE_REG_BASE + TE_MCU0_REG_OFFSET),
			(O22_TE_REG_BASE + TE_MCU1_REG_OFFSET)},
		.ciplus	= (O22_TE_REG_BASE + TE_CIPLUS_REG_OFFSET),
	},

	.io = {
		.version		= 4,
		.num_dumper		= 4,
		.num_tpi_input		= ARRAY_SIZE(tpi_info_normal),
		.tpi_info		= tpi_info_normal,
		.num_ci_input		= 1,
		.num_ciplus_input	= 3,
		.num_ciplus_demux	= 3,
	},

	.clk = {
		.num_stcc	= 4,
		.num_gstcc	= 4,
		.divider	= O22_TE_CLK_DIVIDER,
	},

	.hw_irq_num	= (O22_TE_IRQ_BASE + TE_HW_IRQ_OFFSET),
	.mcu_irq_num	= {(O22_TE_IRQ_BASE + TE_MCU0_IRQ_OFFSET),
		(O22_TE_IRQ_BASE + TE_MCU1_IRQ_OFFSET)},
	.num_mcu	= 2,
	.num_dsc	= 2,
	.num_upload	= 2,

	.no_stcc_bug	= false,
};


static struct te_config config_e60 = {
	.reg_addr = {
		.base	= (E60_TE_REG_BASE),
		.dumper	= (E60_TE_REG_BASE + TE_DUMPER_REG_OFFSET),
		.tpi	= (E60_TE_REG_BASE + TE_DEMOD_REG_OFFSET),
		.top	= (E60_TE_REG_BASE + TE_TOP_REG_OFFSET),
		.pidf	= (E60_TE_REG_BASE + TE_FE_PIDF_REG_OFFSET),
		.tsbuf	= (E60_TE_REG_BASE + TE_FE_TSBUF_REG_OFFSET),
		.stcc	= (E60_TE_REG_BASE + TE_FE_STCC_REG_OFFSET),
		.be	= (E60_TE_REG_BASE + TE_BE_TOP_REG_OFFSET),
		.dsc	= {(E60_TE_REG_BASE + TE_DSC_TOP_REG_OFFSET),
			(E60_TE_REG_BASE + TE_DSC2_TOP_REG_OFFSET)},
		.upload	= {(E60_TE_REG_BASE + TE_UPLOAD0_REG_OFFSET),
			(E60_TE_REG_BASE + TE_UPLOAD1_REG_OFFSET)},
		.mcu	= {(E60_TE_REG_BASE + TE_MCU0_REG_OFFSET),
			(E60_TE_REG_BASE + TE_MCU1_REG_OFFSET)},
		.ciplus	= (E60_TE_REG_BASE + TE_CIPLUS_REG_OFFSET),
	},

	.io = {
		.version		= 4,
		.num_dumper		= 4,
		.num_tpi_input		= ARRAY_SIZE(tpi_info_normal),
		.tpi_info		= tpi_info_normal,
		.num_ci_input		= 1,
		.num_ciplus_input	= 3,
		.num_ciplus_demux	= 3,
	},

	.clk = {
		.num_stcc	= 4,
		.num_gstcc	= 4,
		.divider	= E60_TE_CLK_DIVIDER,
	},

	.hw_irq_num	= (E60_TE_IRQ_BASE + TE_HW_IRQ_OFFSET),
	.mcu_irq_num	= {(E60_TE_IRQ_BASE + TE_MCU0_IRQ_OFFSET),
		(E60_TE_IRQ_BASE + TE_MCU1_IRQ_OFFSET)},
	.num_mcu	= 2,
	.num_dsc	= 2,
	.num_upload	= 2,

	.no_stcc_bug	= false,
};

static struct te_config config_o20 = {
	.reg_addr = {
		.base	= (O20_TE_REG_BASE),
		.dumper	= (O20_TE_REG_BASE + TE_DUMPER_REG_OFFSET),
		.tpi	= (O20_TE_REG_BASE + TE_DEMOD_REG_OFFSET),
		.top	= (O20_TE_REG_BASE + TE_TOP_REG_OFFSET),
		.pidf	= (O20_TE_REG_BASE + TE_FE_PIDF_REG_OFFSET),
		.tsbuf	= (O20_TE_REG_BASE + TE_FE_TSBUF_REG_OFFSET),
		.stcc	= (O20_TE_REG_BASE + TE_FE_STCC_REG_OFFSET),
		.be	= (O20_TE_REG_BASE + TE_BE_TOP_REG_OFFSET),
		.dsc	= {(O20_TE_REG_BASE + TE_DSC_TOP_REG_OFFSET),
			(O20_TE_REG_BASE + TE_DSC2_TOP_REG_OFFSET)},
		.upload	= {(O20_TE_REG_BASE + TE_UPLOAD0_REG_OFFSET),
			(O20_TE_REG_BASE + TE_UPLOAD1_REG_OFFSET)},
		.mcu	= {(O20_TE_REG_BASE + TE_MCU0_REG_OFFSET),
			(O20_TE_REG_BASE + TE_MCU1_REG_OFFSET)},
		.ciplus	= (O20_TE_REG_BASE + TE_CIPLUS_REG_OFFSET),
	},

	.io = {
		.version		= 4, //support dumper (atsc3 + arib2)
		.num_dumper		= 4,
		.num_tpi_input		= ARRAY_SIZE(tpi_info_normal),
		.tpi_info		= tpi_info_normal,
		.num_ci_input		= 1,
		.num_ciplus_input	= 3,
		.num_ciplus_demux	= 3,
	},

	.clk = {
		.num_stcc	= 4,
		.num_gstcc	= 4,
		.divider	= O20_TE_CLK_DIVIDER,
	},

	.hw_irq_num	= (O20_TE_IRQ_BASE + TE_HW_IRQ_OFFSET),
	.mcu_irq_num	= {(O20_TE_IRQ_BASE + TE_MCU0_IRQ_OFFSET),
		(O20_TE_IRQ_BASE + TE_MCU1_IRQ_OFFSET)},
	.num_mcu		= 2,
	.num_dsc		= 2,
	.num_upload		= 2,

	.no_stcc_bug		= false,
};

static struct te_config config_m16p3 = {
	.reg_addr = {
		.base	= (M19_TE_REG_BASE),
		.atsc3	= (M19_TE_REG_BASE + TE_A3_REG_OFFSET),
		.arib2	= (M19_TE_REG_BASE + TE_ARIB_REG_OFFSET),
		.tpi	= (M19_TE_REG_BASE + TE_DEMOD_REG_OFFSET),
		.top	= (M19_TE_REG_BASE + TE_TOP_REG_OFFSET),
		.pidf	= (M19_TE_REG_BASE + TE_FE_PIDF_REG_OFFSET),
		.tsbuf	= (M19_TE_REG_BASE + TE_FE_TSBUF_REG_OFFSET),
		.stcc	= (M19_TE_REG_BASE + TE_FE_STCC_REG_OFFSET),
		.be	= (M19_TE_REG_BASE + TE_BE_TOP_REG_OFFSET),
		.dsc	= {(M19_TE_REG_BASE + TE_DSC_TOP_REG_OFFSET), },
		.upload	= {(M19_TE_REG_BASE + TE_UPLOAD0_REG_OFFSET),
			(M19_TE_REG_BASE + TE_UPLOAD1_REG_OFFSET)},
		.mcu	= {(M19_TE_REG_BASE + TE_MCU0_REG_OFFSET),
			(M19_TE_REG_BASE + TE_MCU1_REG_OFFSET)},
		.ciplus	= (M19_TE_REG_BASE + TE_CIPLUS_REG_OFFSET),
	},

	.io	= {
		.version		= 3, //STCC check + ARIB2 Support
		.num_dumper		= 0,
		.num_tpi_input		= ARRAY_SIZE(tpi_info_normal),
		.tpi_info		= tpi_info_normal,
		.num_ci_input		= 1,
		.num_ciplus_input	= 3,
		.num_ciplus_demux	= 3,
	},

	.clk = {
		.num_stcc	= 4,
		.num_gstcc	= 4,
		.divider	= M19_TE_CLK_DIVIDER,
	},


	.hw_irq_num	= (M19_TE_IRQ_BASE + TE_HW_IRQ_OFFSET),
	.mcu_irq_num	= {(M19_TE_IRQ_BASE + TE_MCU0_IRQ_OFFSET),
		(M19_TE_IRQ_BASE + TE_MCU1_IRQ_OFFSET)},
	.num_mcu		= 2,
	.num_dsc		= 1,
	.num_upload		= 2,

	.no_stcc_bug		= false,
};

static struct te_config config_o18 = {
	.reg_addr = {
		.base	= (O18_TE_REG_BASE),
		.atsc3	= (O18_TE_REG_BASE + TE_A3_REG_OFFSET),
		.tpi	= (O18_TE_REG_BASE + TE_DEMOD_REG_OFFSET),
		.top	= (O18_TE_REG_BASE + TE_TOP_REG_OFFSET),
		.pidf	= (O18_TE_REG_BASE + TE_FE_PIDF_REG_OFFSET),
		.tsbuf	= (O18_TE_REG_BASE + TE_FE_TSBUF_REG_OFFSET),
		.stcc	= (O18_TE_REG_BASE + TE_FE_STCC_REG_OFFSET),
		.be	= (O18_TE_REG_BASE + TE_BE_TOP_REG_OFFSET),
		.dsc	= {(O18_TE_REG_BASE + TE_DSC_TOP_REG_OFFSET), },
		.upload	= {(O18_TE_REG_BASE + TE_UPLOAD0_REG_OFFSET),
			(O18_TE_REG_BASE + TE_UPLOAD1_REG_OFFSET)},
		.mcu	= {(O18_TE_REG_BASE + TE_MCU0_REG_OFFSET),
			(O18_TE_REG_BASE + TE_MCU1_REG_OFFSET)},
		.ciplus	= (O18_TE_REG_BASE + TE_CIPLUS_REG_OFFSET),
	},

	.io	= {
		.version		= 2,
		.num_dumper		= 0,
		.num_tpi_input		= ARRAY_SIZE(tpi_info_normal),
		.tpi_info		= tpi_info_normal,
		.num_ci_input		= 1,
		.num_ciplus_input	= 3,
		.num_ciplus_demux	= 3,
	},

	.clk = {
		.num_stcc	= 4,
		.num_gstcc	= 2,
		.divider	= O18_TE_CLK_DIVIDER,
	},

	.hw_irq_num	= (O18_TE_IRQ_BASE + TE_HW_IRQ_OFFSET),
	.mcu_irq_num	= {(O18_TE_IRQ_BASE + TE_MCU0_IRQ_OFFSET),
		(O18_TE_IRQ_BASE + TE_MCU1_IRQ_OFFSET)},
	.num_mcu		= 2,
	.num_dsc		= 1,
	.num_upload		= 2,

	.no_stcc_bug		= false,
};

static struct te_mem_cfg mem_config_o18 = {	/* M16++, O18 */
	.region = {
		[TE_MEM_MCU]	= { .size = 0x00200000},	/* 2MB */
		[TE_MEM_SDEC]	= { .size = 0x00900000},	/* 9MB */
		[TE_MEM_SHARED]	= { .size = 0x03000000},	/* 48MB */
		[TE_MEM_PVR]	= { .size = 0x01800000},	/* 24MB */
	},
};

static struct te_mem_cfg mem_config_old = {	/* M16P3, O20 ... */
	.region = {
		[TE_MEM_MCU]	= { .size = 0x00200000},	/* 2MB */
		[TE_MEM_SDEC]	= { .size = 0x00900000},	/* 9MB */
		[TE_MEM_SHARED]	= { .size = 0x02800000},	/* 40MB */
		[TE_MEM_PVR]	= { .size = 0x01800000},	/* 24MB */
	},
};

/* SICDTV-9433 */
static struct te_mem_cfg mem_config_new = {	/* O22 ... */
	.region = {
		[TE_MEM_MCU]	= { .size = 0x00200000},	/* 2MB */
		[TE_MEM_SDEC]	= { .size = 0x00900000},	/* 9MB */
		[TE_MEM_SHARED]	= { .size = 0x02B00000},	/* 43MB */
	},
};

static struct te_mem_cfg *mem_cfg;
static struct te_config *config;

/*========================================================================================
	Implementation Group
========================================================================================*/

/* MUST be called from PreInit functions */
void te_cfg_prepare(void)
{
	int i;

	/* set configs & memory info */
	switch (lx_chip()) {
	case LX_CHIP_O22:
		config = &config_o22;
		mem_cfg = &mem_config_new;
		if (lx_chip_rev() == LX_CHIP_REV(O22, A0))
			config->no_stcc_bug = true;
		break;
	case LX_CHIP_E60:
		config = &config_e60;
		mem_cfg = &mem_config_old;
		break;
	case LX_CHIP_O20:
		config = &config_o20;
		mem_cfg = &mem_config_old;
		break;
	case LX_CHIP_M19:
		config = &config_m16p3;
		mem_cfg = &mem_config_old;
		break;
	case LX_CHIP_O18:
		config = &config_o18;
		mem_cfg = &mem_config_o18;
		break;
	default:
		panic("Not supported chip !!! 0x%x\n", lx_chip());
	}

	/* set memory info to allocate the memory from base driver */
	for (i = 0; i < TE_MEM_REGION_MAX; i++) {
		gMemCfgTE[i].base = mem_cfg->region[i].addr;
		gMemCfgTE[i].size = mem_cfg->region[i].size;
	}
}

void te_cfg_init(struct te_device *dev)
{
	int i;

	dev->cfg = config;
	dev->mem_cfg = mem_cfg;

	for (i = 0; i < TE_MEM_REGION_MAX; i++)
		mem_cfg->region[i].addr = gMemCfgTE[i].base;

	i = TE_MEM_REGION_MAX - 1;
	mem_cfg->total.addr = gMemCfgTE[0].base;
	mem_cfg->total.size = gMemCfgTE[i].base - gMemCfgTE[0].base +
	    gMemCfgTE[i].size;
}

struct te_config *te_get_config(void)
{
	return config;
}

EXPORT_SYMBOL(te_get_config);

struct te_mem_region_info *te_get_mem_region_info(enum te_mem_region region)
{
	if (region == TE_MEM_TOTAL)
		return &mem_cfg->total;
	else if (region < TE_MEM_REGION_MAX)
		return &mem_cfg->region[region];

	return NULL;
}

EXPORT_SYMBOL(te_get_mem_region_info);

/** @} */
