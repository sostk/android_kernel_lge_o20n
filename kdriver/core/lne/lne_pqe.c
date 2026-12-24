/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2020 by LG Electronics Inc.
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
 *  pqe lne device driver
 *
 *  author      Youngwoo Jin ( youngwoo.jin@lge.com )
 *  version     1.0
 *  date        2020.06.18
 *
 */

/*------------------------------------------------------------------------------
    Control Constants
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
    File Inclusions
------------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/completion.h>
#include <linux/workqueue.h>
#include <asm/io.h>

#include "proc_util.h"
#include "debug_util.h"

#include "logm.h"

#include "lne_drv.h"
#if defined (CHIP_NAME_e60)
#include "e60/sys/ctop_ctrl_reg_e60.h"
#include "reg/e60/lne_pqe_reg_e60a0.h"
#elif defined (CHIP_NAME_o20)
#include "o20/sys/ctop_ctrl_reg_o20.h"
#include "reg/o20/lne_pqe_reg_o20a0.h"
#else
#error unknown chipset
#endif

/*------------------------------------------------------------------------------
    Constant Definitions
------------------------------------------------------------------------------*/
#if defined (CHIP_NAME_e60)
#define LNE_REG_TYPE        LNE_PQE_REG_E60A0_T
#define LNE_TILE_TYPE       LNE_TILE_E60A0_REG
#define LNE_TILE_BASE       LNE_PQE_REG_E60A0_TILE_BASE
#define LNE_TILELET_TYPE    LNE_TILELET_E60A0_REG
#define LNE_TILELET_BASE    LNE_PQE_REG_E60A0_TILELET_BASE
#define LNE_SYSREG_TYPE     LNE_SYSREG_E60A0_REG
#define LNE_SYSREG_BASE     LNE_PQE_REG_E60A0_SYSREG_BASE
#elif defined (CHIP_NAME_o20)
#define LNE_REG_TYPE        LNE_PQE_REG_O20A0_T
#define LNE_TILE_TYPE       LNE_TILE_O20A0_REG
#define LNE_TILE_BASE       LNE_PQE_REG_O20A0_TILE_BASE
#define LNE_TILELET_TYPE    LNE_TILELET_O20A0_REG
#define LNE_TILELET_BASE    LNE_PQE_REG_O20A0_TILELET_BASE
#define LNE_SYSREG_TYPE     LNE_SYSREG_O20A0_REG
#define LNE_SYSREG_BASE     LNE_PQE_REG_O20A0_SYSREG_BASE
#endif

/*------------------------------------------------------------------------------
    Macro Definitions
------------------------------------------------------------------------------*/
#define trace(fmt,args...)  logm_trace (lne_pqe, fmt, ##args)
#define debug(fmt,args...)  logm_debug (lne_pqe, fmt, ##args)
#define info(fmt,args...)   logm_info (lne_pqe, fmt, ##args)
#define noti(fmt,args...)   logm_noti (lne_pqe, fmt, ##args)
#define warn(fmt,args...)   logm_warning (lne_pqe, fmt, ##args)
#define error(fmt,args...)  logm_error (lne_pqe, fmt, ##args)

/*------------------------------------------------------------------------------
    Type Definitions
------------------------------------------------------------------------------*/
struct lne_hw_pqe
{
    LNE_REG_TYPE regs;
    struct delayed_work work;
    struct completion done;
    bool run_wait;
};

/*------------------------------------------------------------------------------
    External Function Prototype Declarations
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
    External Variables
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
    global Variables
------------------------------------------------------------------------------*/
logm_define (lne_pqe, log_level_noti);

/*------------------------------------------------------------------------------
    Static Function Prototypes Declarations
------------------------------------------------------------------------------*/
static int _lne_pqe_module_init (void);
static void _lne_pqe_module_exit (void);
static int _lne_pqe_init (struct lne_hw *hw);
static int _lne_pqe_reset (struct lne_hw *hw);
static int _lne_pqe_run (struct lne_hw *hw, struct lne_run_param *param);

/*------------------------------------------------------------------------------
    Static Variables
------------------------------------------------------------------------------*/
static struct lne_hw_pqe _lne_hw_pqe;
static struct lne_hw _lne_pqe = {
    .name = "pqe",
    .init = _lne_pqe_init,
    .reset = _lne_pqe_reset,
    .run = _lne_pqe_run,
    .private = (void *) &_lne_hw_pqe,
};

/*==============================================================================
    Implementation Group
==============================================================================*/

static void _lne_ha_reset (void)
{
#ifdef CHIP_NAME_e60
    CTOP_CTRL_E60Ax_RdFL (CRG_SUB_IMX2, crg_imx201);
    CTOP_CTRL_E60Ax_Wr01 (CRG_SUB_IMX2, crg_imx201, reg_imx2__soft_rst_lne_core0_n, 0x1);
    CTOP_CTRL_E60Ax_WrFL (CRG_SUB_IMX2, crg_imx201);
    CTOP_CTRL_E60Ax_Wr01 (CRG_SUB_IMX2, crg_imx201, reg_imx2__soft_rst_lne_core0_n, 0x0);
    CTOP_CTRL_E60Ax_WrFL (CRG_SUB_IMX2, crg_imx201);
#else
/*    CTOP_CTRL_O20Bx_RdFL (LGSR_SYN, crg_lgsr01);
    CTOP_CTRL_O20Bx_Wr01 (LGSR_SYN, crg_lgsr01, reg_lgsr__soft_rst_lne_n, 0x1);
    CTOP_CTRL_O20Bx_WrFL (LGSR_SYN, crg_lgsr01);

    CTOP_CTRL_O20Bx_RdFL (LGSR_SYN, crg_lgsr01);
    CTOP_CTRL_O20Bx_Wr01 (LGSR_SYN, crg_lgsr01, reg_lgsr__soft_rst_lne_n, 0x0);
    CTOP_CTRL_O20Bx_WrFL (LGSR_SYN, crg_lgsr01);*/
#endif
}

static void _lne_hal_init (void)
{
#if defined (CHIP_NAME_e60)
    _lne_hw_pqe.regs.tile->tle_reg_irqgrp.intr_grp = 0xf;
#elif defined (CHIP_NAME_o20)
    _lne_hw_pqe.regs.tile->tle_reg_irqgrp.intr_grp = 0x3;
#endif

    _lne_hw_pqe.regs.tile->tle_reg_config.pf_cnt0_en = 0x1;
    _lne_hw_pqe.regs.tile->tle_reg_config.pf_cnt1_en = 0x1;
}

static void _lne_hal_interrupt_enable (bool enable)
{
    if (enable)
    {
#if defined (CHIP_NAME_e60)
        _lne_hw_pqe.regs.tile->tle_reg_irqenset.intr_en_set = 0xf;
#elif defined (CHIP_NAME_o20)
        _lne_hw_pqe.regs.tile->tle_reg_irqenset.intr_en_set = 0x3;
#endif
    }
    else
    {
        _lne_hw_pqe.regs.tile->tle_reg_irqenset.intr_en_set = 0x0;
    }
}

static bool _lne_hal_get_interrupt_status (void)
{
    unsigned int irq_status;

    irq_status = _lne_hw_pqe.regs.tile->tle_reg_irqst.insr_st;

#if defined (CHIP_NAME_e60)
    if (irq_status == 0xf)
#elif defined (CHIP_NAME_o20)
    if (irq_status == 0x3)
#endif
    {
        return true;
    }

    return false;
}

static void _lne_hal_clear_interrupt (void)
{
#if defined (CHIP_NAME_e60)
    _lne_hw_pqe.regs.tile->tle_reg_irqclr.intr_clr = 0xf;
#elif defined (CHIP_NAME_o20)
    _lne_hw_pqe.regs.tile->tle_reg_irqclr.intr_clr = 0x3;
#endif
}

static void _lne_hal_set_firmware (phys_addr_t addr)
{
    _lne_hw_pqe.regs.tile->tltb_reg_icbaddr.ic_base_addr = (uint32_t) addr;
}

static void _lne_hal_set_weight (phys_addr_t addr)
{
    _lne_hw_pqe.regs.tile->tle_reg_gpr2.gpr2 = (uint32_t) addr;
}

static void _lne_hal_set_input (phys_addr_t addr)
{
    _lne_hw_pqe.regs.tile->tle_reg_gpr0.gpr0 = (uint32_t) addr;
}

static void _lne_hal_set_output (phys_addr_t addr)
{
    _lne_hw_pqe.regs.tile->tle_reg_gpr1.gpr1 = (uint32_t) addr;
}

static void _lne_hal_run_enable (bool enable)
{
    if (enable)
    {
        _lne_hw_pqe.regs.tile->tltb_reg_config0.tlt_start = 0x1;
    }
    else
    {
        _lne_hw_pqe.regs.tile->tltb_reg_config0.tlt_start = 0x0;
    }
}

static void _lne_pqe_work (struct work_struct *work)
{
    struct lne_hw_pqe *lne_hw_pqe =
        container_of ((struct delayed_work *) work, struct lne_hw_pqe, work);

    trace ("check done : %d\n", _lne_hal_get_interrupt_status ());

    if (_lne_hal_get_interrupt_status ())
    {
        _lne_hal_clear_interrupt ();

        complete_all (&lne_hw_pqe->done);
    }
    else if (lne_hw_pqe->run_wait)
    {
        schedule_delayed_work (&lne_hw_pqe->work, msecs_to_jiffies (5));
    }
}

static int _lne_pqe_init (struct lne_hw *hw)
{
    info ("init %s", hw->name);

    _lne_ha_reset ();
    _lne_hal_init ();
    _lne_hal_interrupt_enable (false);

    info ("init done\n");

    return 0;
}

static int _lne_pqe_reset (struct lne_hw *hw)
{
    info ("reset %s\n", hw->name);

    _lne_ha_reset ();

    info ("reset done\n");

    return 0;
}

static int _lne_pqe_run (struct lne_hw *hw, struct lne_run_param *param)
{
    struct lne_hw_pqe *lne_hw_pqe = (struct lne_hw_pqe *) hw->private;

    debug ("run %s\n", hw->name);

    _lne_ha_reset ();
    _lne_hal_init ();

    _lne_hal_set_firmware (param->firmware.phys_addr);
    _lne_hal_set_weight (param->weight.phys_addr);
    _lne_hal_set_input (param->input.phys_addr);
    _lne_hal_set_output (param->output.phys_addr);
    _lne_hal_run_enable (true);

    INIT_DELAYED_WORK (&lne_hw_pqe->work, _lne_pqe_work);
    init_completion (&lne_hw_pqe->done);
    lne_hw_pqe->run_wait = true;

    schedule_delayed_work (&lne_hw_pqe->work, msecs_to_jiffies (5));

    trace ("wait complete\n");

    if (wait_for_completion_interruptible_timeout (&lne_hw_pqe->done, msecs_to_jiffies (1000)) <= 0)
    {
        warn ("run fail\n");
        lne_hw_pqe->run_wait = false;
        return -1;
    }

    debug ("run done\n");

    return 0;
}

/**
 * initialize pqe lne device.
*/
static int _lne_pqe_module_init (void)
{
    noti ("initialize LNE PQE device\n");

    _lne_hw_pqe.regs.tile = (LNE_TILE_TYPE *) ioremap (LNE_TILE_BASE, sizeof (LNE_TILE_TYPE));
    if (!_lne_hw_pqe.regs.tile)
    {
        error ("tile remap fail\n");
        return -EFAULT;
    }

    _lne_hw_pqe.regs.tilelet =
        (LNE_TILELET_TYPE *) ioremap (LNE_TILELET_BASE, sizeof (LNE_TILELET_TYPE));
    if (!_lne_hw_pqe.regs.tilelet)
    {
        iounmap (_lne_hw_pqe.regs.tile);
        error ("tilelet remap fail\n");
        return -EFAULT;
    }

    _lne_hw_pqe.regs.sysreg =
        (LNE_SYSREG_TYPE *) ioremap (LNE_SYSREG_BASE, sizeof (LNE_SYSREG_TYPE));
    if (!_lne_hw_pqe.regs.sysreg)
    {
        iounmap (_lne_hw_pqe.regs.tile);
        iounmap (_lne_hw_pqe.regs.tilelet);
        error ("sysreg remap fail\n");
        return -EFAULT;
    }

    return lne_hw_register (&_lne_pqe);
}

/**
 * cleanup pqe lne device.
*/
static void _lne_pqe_module_exit (void)
{
    noti ("exit LNE PQE device\n");

    if (_lne_hw_pqe.regs.tile)
    {
        iounmap (_lne_hw_pqe.regs.tile);
    }

    if (_lne_hw_pqe.regs.tilelet)
    {
        iounmap (_lne_hw_pqe.regs.tilelet);
    }

    if (_lne_hw_pqe.regs.sysreg)
    {
        iounmap (_lne_hw_pqe.regs.sysreg);
    }

    return;
}

module_init (_lne_pqe_module_init);
module_exit (_lne_pqe_module_exit);

MODULE_AUTHOR ("LGE");
MODULE_DESCRIPTION ("PQE LNE driver");
MODULE_LICENSE ("GPL");
