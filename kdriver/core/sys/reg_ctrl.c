/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2013 by LG Electronics Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */


/** @file
 *
 *  main driver implementation for sys device.
 *	sys device will teach you how to make device driver with new platform.
 *
 *  author		ks.hyun (ks.hyun@lge.com)
 *  version		1.0
 *  date		2010.12.13
 *  note		Additional information.
 *
 *  @addtogroup lg1150_sys
 *	@{
 */


/*----------------------------------------------------------------------------------------
 *	 Control Constants
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *	 File Inclusions
 *---------------------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/semaphore.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <asm/io.h>

#include "base_types.h"
#include "os_util.h"
#include "sys_drv.h"
#include "reg_ctrl.h"
#ifndef PLATFORM_FPGA
#include "i2c_drv.h"
#include "i2c_core.h"
#endif

#include "ctop_regs.h"


#include "sys_regs.h"

/*----------------------------------------------------------------------------------------
 *	 Constant Definitions
 *---------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
 *	 Macro Definitions
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *	 Type Definitions
 *---------------------------------------------------------------------------------------*/
typedef struct{
	UINT8	ch;
	UINT8	clock;
} LX_I2C_INTERNAL_T;

typedef struct
{
	UINT32				chip;
	UINT32				num_internals;
	LX_I2C_INTERNAL_T*	internal;		/* channels should be inited at initial time */
} LX_REG_CTRL_CFG_T;

typedef struct
{
	UINT8				ch;
	UINT8				inited;
} LX_I2C_INFO_T;

/*----------------------------------------------------------------------------------------
 *	 External Function Prototype Declarations
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *	 External Variables
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *	 global Functions
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *	 global Variables
 *---------------------------------------------------------------------------------------*/
#ifdef INCLUDE_M17_CHIP_KDRV
ATOP_CTRL_REG_M17_T	gATOP_CTRL_M17;
EXPORT_SYMBOL(gATOP_CTRL_M17);

ATOP_CTRL_REG_M17C0_T	gATOP_CTRL_M17C0;
EXPORT_SYMBOL(gATOP_CTRL_M17C0);
#endif

#if defined(INCLUDE_M17_CHIP_KDRV) || defined(INCLUDE_M16P_CHIP_KDRV)
CTOP_CTRL_REG_M17_T	gCTOP_CTRL_M17;
EXPORT_SYMBOL(gCTOP_CTRL_M17);
#endif

#ifdef INCLUDE_M19_CHIP_KDRV
MIP_DIG_CTRL_REG_M19_T	gMIP_DIG_CTRL_M19;
EXPORT_SYMBOL(gMIP_DIG_CTRL_M19);
#endif

#ifdef INCLUDE_M19_CHIP_KDRV
CTOP_CTRL_REG_M19_T	gCTOP_CTRL_M19;
EXPORT_SYMBOL(gCTOP_CTRL_M19);
#endif


#if defined(INCLUDE_O18_CHIP_KDRV)
CTOP_CTRL_REG_O18_T gCTOP_CTRL_O18;
EXPORT_SYMBOL(gCTOP_CTRL_O18);
#endif

#if defined(INCLUDE_O20_CHIP_KDRV)
CTOP_CTRL_REG_O20_T gCTOP_CTRL_O20;
EXPORT_SYMBOL(gCTOP_CTRL_O20);
#endif

#ifdef INCLUDE_O20_CHIP_KDRV
MIP_DIG_CTRL_REG_O20_T	gMIP_DIG_CTRL_O20;
EXPORT_SYMBOL(gMIP_DIG_CTRL_O20);
#endif

#if defined(INCLUDE_E60_CHIP_KDRV)
CTOP_CTRL_REG_E60_T gCTOP_CTRL_E60;
EXPORT_SYMBOL(gCTOP_CTRL_E60);
#endif

#ifdef INCLUDE_E60_CHIP_KDRV
MIP_DIG_CTRL_REG_E60_T	gMIP_DIG_CTRL_E60;
EXPORT_SYMBOL(gMIP_DIG_CTRL_E60);
#endif

/*----------------------------------------------------------------------------------------
 *	 Static Function Prototypes Declarations
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *	 Static Variables
 *---------------------------------------------------------------------------------------*/

#ifndef PLATFORM_FPGA

#ifdef INCLUDE_O20_CHIP_KDRV
static LX_I2C_INTERNAL_T _stI2cInternalO20_A0[] = {
	{8, I2C_CLOCK_400KHZ},	// ACE
	{9, I2C_CLOCK_400KHZ},	// HIDMI PHY
	{0, I2C_CLOCK_400KHZ}	// CORE REGULATOR
};
#endif
#ifdef INCLUDE_E60_CHIP_KDRV
static LX_I2C_INTERNAL_T _stI2cInternalE60_A0[] = {
	{8, I2C_CLOCK_400KHZ},	// ACE
	{9, I2C_CLOCK_400KHZ},	// HIDMI PHY
	{0, I2C_CLOCK_400KHZ}	// CORE REGULATOR
};
#endif

#ifdef INCLUDE_O18_CHIP_KDRV
static LX_I2C_INTERNAL_T _stI2cInternalO18_A0[] = {
	{8, I2C_CLOCK_400KHZ},	// ACE
	{9, I2C_CLOCK_400KHZ},	// HIDMI PHY
	{0, I2C_CLOCK_400KHZ}	// CORE REGULATOR
};
#endif

#ifdef INCLUDE_M19_CHIP_KDRV
static LX_I2C_INTERNAL_T _stI2cInternalM19_A0[] = {
	{8, I2C_CLOCK_400KHZ},	// ACE
	{9, I2C_CLOCK_400KHZ},	// HIDMI PHY
//	{2, I2C_CLOCK_400KHZ}	// BE sub PMIC ctrl
};
#endif

static LX_REG_CTRL_CFG_T _stRegCtrlConfigs[] =
{
#ifdef INCLUDE_O18_CHIP_KDRV
	{
		.chip = LX_CHIP_REV(O18,A0),
		.num_internals = 3,
		.internal = _stI2cInternalO18_A0,
	},
#endif

#ifdef INCLUDE_O20_CHIP_KDRV
	{
		.chip = LX_CHIP_REV(O20,A0),
		.num_internals = 3,
		.internal = _stI2cInternalO20_A0,
	},
	{
		.chip = LX_CHIP_REV(O20,B0),
		.num_internals = 3,
		.internal = _stI2cInternalO20_A0,
	},
#endif

#ifdef INCLUDE_E60_CHIP_KDRV
	{
		.chip = LX_CHIP_REV(E60,A0),
		.num_internals = 3,
		.internal = _stI2cInternalE60_A0,
	},
#endif

#ifdef INCLUDE_M19_CHIP_KDRV
	{
		.chip = LX_CHIP_REV(M19,A0),
		.num_internals = 2,
		.internal = _stI2cInternalM19_A0,
	},
#endif
};

static LX_REG_CTRL_CFG_T _stDummyConfig =
{
	.num_internals = 0,
};

static LX_I2C_DEV_HANDLE *_i2c_handle;
static LX_REG_CTRL_CFG_T *_config = &_stDummyConfig;

#endif // PLATFORM_FPGA

static void InitConfig(void)
{
#ifndef PLATFORM_FPGA
	int i;
	UINT32 chip = lx_chip_rev();

	for(i=0; i < sizeof(_stRegCtrlConfigs)/sizeof(LX_REG_CTRL_CFG_T); i++)
	{
		if(chip >= _stRegCtrlConfigs[i].chip) _config = &_stRegCtrlConfigs[i];
		else break;
	}
#endif	// PLATFORM_FPGA
}


static inline void _init_ctop_reg_o18(void)
{
#if defined(INCLUDE_O18_CHIP_KDRV) && !defined(INCLUDE_KDRV_VER_FPGA)

#define CTOP_O18A0_INIT(_m)	\
		do { \
			gCTOP_CTRL_O18.phys.a0._m = (O18_A0_##_m##_TYPE *)ioremap(O18_A0_##_m##_BASE, sizeof(*gCTOP_CTRL_O18.phys.a0._m)); \
			gCTOP_CTRL_O18.shdw.a0._m = (O18_A0_##_m##_TYPE *)kzalloc(sizeof(*gCTOP_CTRL_O18.shdw.a0._m), GFP_KERNEL); \
		} while(0)

	CTOP_O18A0_INIT(CTOP_MEU);
	CTOP_O18A0_INIT(CTOP_SRE);
	CTOP_O18A0_INIT(CTOP_CCO);
	CTOP_O18A0_INIT(BMC_SYN);
	CTOP_O18A0_INIT(CTOP_DPE);
	CTOP_O18A0_INIT(CTOP_IMX);
	CTOP_O18A0_INIT(CTOP_TIVG);
	CTOP_O18A0_INIT(CTOP_ND0);
	CTOP_O18A0_INIT(CTOP_ME1);
	CTOP_O18A0_INIT(DPE_CRC);
	CTOP_O18A0_INIT(CTRL_EMMC);
	CTOP_O18A0_INIT(CTRL_ME1);
	CTOP_O18A0_INIT(CTRL_IMX);
	CTOP_O18A0_INIT(CTRL_ND1);
	CTOP_O18A0_INIT(CTRL_CCO);
	CTOP_O18A0_INIT(CTRL_VDEC1);
	CTOP_O18A0_INIT(CTRL_EDID);
	CTOP_O18A0_INIT(CTRL_VD0);
	CTOP_O18A0_INIT(CTRL_TIV);
	CTOP_O18A0_INIT(CTRL_GSC);
	CTOP_O18A0_INIT(CTRL_BMC);
	CTOP_O18A0_INIT(REG_BRIDGE);
	CTOP_O18A0_INIT(CTRL_GFX);
	CTOP_O18A0_INIT(VSD_CRC);
	CTOP_O18A0_INIT(CTRL_MCU);
	CTOP_O18A0_INIT(CTRL_CPU);
	CTOP_O18A0_INIT(CTRL_TCON);
	CTOP_O18A0_INIT(CTRL_ND0);
	CTOP_O18A0_INIT(CTRL_VSD);
	CTOP_O18A0_INIT(CTRL_LED);
	CTOP_O18A0_INIT(CTRL_GEM);
	CTOP_O18A0_INIT(CTRL_ME0);
	CTOP_O18A0_INIT(CTRL_CVI);
	CTOP_O18A0_INIT(CTRL_FMS);
	CTOP_O18A0_INIT(CTRL_SRE);
	CTOP_O18A0_INIT(CTRL_AUD);
	CTOP_O18A0_INIT(CTRL_FMC);

	SYS_DEBUG("NOTE: Done -> init CTOP-reg 'Ax' for O18");
#endif
	return;
}

static inline void _init_ctop_reg_m19(void)
{
#if defined(INCLUDE_M19_CHIP_KDRV)

#define CTOP_M19A0_INIT(_m)	\
do {                                                                           \
    size_t sz = sizeof(M19_A0_##_m##_TYPE);                                    \
    unsigned long addr = M19_A0_##_m##_BASE;                                   \
                                                                               \
    pr_info("%s    \t 0x%lX, (%zx,%zx,%zx/%zd)\n",                             \
            #_m, addr, sz, sizeof(*gCTOP_CTRL_M19.phys.a0._m),                 \
            sizeof(*gCTOP_CTRL_M19.shdw.a0._m), sz/sizeof(u32) );              \
                                                                               \
    gCTOP_CTRL_M19.phys.a0._m = (M19_A0_##_m##_TYPE *)ioremap(addr, sz);       \
    if (!gCTOP_CTRL_M19.phys.a0._m)                                            \
            pr_err("%s:map fail\n", #_m);                                      \
                                                                               \
    gCTOP_CTRL_M19.shdw.a0._m = (M19_A0_##_m##_TYPE *)kmalloc(sz, GFP_KERNEL); \
    if (!gCTOP_CTRL_M19.shdw.a0._m)                                            \
            pr_err("%s:alloc fail\n", #_m);                                    \
} while(0)

	CTOP_M19A0_INIT(CTOP_FME0 );
	CTOP_M19A0_INIT(CTOP_GBM  );
	CTOP_M19A0_INIT(CTOP_AUD  );
	CTOP_M19A0_INIT(CTOP_EDID );
	CTOP_M19A0_INIT(CTOP_BMC  );
	CTOP_M19A0_INIT(CTOP_GFX  );
	CTOP_M19A0_INIT(CTOP_FMS  );
	CTOP_M19A0_INIT(CTOP_DPE  );
	CTOP_M19A0_INIT(CTOP_ND0  );
	CTOP_M19A0_INIT(CTOP_IMX  );
	CTOP_M19A0_INIT(VDEC1_SYN );
	CTOP_M19A0_INIT(VDEC0_SYN );
	CTOP_M19A0_INIT(AUD_SYN   );
	CTOP_M19A0_INIT(M1_SYN    );
	CTOP_M19A0_INIT(M0_SYN    );
	CTOP_M19A0_INIT(GFX_SYN   );
	CTOP_M19A0_INIT(BMC_SYN   );
	CTOP_M19A0_INIT(FMS_SYN   );
	CTOP_M19A0_INIT(DPE_SYN   );
	CTOP_M19A0_INIT(FMC_SYN   );
	CTOP_M19A0_INIT(CCO_SYN   );
	CTOP_M19A0_INIT(GSC_SYN   );
	CTOP_M19A0_INIT(FME0_SYN  );
	CTOP_M19A0_INIT(ND1_SYN   );
	CTOP_M19A0_INIT(ND0_SYN   );
	CTOP_M19A0_INIT(IMX_SYN   );
	CTOP_M19A0_INIT(CVI_SYN   );
	CTOP_M19A0_INIT(GBM_SYN   );
	CTOP_M19A0_INIT(LBM_SYN   );
	CTOP_M19A0_INIT(PERI_SYN  );
	CTOP_M19A0_INIT(GPU_SYN   );
	CTOP_M19A0_INIT(EDID_SYN  );
	CTOP_M19A0_INIT(EMMC_SYN  );
	CTOP_M19A0_INIT(GEM_SYN   );
	CTOP_M19A0_INIT(TI_SYN    );

	SYS_DEBUG("noti: Done, _init_ctop_reg_ 'Ax' IN lg1314 \n");

#endif

	return;
}

static inline void _init_ctop_reg_o20(void)
{
#if defined(INCLUDE_O20_CHIP_KDRV)

#define CTOP_O20A0_INIT(_m)	\
do {                                                                           \
    size_t sz = sizeof(O20_A0_##_m##_TYPE);                                    \
    unsigned long addr = O20_A0_##_m##_BASE;                                   \
                                                                               \
    pr_info("%s    \t 0x%lX, (%zx,%zx,%zx/%zd)\n",                             \
            #_m, addr, sz, sizeof(*gCTOP_CTRL_O20.phys.a0._m),                 \
            sizeof(*gCTOP_CTRL_O20.shdw.a0._m), sz/sizeof(u32) );              \
                                                                               \
    gCTOP_CTRL_O20.phys.a0._m = (O20_A0_##_m##_TYPE *)ioremap(addr, sz);       \
    if (!gCTOP_CTRL_O20.phys.a0._m)                                            \
            pr_err("%s:map fail\n", #_m);                                      \
                                                                               \
    gCTOP_CTRL_O20.shdw.a0._m = (O20_A0_##_m##_TYPE *)kmalloc(sz, GFP_KERNEL); \
    if (!gCTOP_CTRL_O20.shdw.a0._m)                                            \
            pr_err("%s:alloc fail\n", #_m);                                    \
} while(0)


	CTOP_O20A0_INIT(CTOP_ATG);
	CTOP_O20A0_INIT(CTOP_BMC);
	CTOP_O20A0_INIT(CTOP_DPE);
	CTOP_O20A0_INIT(CTOP_FME1);
	CTOP_O20A0_INIT(CTOP_FMS);
	CTOP_O20A0_INIT(CTOP_LBM);
	CTOP_O20A0_INIT(CTOP_ND0);
	CTOP_O20A0_INIT(CTOP_ND1);
	CTOP_O20A0_INIT(CTOP_POR);
	CTOP_O20A0_INIT(CTOP_VD1);
	CTOP_O20A0_INIT(CTOP_WOV);

/* CTOP_SYN */
	CTOP_O20A0_INIT(ATG_SYN);
	CTOP_O20A0_INIT(BMC_SYN);
	CTOP_O20A0_INIT(CCO_SYN);
	CTOP_O20A0_INIT(CPU_SYN);
	CTOP_O20A0_INIT(CVI_SYN);
	CTOP_O20A0_INIT(GSC_SYN);
	CTOP_O20A0_INIT(LBM_SYN);
	CTOP_O20A0_INIT(WOV_SYN);

	SYS_DEBUG("noti: Done, _init_ctop_reg_ 'Ax' IN O20\n");

#endif

	return;
}

static inline void _init_ctop_reg_e60(void)
{
#if defined(INCLUDE_E60_CHIP_KDRV)

#define CTOP_E60A0_INIT(_m)	\
do {                                                                           \
    size_t sz = sizeof(E60_A0_##_m##_TYPE);                                    \
    unsigned long addr = E60_A0_##_m##_BASE;                                   \
                                                                               \
    pr_info("%s    \t 0x%lX, (%zx,%zx,%zx/%zd)\n",                             \
            #_m, addr, sz, sizeof(*gCTOP_CTRL_E60.phys.a0._m),                 \
            sizeof(*gCTOP_CTRL_E60.shdw.a0._m), sz/sizeof(u32) );              \
                                                                               \
    gCTOP_CTRL_E60.phys.a0._m = (E60_A0_##_m##_TYPE *)ioremap(addr, sz);       \
    if (!gCTOP_CTRL_E60.phys.a0._m)                                            \
            pr_err("%s:map fail\n", #_m);                                      \
                                                                               \
    gCTOP_CTRL_E60.shdw.a0._m = (E60_A0_##_m##_TYPE *)kmalloc(sz, GFP_KERNEL); \
    if (!gCTOP_CTRL_E60.shdw.a0._m)                                            \
            pr_err("%s:alloc fail\n", #_m);                                    \
} while(0)

	/* CTOP SYN */
	CTOP_E60A0_INIT(CTOP_SYN_CVI);
	CTOP_E60A0_INIT(CTOP_SYN_DBB);
	CTOP_E60A0_INIT(CTOP_SYN_DPE);
	CTOP_E60A0_INIT(CTOP_SYN_FMC0);
	CTOP_E60A0_INIT(CTOP_SYN_FMC1);
	CTOP_E60A0_INIT(CTOP_SYN_FME0);
	CTOP_E60A0_INIT(CTOP_SYN_FME1);
	CTOP_E60A0_INIT(CTOP_SYN_FMS);
	CTOP_E60A0_INIT(CTOP_SYN_SRE);
	CTOP_E60A0_INIT(CTOP_SYN_WOV);
	CTOP_E60A0_INIT(CTOP_SYN_LGSR0);
	CTOP_E60A0_INIT(CTOP_SYN_EDID);

	/* CRG SUB */
	CTOP_E60A0_INIT(CRG_SUB_CVI);
	CTOP_E60A0_INIT(CRG_SUB_DPE);
	CTOP_E60A0_INIT(CRG_SUB_DBB);
	CTOP_E60A0_INIT(CRG_SUB_WOV);
	CTOP_E60A0_INIT(CRG_SUB_HDMI);
	CTOP_E60A0_INIT(CRG_SUB_IMX2);

	SYS_DEBUG("%s : Done\n", __func__);
#endif

	return;
}

static inline void _deinit_ctop_reg_o18(void)
{
#if defined(INCLUDE_O18_CHIP_KDRV) && !defined(INCLUDE_KDRV_VER_FPGA)

#define CTOP_O18A0_DEINIT(_m)	\
			do { \
				if(gCTOP_CTRL_O18.shdw.a0._m) kfree((void*)gCTOP_CTRL_O18.shdw.a0._m); \
				if(gCTOP_CTRL_O18.phys.a0._m) iounmap((void *)gCTOP_CTRL_O18.phys.a0._m); \
			} while(0)

	CTOP_O18A0_DEINIT(CTOP_MEU);
	CTOP_O18A0_DEINIT(CTOP_SRE);
	CTOP_O18A0_DEINIT(CTOP_CCO);
	CTOP_O18A0_DEINIT(BMC_SYN);
	CTOP_O18A0_DEINIT(CTOP_DPE);
	CTOP_O18A0_DEINIT(CTOP_IMX);
	CTOP_O18A0_DEINIT(CTOP_TIVG);
	CTOP_O18A0_DEINIT(CTOP_ND0);
	CTOP_O18A0_DEINIT(CTOP_ME1);
	CTOP_O18A0_DEINIT(DPE_CRC);
	CTOP_O18A0_DEINIT(CTRL_EMMC);
	CTOP_O18A0_DEINIT(CTRL_ME1);
	CTOP_O18A0_DEINIT(CTRL_IMX);
	CTOP_O18A0_DEINIT(CTRL_ND1);
	CTOP_O18A0_DEINIT(CTRL_CCO);
	CTOP_O18A0_DEINIT(CTRL_VDEC1);
	CTOP_O18A0_DEINIT(CTRL_EDID);
	CTOP_O18A0_DEINIT(CTRL_VD0);
	CTOP_O18A0_DEINIT(CTRL_TIV);
	CTOP_O18A0_DEINIT(CTRL_GSC);
	CTOP_O18A0_DEINIT(CTRL_BMC);
	CTOP_O18A0_DEINIT(REG_BRIDGE);
	CTOP_O18A0_DEINIT(CTRL_GFX);
	CTOP_O18A0_DEINIT(VSD_CRC);
	CTOP_O18A0_DEINIT(CTRL_MCU);
	CTOP_O18A0_DEINIT(CTRL_CPU);
	CTOP_O18A0_DEINIT(CTRL_TCON);
	CTOP_O18A0_DEINIT(CTRL_ND0);
	CTOP_O18A0_DEINIT(CTRL_VSD);
	CTOP_O18A0_DEINIT(CTRL_LED);
	CTOP_O18A0_DEINIT(CTRL_GEM);
	CTOP_O18A0_DEINIT(CTRL_ME0);
	CTOP_O18A0_DEINIT(CTRL_CVI);
	CTOP_O18A0_DEINIT(CTRL_FMS);
	CTOP_O18A0_DEINIT(CTRL_SRE);
	CTOP_O18A0_DEINIT(CTRL_AUD);
	CTOP_O18A0_DEINIT(CTRL_FMC);

	SYS_DEBUG("NOTE: Done -> de-init CTOP-reg 'Ax' for O18");
#endif

	return;
}

static inline void _deinit_ctop_reg_m19(void)
{
#if defined(INCLUDE_M19_CHIP_KDRV)

#define CTOP_M19A0_DEINIT(_m)	\
do { \
	if(gCTOP_CTRL_M19.shdw.a0._m) kfree((void*)gCTOP_CTRL_M19.shdw.a0._m); \
	if(gCTOP_CTRL_M19.phys.a0._m) iounmap((void *)gCTOP_CTRL_M19.phys.a0._m); \
} while(0)

	CTOP_M19A0_DEINIT(CTOP_FME0 );
	CTOP_M19A0_DEINIT(CTOP_GBM  );
	CTOP_M19A0_DEINIT(CTOP_AUD  );
	CTOP_M19A0_DEINIT(CTOP_EDID );
	CTOP_M19A0_DEINIT(CTOP_BMC  );
	CTOP_M19A0_DEINIT(CTOP_GFX  );
	CTOP_M19A0_DEINIT(CTOP_FMS  );
	CTOP_M19A0_DEINIT(CTOP_DPE  );
	CTOP_M19A0_DEINIT(CTOP_ND0  );
	CTOP_M19A0_DEINIT(CTOP_IMX  );
	CTOP_M19A0_DEINIT(VDEC1_SYN );
	CTOP_M19A0_DEINIT(VDEC0_SYN );
	CTOP_M19A0_DEINIT(AUD_SYN   );
	CTOP_M19A0_DEINIT(M1_SYN    );
	CTOP_M19A0_DEINIT(M0_SYN    );
	CTOP_M19A0_DEINIT(GFX_SYN   );
	CTOP_M19A0_DEINIT(BMC_SYN   );
	CTOP_M19A0_DEINIT(FMS_SYN   );
	CTOP_M19A0_DEINIT(DPE_SYN   );
	CTOP_M19A0_DEINIT(FMC_SYN   );
	CTOP_M19A0_DEINIT(CCO_SYN   );
	CTOP_M19A0_DEINIT(GSC_SYN   );
	CTOP_M19A0_DEINIT(FME0_SYN  );
	CTOP_M19A0_DEINIT(ND1_SYN   );
	CTOP_M19A0_DEINIT(ND0_SYN   );
	CTOP_M19A0_DEINIT(IMX_SYN   );
	CTOP_M19A0_DEINIT(CVI_SYN   );
	CTOP_M19A0_DEINIT(GBM_SYN   );
	CTOP_M19A0_DEINIT(LBM_SYN   );
	CTOP_M19A0_DEINIT(PERI_SYN  );
	CTOP_M19A0_DEINIT(GPU_SYN   );
	CTOP_M19A0_DEINIT(EDID_SYN  );
	CTOP_M19A0_DEINIT(EMMC_SYN  );
	CTOP_M19A0_DEINIT(GEM_SYN   );
	CTOP_M19A0_DEINIT(TI_SYN    );

	SYS_DEBUG("noti: Done, _deinit_ctop_reg_ 'Ax' IN lg1314 \n");

#endif

	return;
}

static inline void _deinit_ctop_reg_o20(void)
{
#if defined(INCLUDE_O20_CHIP_KDRV)

#define CTOP_O20A0_DEINIT(_m)	\
do { \
	if(gCTOP_CTRL_O20.shdw.a0._m) kfree((void*)gCTOP_CTRL_O20.shdw.a0._m); \
	if(gCTOP_CTRL_O20.phys.a0._m) iounmap((void *)gCTOP_CTRL_O20.phys.a0._m); \
} while(0)

	CTOP_O20A0_DEINIT(CTOP_ATG);
	CTOP_O20A0_DEINIT(CTOP_BMC);
	CTOP_O20A0_DEINIT(CTOP_DPE);
	CTOP_O20A0_DEINIT(CTOP_FME1);
	CTOP_O20A0_DEINIT(CTOP_FMS);
	CTOP_O20A0_DEINIT(CTOP_LBM);
	CTOP_O20A0_DEINIT(CTOP_ND0);
	CTOP_O20A0_DEINIT(CTOP_ND1);
	CTOP_O20A0_DEINIT(CTOP_POR);
	CTOP_O20A0_DEINIT(CTOP_VD1);
	CTOP_O20A0_DEINIT(CTOP_WOV);

/* CTOP_SYN */
	CTOP_O20A0_DEINIT(ATG_SYN);
	CTOP_O20A0_DEINIT(BMC_SYN);
	CTOP_O20A0_DEINIT(CCO_SYN);
	CTOP_O20A0_DEINIT(CPU_SYN);
	CTOP_O20A0_DEINIT(CVI_SYN);
	CTOP_O20A0_DEINIT(GSC_SYN);
	CTOP_O20A0_DEINIT(LBM_SYN);
	CTOP_O20A0_DEINIT(WOV_SYN);

	SYS_DEBUG("noti: Done, _deinit_ctop_reg_ 'Ax' IN O20 \n");

#endif

	return;
}

static inline void _deinit_ctop_reg_e60(void)
{
#if defined(INCLUDE_E60_CHIP_KDRV)

#define CTOP_E60A0_DEINIT(_m)	\
do { \
	if(gCTOP_CTRL_E60.shdw.a0._m) kfree((void*)gCTOP_CTRL_E60.shdw.a0._m); \
	if(gCTOP_CTRL_E60.phys.a0._m) iounmap((void *)gCTOP_CTRL_E60.phys.a0._m); \
} while(0)

	/* CTOP SYN */
	CTOP_E60A0_DEINIT(CTOP_SYN_CVI);
	CTOP_E60A0_DEINIT(CTOP_SYN_DBB);
	CTOP_E60A0_DEINIT(CTOP_SYN_DPE);
	CTOP_E60A0_DEINIT(CTOP_SYN_FMC0);
	CTOP_E60A0_DEINIT(CTOP_SYN_FMC1);
	CTOP_E60A0_DEINIT(CTOP_SYN_FME0);
	CTOP_E60A0_DEINIT(CTOP_SYN_FME1);
	CTOP_E60A0_DEINIT(CTOP_SYN_FMS);
	CTOP_E60A0_DEINIT(CTOP_SYN_SRE);
	CTOP_E60A0_DEINIT(CTOP_SYN_WOV);
	CTOP_E60A0_DEINIT(CTOP_SYN_LGSR0);
	CTOP_E60A0_DEINIT(CTOP_SYN_EDID);

	/* CRG SUB */
	CTOP_E60A0_DEINIT(CRG_SUB_CVI);
	CTOP_E60A0_DEINIT(CRG_SUB_DPE);
	CTOP_E60A0_DEINIT(CRG_SUB_DBB);
	CTOP_E60A0_DEINIT(CRG_SUB_WOV);
	CTOP_E60A0_DEINIT(CRG_SUB_HDMI);
	CTOP_E60A0_DEINIT(CRG_SUB_IMX2);

	SYS_DEBUG("%s : Done\n", __func__);
#endif

	return;
}

int REG_CTRL_Init(void)
{
	//int regs_size;
	InitConfig();

	if(0){}
#ifdef INCLUDE_E60_CHIP_KDRV
	else if (lx_chip() == LX_CHIP_E60)
	{
		_init_ctop_reg_e60();
		gMIP_DIG_CTRL_E60.phys.addr = (volatile UINT32 *)ioremap(0xC30C0000, sizeof(MIP_DIG_REG_E60_T));
		gMIP_DIG_CTRL_E60.shdw.addr = (UINT32 *)OS_KMalloc(sizeof(MIP_DIG_REG_E60_T));
	}
#endif
#ifdef INCLUDE_O20_CHIP_KDRV
	else if (lx_chip() == LX_CHIP_O20)
	{
		_init_ctop_reg_o20();
		gMIP_DIG_CTRL_O20.phys.addr = (volatile UINT32 *)ioremap(0xC9208000, sizeof(MIP_DIG_REG_O20_T));
		gMIP_DIG_CTRL_O20.shdw.addr = (UINT32 *)OS_KMalloc(sizeof(MIP_DIG_REG_O20_T));
	}
#endif
#ifdef INCLUDE_M19_CHIP_KDRV
	else if (lx_chip() == LX_CHIP_M19)
	{
		_init_ctop_reg_m19();
		gMIP_DIG_CTRL_M19.phys.addr = (volatile UINT32 *)ioremap(0xC910C000, sizeof(MIP_DIG_REG_M19_T));
		gMIP_DIG_CTRL_M19.shdw.addr = (UINT32 *)OS_KMalloc(sizeof(MIP_DIG_REG_M19_T));
	}
#endif
#ifdef INCLUDE_O18_CHIP_KDRV
	else if (lx_chip_rev() == LX_CHIP_O18)
	{
		_init_ctop_reg_o18();
	}
#endif


#ifndef PLATFORM_FPGA
	// Init ACE registers and etc...
	if(0){}
#ifdef INCLUDE_O18_CHIP_KDRV
	else if(lx_chip() == LX_CHIP_O18)	/* O18 */
	{
		/*
		CTOP_CTRL_O18A0_RdFL(CTRL_BMC, crg_bmc01);
		CTOP_CTRL_O18A0_Wr01(CTRL_BMC, crg_bmc01, swrst_f24m, 0);
		CTOP_CTRL_O18A0_WrFL(CTRL_BMC, crg_bmc01);
		*/
		CTOP_CTRL_O18A0_RdFL(BMC_SYN, bmc_ctr22);
		CTOP_CTRL_O18A0_Wr01(BMC_SYN, bmc_ctr22, reg_videoafe_biaspdb, 1);
		CTOP_CTRL_O18A0_WrFL(BMC_SYN, bmc_ctr22);
		OS_UsecDelay(10);
		CTOP_CTRL_O18A0_RdFL(BMC_SYN, bmc_ctr34);
		CTOP_CTRL_O18A0_Wr01(BMC_SYN, bmc_ctr34, reg_reset_n, 1);
		CTOP_CTRL_O18A0_WrFL(BMC_SYN, bmc_ctr34);
		CTOP_CTRL_O18A0_RdFL(BMC_SYN, bmc_ctr26);
		CTOP_CTRL_O18A0_Wr01(BMC_SYN, bmc_ctr26, reg_refpll_pdb, 1);
		CTOP_CTRL_O18A0_WrFL(BMC_SYN, bmc_ctr26);
	}
#endif

	if(_config->num_internals > 0)
	{
		int i;

		if(lx_i2c_cfg() & LX_I2C_CFG_LEGACY_MODE)
		{
			I2C_Init();
			_i2c_handle = (LX_I2C_DEV_HANDLE*)OS_KMalloc(sizeof(LX_I2C_DEV_HANDLE) * _config->num_internals);
		}

		for(i=0; i<_config->num_internals; i++)
		{
			if(lx_i2c_cfg() & LX_I2C_CFG_LEGACY_MODE)
			{
				_i2c_handle[i] = I2C_DevOpenPriv(_config->internal[i].ch, 1);
			}

			if(0){}
#ifdef INCLUDE_E60_CHIP_KDRV
			else if(lx_chip() == LX_CHIP_E60)
			{
				if(lx_i2c_cfg() & LX_I2C_CFG_LEGACY_MODE)
				{
					I2C_DevSetClock(_i2c_handle[i], _config->internal[i].clock);
				}

			}
#endif
#ifdef INCLUDE_O20_CHIP_KDRV
			else if(lx_chip() == LX_CHIP_O20)
			{
				if(lx_i2c_cfg() & LX_I2C_CFG_LEGACY_MODE)
				{
					I2C_DevSetClock(_i2c_handle[i], _config->internal[i].clock);
				}

			}
#endif
#ifdef INCLUDE_M19_CHIP_KDRV
			else if(lx_chip() == LX_CHIP_M19)	/* O18 */
			{
				if(lx_i2c_cfg() & LX_I2C_CFG_LEGACY_MODE)
				{
					I2C_DevSetClock(_i2c_handle[i], _config->internal[i].clock);
				}
			}
#endif
#ifdef INCLUDE_O18_CHIP_KDRV
			else if(lx_chip() == LX_CHIP_O18)	/* O18 */
			{
				if(lx_i2c_cfg() & LX_I2C_CFG_LEGACY_MODE)
				{
					I2C_DevSetClock(_i2c_handle[i], _config->internal[i].clock);
				}
			}
#endif

			else
			{
				if(lx_i2c_cfg() & LX_I2C_CFG_LEGACY_MODE)
				{
					I2C_DevSetClock(_i2c_handle[i], _config->internal[i].clock);
				}
			}
		}
	}


#endif //PLATFORM_FPGA
#if 0	// MACRO TEST
	ACE_REG_H13A0_RdFL(h13a_version_0);

	CTOP_CTRL_H13A0_RdFL(ctr00_reg_rst_sel);
	CTOP_CTRL_H13A0_Wr01(ctr00_reg_rst_sel,reg_afifo_r,0);
	CTOP_CTRL_H13A0_WrFL(ctr00_reg_rst_sel);

	CPU_TOP_H13A0_RdFL(cpu0_addr_sw_reg_0);
	CPU_TOP_H13A0_Wr01(cpu0_addr_sw_reg_0,cpu0_paddr_app_nor_boot,2);
	CPU_TOP_H13A0_WrFL(cpu0_addr_sw_reg_0);
#endif

	return 0;
}

int REG_CTRL_Free(void)
{

	if(0){}
#ifdef INCLUDE_E60_CHIP_KDRV
	else if (lx_chip() == LX_CHIP_E60)
	{
		_deinit_ctop_reg_e60();

		if(gMIP_DIG_CTRL_E60.shdw.addr)
			OS_Free((void*)gMIP_DIG_CTRL_E60.shdw.addr);
		if(gMIP_DIG_CTRL_E60.phys.addr)
			iounmap((void *)gMIP_DIG_CTRL_E60.phys.addr);
	}
#endif

#ifdef INCLUDE_O20_CHIP_KDRV
	else if (lx_chip() == LX_CHIP_O20)
	{
		_deinit_ctop_reg_o20();

		if(gMIP_DIG_CTRL_O20.shdw.addr)
			OS_Free((void*)gMIP_DIG_CTRL_O20.shdw.addr);
		if(gMIP_DIG_CTRL_O20.phys.addr)
			iounmap((void *)gMIP_DIG_CTRL_O20.phys.addr);
	}
#endif

#ifdef INCLUDE_M19_CHIP_KDRV
	else if (lx_chip() == LX_CHIP_M19)
	{
		_deinit_ctop_reg_m19();

		if(gMIP_DIG_CTRL_M19.shdw.addr)
			OS_Free((void*)gMIP_DIG_CTRL_M19.shdw.addr);
		if(gMIP_DIG_CTRL_M19.phys.addr)
			iounmap((void *)gMIP_DIG_CTRL_M19.phys.addr);
	}
#endif

#ifdef INCLUDE_O18_CHIP_KDRV
	else if(lx_chip() == LX_CHIP_O18)
	{
		_deinit_ctop_reg_o18();
	}
#endif

	return 0;
}


int REG_WriteI2C(UINT32 idx, UINT8 slave, UINT8 reg, UINT8 data)
{
#ifndef PLATFORM_FPGA
	UINT32 i;
	int rc = -1;
	LX_I2C_RW_DATA_T param;
	LX_I2C_INFO_T *pInfo =NULL;

	UINT32 retry = 1;
	LX_REG_CTRL_CFG_T lcfg ;

	lcfg.chip = LX_CHIP_REV(O20,A0);
	lcfg.num_internals = 3;
	lcfg.internal = _stI2cInternalO20_A0;

#ifdef INCLUDE_M19_CHIP_KDRV
	if(lx_chip() == LX_CHIP_M19)       /* M19 */
	{
		lcfg.chip = LX_CHIP_REV(M19,A0);
		lcfg.num_internals = 2;
		lcfg.internal = _stI2cInternalM19_A0;
	}
#endif
#ifdef INCLUDE_O18_CHIP_KDRV
	if(lx_chip() == LX_CHIP_O18)       /* O18 */
	{
		lcfg.chip = LX_CHIP_REV(O18,A0);
		lcfg.num_internals = 3;
		lcfg.internal = _stI2cInternalO18_A0;
	}
#endif
#ifdef INCLUDE_O20_CHIP_KDRV
	if(lx_chip() == LX_CHIP_O20)       /* O20 */
	{
		lcfg.chip = LX_CHIP_REV(O20,A0);
		lcfg.num_internals = 3;
		lcfg.internal = _stI2cInternalO20_A0;
	}
#endif
#ifdef INCLUDE_E60_CHIP_KDRV
	if(lx_chip() == LX_CHIP_E60)       /* E60 */
	{
		lcfg.chip = LX_CHIP_REV(E60,A0);
		lcfg.num_internals = 3;
		lcfg.internal = _stI2cInternalE60_A0;
	}
#endif
	if(lx_i2c_cfg() & LX_I2C_CFG_LEGACY_MODE)
	{
		if(idx >= lcfg.num_internals)
		{
			SYS_ERROR("Not supported !!!\n");
			return -1;
		}

		param.slaveAddr		= slave;
		param.subAddrSize	= 1;
		param.subAddr[0]	= reg;
		param.buf			= &data;
		param.bufSize		= 1;
		param.clock			= I2C_CLOCK_INVALID;	//use initial clock
		param.flag			= 0;

		for(i=0; i<retry; i++)
		{
			rc = I2C_DevTransfer(_i2c_handle[idx], &param, I2C_WRITE_MODE);
			if(rc >= 0) break;
		}

		if(rc < 0)
		{
			pInfo = (LX_I2C_INFO_T *)(_i2c_handle[idx]);
			SYS_ERROR("Internal i2c write failed. ch[%d:%d] slave=0x%02x, reg=0x%02x\n",
				pInfo->ch,pInfo->inited,slave, reg);
		}
	}
	else /* I2C_KERNEL_API */
	{
		UINT8 sub_addr_size;
		UINT8 data_size;
		UINT8 sbuf[SBUF_SIZE];
		struct i2c_adapter *adap;
		struct i2c_msg msg[1];

		adap = i2c_get_adapter(lcfg.internal[idx].ch  );

		if (!adap)
		return -ENODEV;

		sub_addr_size = 1;
		data_size =	1 ;

		switch (lcfg.internal[idx].clock)
		{
			case I2C_CLOCK_50KHZ:  	msg[0].flags = I2C_M_CLK__50KHZ;
				break;
			case I2C_CLOCK_100KHZ:  msg[0].flags = I2C_M_CLK_100KHZ;
				break;
			case I2C_CLOCK_400KHZ:  msg[0].flags = I2C_M_CLK_400KHZ;
				break;
			case I2C_CLOCK_800KHZ:  msg[0].flags = I2C_M_CLK_800KHZ;
				break;
			default: 				msg[0].flags = I2C_M_CLK_DEAFULT;
				break;
		}

		msg[0].addr = (slave >> 1) & 0x7f;    /* I2C address of chip */
		msg[0].len = sub_addr_size + data_size;
		msg[0].buf = (void __force *)sbuf;

		msg[0].buf[0] = reg;
		msg[0].buf[1] = data;

		for(i=0; i<retry; i++)
		{
			rc = i2c_transfer(adap, msg, 1);
			if(rc >= 0) break;
		}

		i2c_put_adapter(adap);

		rc = (rc >= 0) ? 1 :rc;
	}

	if(rc < 0)
	{
		SYS_ERROR("Internal i2c write failed. ch[%d] slave=0x%02x, reg=0x%02x\n",
			lcfg.internal[idx].ch ,slave, reg);
	}

	return rc;
#else
	return -1;
#endif
}

int REG_ReadI2C(UINT32 idx, UINT8 slave, UINT8 reg, UINT8* data)
{
#ifndef PLATFORM_FPGA
	UINT32 i;
	int rc = -1;
	LX_I2C_RW_DATA_T param;
	UINT32 retry = 1;
	LX_I2C_INFO_T *pInfo = NULL;
	LX_REG_CTRL_CFG_T lcfg ;

	lcfg.chip = LX_CHIP_REV(O20,A0);
	lcfg.num_internals = 3;
	lcfg.internal = _stI2cInternalO20_A0;

#ifdef INCLUDE_M19_CHIP_KDRV
	if(lx_chip() == LX_CHIP_M19)       /* M19 */
	{
		lcfg.chip = LX_CHIP_REV(M19,A0);
		lcfg.num_internals = 2;
		lcfg.internal = _stI2cInternalM19_A0;
	}
#endif
#ifdef INCLUDE_O18_CHIP_KDRV
	if(lx_chip() == LX_CHIP_O18)       /* O18 */
	{
		lcfg.chip = LX_CHIP_REV(O18,A0);
		lcfg.num_internals = 3;
		lcfg.internal = _stI2cInternalO18_A0;
	}
#endif
#ifdef INCLUDE_O20_CHIP_KDRV
	if(lx_chip() == LX_CHIP_O20)       /* O20 */
	{
		lcfg.chip = LX_CHIP_REV(O20,A0);
		lcfg.num_internals = 3;
		lcfg.internal = _stI2cInternalO20_A0;
	}
#endif
#ifdef INCLUDE_E60_CHIP_KDRV
	if(lx_chip() == LX_CHIP_E60)       /* E60 */
	{
		lcfg.chip = LX_CHIP_REV(E60,A0);
		lcfg.num_internals = 3;
		lcfg.internal = _stI2cInternalE60_A0;
	}
#endif

//printk("REG_ReadI2C....idx:%d,slave:0x%2x,reg:0x%02x,data:%x\n",idx,slave,reg,data);

	if(lx_i2c_cfg() & LX_I2C_CFG_LEGACY_MODE)
	{
		if(idx >= lcfg.num_internals)
		{
			SYS_ERROR("Not supported !!!\n");
			return -1;
		}

		param.slaveAddr		= slave;
		param.subAddrSize	= 1;
		param.subAddr[0]	= reg;
		param.buf			= data;
		param.bufSize		= 1;
		param.clock			= I2C_CLOCK_INVALID;	//use initial clock
		param.flag			= 0;

		for(i=0; i<retry; i++)
		{
			rc = I2C_DevTransfer(_i2c_handle[idx], &param, I2C_READ_MODE);
			if(rc >= 0) break;
		}

		if(rc < 0)
		{
			pInfo = (LX_I2C_INFO_T *)(_i2c_handle[idx]);
			SYS_ERROR("Internal i2c read failed. ch[%d:%d] slave=0x%02x, reg=0x%02x\n",
				pInfo->ch,pInfo->inited,slave, reg);
		}
	}
	else /* I2C_KERNEL_API */
	{
		UINT8 sub_addr_size;
		UINT8 data_size;
		UINT8 msg_num_index;
		UINT8 addrbuf[SUBADDR_MAX_SIZE],databuf[SBUF_SIZE];
		//UINT8*  mbuf = NULL;
		struct i2c_adapter *adap;
		struct i2c_msg msg[2];

		adap = i2c_get_adapter(lcfg.internal[idx].ch);

		if (!adap)
			return -ENODEV;

		sub_addr_size = 1 ;
		data_size =  1 ;


		msg[0].addr = (slave >> 1) & 0x7f;    /* I2C address of chip */
		msg[0].len = sub_addr_size ;
		msg[0].buf = (void __force *)addrbuf;
		msg[0].buf[0] = reg;


		msg[1].addr = msg[0].addr;   /* I2C address of chip */
		msg[1].len= data_size;

		switch (lcfg.internal[idx].clock)
		{
			case I2C_CLOCK_50KHZ:	msg[0].flags = I2C_M_CLK__50KHZ;
									msg[1].flags = I2C_M_RD | I2C_M_CLK__50KHZ;
			 break;
			case I2C_CLOCK_100KHZ: 	msg[0].flags = I2C_M_CLK_100KHZ;
									msg[1].flags = I2C_M_RD | I2C_M_CLK_100KHZ;
			 break;
			case I2C_CLOCK_400KHZ: 	msg[0].flags = I2C_M_CLK_400KHZ;
									msg[1].flags = I2C_M_RD | I2C_M_CLK_400KHZ;
			 break;
			case I2C_CLOCK_800KHZ: 	msg[0].flags = I2C_M_CLK_800KHZ;
									msg[1].flags = I2C_M_RD | I2C_M_CLK_800KHZ;
			 break;
			default:
									msg[0].flags = I2C_M_CLK_DEAFULT;
									msg[1].flags = I2C_M_RD | I2C_M_CLK_DEAFULT;
			 break;
		}

		msg_num_index = 1;

		msg[msg_num_index].buf = (void __force *)databuf;

		for(i=0; i<retry; i++)
		{
			rc = i2c_transfer(adap, msg, msg_num_index+1);
			if(rc >= 0) break;
		}

		i2c_put_adapter(adap);

		if (rc >= 0)
		{
			memcpy(data ,(__u8 *)(msg[msg_num_index].buf),data_size);
			rc = data_size;
		}
		else
		{
			SYS_ERROR("Internal i2c write failed. ch[%d] slave=0x%02x, reg=0x%02x\n",
				lcfg.internal[idx].ch,slave, reg);
		}
	}

	return rc;
#else
	return -1;
#endif
}


int REG_WriteI2CL(UINT32 idx, UINT8 slave, UINT8 reg, UINT8 *data, UINT8 len)
{
#ifndef PLATFORM_FPGA
	UINT32 i;
	int rc = -1;
	LX_I2C_RW_DATA_T param;
	LX_I2C_INFO_T *pInfo =NULL;

	UINT32 retry = 1;
	LX_REG_CTRL_CFG_T lcfg ;

	lcfg.chip = LX_CHIP_REV(O20,A0);
	lcfg.num_internals = 3;
	lcfg.internal = _stI2cInternalO20_A0;

#ifdef INCLUDE_M19_CHIP_KDRV
	if(lx_chip() == LX_CHIP_M19)       /* M19 */
	{
		lcfg.chip = LX_CHIP_REV(M19,A0);
		lcfg.num_internals = 2;
		lcfg.internal = _stI2cInternalM19_A0;
	}
#endif
#ifdef INCLUDE_O18_CHIP_KDRV
	if(lx_chip() == LX_CHIP_O18)       /* O18 */
	{
		lcfg.chip = LX_CHIP_REV(O18,A0);
		lcfg.num_internals = 3;
		lcfg.internal = _stI2cInternalO18_A0;
	}
#endif
#ifdef INCLUDE_O20_CHIP_KDRV
	if(lx_chip() == LX_CHIP_O20)       /* O20 */
	{
		lcfg.chip = LX_CHIP_REV(O20,A0);
		lcfg.num_internals = 3;
		lcfg.internal = _stI2cInternalO20_A0;
	}
#endif
#ifdef INCLUDE_E60_CHIP_KDRV
	if(lx_chip() == LX_CHIP_E60)       /* E60 */
	{
		lcfg.chip = LX_CHIP_REV(E60,A0);
		lcfg.num_internals = 3;
		lcfg.internal = _stI2cInternalE60_A0;
	}
#endif
	if(lx_i2c_cfg() & LX_I2C_CFG_LEGACY_MODE)
	{
		if((data == NULL ) || (len < 0))
		{
			SYS_ERROR("check param\n");
			return -1;
		}

		if(idx >= lcfg.num_internals)
		{
			SYS_ERROR("Not supported !!!\n");
			return -1;
		}

		param.slaveAddr		= slave;
		param.subAddrSize	= 1;
		param.subAddr[0]	= reg;
		param.buf			= data;
		param.bufSize		= len;
		param.clock			= I2C_CLOCK_INVALID;	//use initial clock
		param.flag			= 0;

		for(i=0; i<retry; i++)
		{
			rc = I2C_DevTransfer(_i2c_handle[idx], &param, I2C_WRITE_MODE);
			if(rc >= 0) break;
		}

		if(rc < 0)
		{
			pInfo = (LX_I2C_INFO_T *)(_i2c_handle[idx]);
			SYS_ERROR("InternAL i2c write failed. ch[%d:%d] slave=0x%02x, reg=0x%02x\n",
				pInfo->ch,pInfo->inited,slave, reg);
		}
	}
	else /* I2C_KERNEL_API */
	{
		UINT8 sub_addr_size;
		UINT8 data_size;
		UINT8 sbuf[SBUF_SIZE];
		struct i2c_adapter *adap;
		struct i2c_msg msg[1];

		if((data == NULL ) || (len < 0))
		{
			SYS_ERROR("check param\n");
			return -1;
		}

		adap = i2c_get_adapter(lcfg.internal[idx].ch  );

		if (!adap)
			return -ENODEV;

		sub_addr_size = 1;
		data_size =	len;

		switch (lcfg.internal[idx].clock)
		{
			case I2C_CLOCK_50KHZ:  	msg[0].flags = I2C_M_CLK__50KHZ;
				break;
			case I2C_CLOCK_100KHZ:  msg[0].flags = I2C_M_CLK_100KHZ;
				break;
			case I2C_CLOCK_400KHZ:  msg[0].flags = I2C_M_CLK_400KHZ;
				break;
			case I2C_CLOCK_800KHZ:  msg[0].flags = I2C_M_CLK_800KHZ;
				break;
			default: 				msg[0].flags = I2C_M_CLK_DEAFULT;
				break;
		}

		msg[0].addr = (slave >> 1) & 0x7f;    /* I2C address of chip */
		msg[0].len = sub_addr_size + data_size;
		msg[0].buf = (void __force *)sbuf;

		msg[0].buf[0] = reg;

		for(i=0; i<len; i++)
			msg[0].buf[i+1] = data[i];

		for(i=0; i<retry; i++)
		{
			rc = i2c_transfer(adap, msg, 1);
			if(rc >= 0) break;
		}

		i2c_put_adapter(adap);

		rc = (rc >= 0) ? len :rc;
	}

	if(rc < 0)
	{
		SYS_ERROR("InternaL i2c write failed. ch[%d] slave=0x%02x, reg=0x%02x\n",
			lcfg.internal[idx].ch ,slave, reg);
	}

	return rc;
#else
	return -1;
#endif
}

int REG_ReadI2CL(UINT32 idx, UINT8 slave, UINT8 reg, UINT8* data ,UINT8 len)
{
#ifndef PLATFORM_FPGA
	UINT32 i;
	int rc = -1;
	LX_I2C_RW_DATA_T param;
	UINT32 retry = 1;
	LX_I2C_INFO_T *pInfo = NULL;
	LX_REG_CTRL_CFG_T lcfg ;

	lcfg.chip = LX_CHIP_REV(O20,A0);
	lcfg.num_internals = 3;
	lcfg.internal = _stI2cInternalO20_A0;

#ifdef INCLUDE_M19_CHIP_KDRV
	if(lx_chip() == LX_CHIP_M19)       /* M19 */
	{
		lcfg.chip = LX_CHIP_REV(M19,A0);
		lcfg.num_internals = 2;
		lcfg.internal = _stI2cInternalM19_A0;
	}
#endif
#ifdef INCLUDE_O18_CHIP_KDRV
	if(lx_chip() == LX_CHIP_O18)       /* O18 */
	{
		lcfg.chip = LX_CHIP_REV(O18,A0);
		lcfg.num_internals = 3;
		lcfg.internal = _stI2cInternalO18_A0;
	}
#endif
#ifdef INCLUDE_O20_CHIP_KDRV
	if(lx_chip() == LX_CHIP_O20)       /* O20 */
	{
		lcfg.chip = LX_CHIP_REV(O20,A0);
		lcfg.num_internals = 3;
		lcfg.internal = _stI2cInternalO20_A0;
	}
#endif
#ifdef INCLUDE_E60_CHIP_KDRV
	if(lx_chip() == LX_CHIP_E60)       /* E60 */
	{
		lcfg.chip = LX_CHIP_REV(E60,A0);
		lcfg.num_internals = 3;
		lcfg.internal = _stI2cInternalE60_A0;
	}
#endif

//printk("REG_ReadI2C....idx:%d,slave:0x%2x,reg:0x%02x,data:%x\n",idx,slave,reg,data);

	if(lx_i2c_cfg() & LX_I2C_CFG_LEGACY_MODE)
	{
		if((data == NULL ) || (len < 0))
		{
			SYS_ERROR("check param\n");
			return -1;
		}

		if(idx >= lcfg.num_internals)
		{
			SYS_ERROR("Not supported !!!\n");
			return -1;
		}

		param.slaveAddr		= slave;
		param.subAddrSize	= 1;
		param.subAddr[0]	= reg;
		param.buf			= data;
		param.bufSize		= len;
		param.clock			= I2C_CLOCK_INVALID;	//use initial clock
		param.flag			= 0;

		for(i=0; i<retry; i++)
		{
			rc = I2C_DevTransfer(_i2c_handle[idx], &param, I2C_READ_MODE);
			if(rc >= 0) break;
		}

		if(rc < 0)
		{
			pInfo = (LX_I2C_INFO_T *)(_i2c_handle[idx]);
			SYS_ERROR("InternAL i2c read failed. ch[%d:%d] slave=0x%02x, reg=0x%02x\n",
				pInfo->ch,pInfo->inited,slave, reg);
		}
	}
	else /* I2C_KERNEL_API */
	{
		UINT8 sub_addr_size;
		UINT8 data_size;
		UINT8 msg_num_index;
		UINT8 addrbuf[SUBADDR_MAX_SIZE],databuf[SBUF_SIZE];
		struct i2c_adapter *adap;
		struct i2c_msg msg[2];

		if((data == NULL ) || (len < 0))
		{
			SYS_ERROR("check param\n");
			return -1;
		}

		adap = i2c_get_adapter(lcfg.internal[idx].ch);

		if (!adap)
			return -ENODEV;

		sub_addr_size = 1 ;
		data_size =  len ;


		msg[0].addr = (slave >> 1) & 0x7f;    /* I2C address of chip */
		msg[0].len = sub_addr_size ;
		msg[0].buf = (void __force *)addrbuf;
		msg[0].buf[0] = reg;


		msg[1].addr = msg[0].addr;   /* I2C address of chip */
		msg[1].len= data_size;

		switch (lcfg.internal[idx].clock)
		{
			case I2C_CLOCK_50KHZ:	msg[0].flags = I2C_M_CLK__50KHZ;
									msg[1].flags = I2C_M_RD | I2C_M_CLK__50KHZ;
			 break;
			case I2C_CLOCK_100KHZ: 	msg[0].flags = I2C_M_CLK_100KHZ;
									msg[1].flags = I2C_M_RD | I2C_M_CLK_100KHZ;
			 break;
			case I2C_CLOCK_400KHZ: 	msg[0].flags = I2C_M_CLK_400KHZ;
									msg[1].flags = I2C_M_RD | I2C_M_CLK_400KHZ;
			 break;
			case I2C_CLOCK_800KHZ: 	msg[0].flags = I2C_M_CLK_800KHZ;
									msg[1].flags = I2C_M_RD | I2C_M_CLK_800KHZ;
			 break;
			default:
									msg[0].flags = I2C_M_CLK_DEAFULT;
									msg[1].flags = I2C_M_RD | I2C_M_CLK_DEAFULT;
			 break;
		}

		msg_num_index = 1;

		msg[msg_num_index].buf = (void __force *)databuf;

		for(i=0; i<retry; i++)
		{
			rc = i2c_transfer(adap, msg, msg_num_index+1);
			if(rc >= 0) break;
		}

		i2c_put_adapter(adap);

		if (rc >= 0)
		{
			memcpy(data ,(__u8 *)(msg[msg_num_index].buf),data_size);
			rc = data_size;
		}
		else
		{
			SYS_ERROR("InternaL i2c read failed. ch[%d] slave=0x%02x, reg=0x%02x\n",
				lcfg.internal[idx].ch,slave, reg);
		}
	}

	return rc;
#else
	return -1;
#endif
}


int ACE_RegWrite(UINT8 slave, UINT8 reg, UINT8 data)
{
#ifndef PLATFORM_FPGA
	return REG_WriteI2C(0, slave, reg, data);
#else
	return -1;
#endif
}

int ACE_RegRead(UINT8 slave, UINT8 reg, UINT8* data)
{
#ifndef PLATFORM_FPGA
	return REG_ReadI2C(0, slave, reg, data);
#else
	return -1;
#endif
}

