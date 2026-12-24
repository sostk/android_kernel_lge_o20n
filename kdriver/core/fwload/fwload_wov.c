
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/pm.h>
#include <asm/io.h>

#if defined(CHIP_NAME_o20)
typedef unsigned int UINT32;
#include "chip/o20/sys/ctop_ctrl_reg_o20.h"
#elif defined(CHIP_NAME_e60)
typedef unsigned int UINT32;
#include "chip/e60/sys/ctop_ctrl_reg_e60.h"
#include "core/audio/audio_cfg.h"
#include "core/lgbus/lgbus_cfg.h"
#endif

#include "os_util.h"
#include "hma_alloc.h"
#include "fwload.h"
#include "fwload_drv.h"
#include "fwload_wov.h"

static int debug_level;
module_param(debug_level, int, 0644);

#define debug(fmt,args...)	do{ if (debug_level > 0) printk(KERN_DEBUG"%16s.%d: "fmt,__func__,__LINE__,##args); }while(0)
#define info(fmt,args...)	printk(KERN_INFO"%16s.%d: "fmt,__func__,__LINE__,##args)
#define noti(fmt,args...)	printk(KERN_INFO"%16s.%d: "fmt,__func__,__LINE__,##args)
#define error(fmt,args...)	printk(KERN_ERR"%16s.%d: "fmt,__func__,__LINE__,##args)

#if defined(CHIP_NAME_e60)
#define WOV_MEM_SIZE                (0x1000000)
#define WOV_FW_MAX_SIZE             (0x100000)
#define WOV_FW_RAM_OFFSET           (WOV_FW_MAX_SIZE * 2)
#define WOV_FW_ROM(_offset)         (0x00000000)
#define WOV_FW_RAM(_offset)         (WOV_FW_RAM_OFFSET + _offset)
#define convert_to_mcu_addr(_addr) ((_addr >= 0xf0000000) ? ((_addr & 0x0fffffff) | 0xc0000000) : \
    ((_addr < WOV_FW_RAM_OFFSET) ? ((_addr & 0x0fffffff) | 0x50000000) : \
    (((_addr - WOV_FW_RAM_OFFSET) & 0x0fffffff) | 0x70000000)))
#else
#define convert_to_mcu_addr(_addr) ((_addr & 0x0fffffff) | 0xc0000000)
#endif

static volatile uint32_t *wov_ipc;

#define WOV_IPC_BASE	0xF2202000
#define WOV_IPC_SIZE	0x0800

#define WOV_IPC_WR(name, value)	do{ wov_ipc[name / 4] = (value); }while(0)
#define WOV_IPC_RD(name)	(wov_ipc[name / 4])

#define WOVIPC_NET6_SIZE            0x012C
#define WOVIPC_NET6_START_ADDR      0x0128
#define WOVIPC_GRAM6_SIZE           0x0124
#define WOVIPC_GRAM6_START_ADDR     0x0120
#define WOVIPC_NET5_SIZE            0x011C
#define WOVIPC_NET5_START_ADDR      0x0118
#define WOVIPC_GRAM5_SIZE           0x0114
#define WOVIPC_GRAM5_START_ADDR     0x0110
#define WOVIPC_NET4_SIZE            0x010C
#define WOVIPC_NET4_START_ADDR      0x0108
#define WOVIPC_GRAM4_SIZE           0x0104
#define WOVIPC_GRAM4_START_ADDR     0x0100
#define WOVIPC_NET3_SIZE            0x00FC
#define WOVIPC_NET3_START_ADDR      0x00F8
#define WOVIPC_GRAM3_SIZE           0x00F4
#define WOVIPC_GRAM3_START_ADDR     0x00F0
#define WOVIPC_NET2_SIZE            0x00EC
#define WOVIPC_NET2_START_ADDR      0x00E8
#define WOVIPC_GRAM2_SIZE           0x00E4
#define WOVIPC_GRAM2_START_ADDR     0x00E0
#define WOVIPC_RESUME_REASON        0x00B4
#define WOVIPC_NET_SIZE             0x00CC
#define WOVIPC_NET_START_ADDR       0x00C8
#define WOVIPC_GRAM_SIZE            0x00C4
#define WOVIPC_GRAM_START_ADDR      0x00C0
#define WOVIPC_TRIGGER_START_ADDR   0x00D0
#define WOVIPC_TRIGGER_END_ADDR     0x00D4
#define WOVIPC_TRIGGER_ACTUAL_START_ADDR 0x00D8
#define WOVIPC_TRIGGER_CAUSED_BY    0x00DC
#define WOVIPC_PDM_HPGAIN           0x0200
#define WOVIPC_PDM_ADCHPD           0x0204
#define WOVIPC_PDM_SOFT_MUTE        0x0208
#define WOVIPC_PDM_SINC_SHIFT       0x020C
#define WOVIPC_PDM_S_CYCLES         0x0210
#define WOVIPC_PDM_DATA_VALID_DELAY 0x0214
#ifdef CHIP_NAME_e60
#define WOVIPC_PDM_CLKOUT_MUX_SEL   0x0218
#endif

static volatile uint32_t *wov_reg;

#define WOV_REG_BASE	0xF2203000
#define WOV_REG_SIZE	0x1000

#define WOV_WR(name, value)	do{ wov_reg[name / 4] = (value); }while(0)
#define WOV_RD(name)		(wov_reg[name / 4])

#define WOVREG_DSP_BRESET           0x0000
#define WOVREG_DSP_DRESET           0x0004
#define WOVREG_BUS_USER             0x0014
#define WOVREG_CPU_INT              0x0020
#define WOVREG_CPU_INT_MASK         0x0024
#define WOVREG_CPU_INT_EN           0x0028
#define WOVREG_CPU_INT_RD           0x0034
#define WOVREG_MICOM_INT            0x0038
#define WOVREG_MICOM_INT_MASK       0x003C
#define WOVREG_MICOM_INT_EN         0x0040
#define WOVREG_MICOM_INT_RD         0x0048
#define WOVREG_DSP_INT              0x004C
#define WOVREG_DSP_INT_MASK         0x0050
#define WOVREG_DSP_INT_EN           0x0054
#define WOVREG_DSP_INT_RD           0x005C
#define WOVREG_SAI_INT_STATE        0x0060
#define WOVREG_NMI_INT              0x0064
#define WOVREG_NMI_INT_MASK         0x0068
#define WOVREG_SAI_INT_MASK         0x006C
#define WOVREG_SAI_INT_CLEAR        0x0070
#define WOVREG_SAI_INT_DEST         0x0074
#define WOVREG_OCDHALTONRESET       0x0080
#define WOVREG_RUNSTALL             0x0084
#define WOVREG_STATVECTORSEL        0x0088
#define WOVREG_XOCDMODE             0x0090
#define WOVREG_PWAITMODE            0x0094
#define WOVREG_PRID                 0x0098
#define WOVREG_PDEBUGDATA           0x00A0
#define WOVREG_PDEBUGENABLE         0x00A4
#define WOVREG_PDEBUGINBPIF         0x00A8
#define WOVREG_PDEBUGINST           0x00AC
#define WOVREG_PDEBUGPC             0x00B0
#define WOVREG_PDEBUGSTATUS         0x00B4
#define WOVREG_OFFSET5              0x00C0
#define WOVREG_OFFSET6              0x00C4
#define WOVREG_OFFSET68             0x00DC
#define WOVREG_OFFSET7              0x00E0
#define WOVREG_DSP_INT_MICOM        0x0100
#define WOVREG_DSP_INT_MASK_MICOM   0x0104
#define WOVREG_DSP_INT_EN_MICOM     0x0108
#define WOVREG_DSP_INT_RD_MICOM     0x0110
#define WOVREG_SAICTRL              0x0200
#define WOVREG_SAIEN                0x0204
#define WOVREG_DSPMODE              0x0208
#define WOVREG_SWRESET              0x020C
#define WOVREG_STR_ADDR             0x0210
#define WOVREG_END_ADDR             0x0214
#define WOVREG_READ_ADDR            0x0218
#define WOVREG_AF_LVL               0x021C
#define WOVREG_INT_LVL              0x0220
#define WOVREG_INT_EN               0x0224
#define WOVREG_DATA_FORMAT          0x0228
#define WOVREG_WPTR_STATUS          0x022C
#define WOVREG_BUF_READ_STATUS      0x0230

#ifdef CHIP_NAME_e60
static struct {
	phys_addr_t addr;
	unsigned int size;
	void *vaddr;
} memory_info;
#endif

bool wov_disabled;
module_param(wov_disabled, bool, 0644);
EXPORT_SYMBOL(wov_disabled);

bool wov_use_dspc = false;
module_param(wov_use_dspc, bool, 0644);
EXPORT_SYMBOL(wov_use_dspc);

bool wov_trigger_by_eft;
EXPORT_SYMBOL(wov_trigger_by_eft);

static bool backup_pdm_input;
module_param(backup_pdm_input, bool, 0644);

static struct fwload_wov_mic_tuning_data mic_tuning_data[2];

int fwload_wov_set_mic_tuning_data(struct fwload_wov_mic_tuning_data *data)
{
	memcpy(mic_tuning_data, data, sizeof(mic_tuning_data));

	return 0;
}

EXPORT_SYMBOL(fwload_wov_set_mic_tuning_data);

enum hw_status {
	hw_status_poweroff,
	hw_status_running,
	hw_status_standby,
};

static const char *hw_status_name(enum hw_status st)
{
	switch (st) {
	case hw_status_poweroff:
		return "poweroff";
	case hw_status_running:
		return "running";
	case hw_status_standby:
		return "standby";

	default:
		return "unknown";
	}
}

#if defined(CHIP_NAME_o20)
static int _switch_hw(enum hw_status prev, enum hw_status to)
{
	// http://clm.lge.com/issue/browse/SICDTV-6875
	static volatile uint32_t *bus_reg;	// bus
	static volatile uint32_t *lgsr_reg;	// ctop_syn_lgsr
	static volatile uint32_t *apll_reg;	// aiopll_aud
	static volatile uint32_t *pdmclk_reg;

	const struct reg_table {
		volatile uint32_t **reg;
		phys_addr_t addr;
		unsigned int size;
	} regs[] = {
		/* *INDENT-OFF* */
		{ &bus_reg,    0xf0005700, 0x100, },
		{ &lgsr_reg,   0xf0007000, 0x100, },
		{ &apll_reg,   0xf0005800, 0x100, },
		{ &pdmclk_reg, 0xf0005000, 0x100, },
		/* *INDENT-ON* */
	};

	int i;
	unsigned long start;
	uint32_t tmp;

	/* register mapping on first function call */
	for (i = 0; i < ARRAY_SIZE(regs); i++) {
		if (!*regs[i].reg)
			*regs[i].reg =
			    (volatile uint32_t *)ioremap(regs[i].addr,
							 regs[i].size);
		if (!*regs[i].reg) {
			error("cannot map reg.. %pap, 0x%x\n", &regs[i].addr,
			      regs[i].size);
			return -EIO;
		}
	}

	if (to == hw_status_standby) {
		/* AIOPLL_AUD */
		apll_reg[0x04 / 4] = 0x04143030;
		apll_reg[0x04 / 4] = 0x04143032;
		start = jiffies;
		while ((apll_reg[0x04 / 4] & 0x1) != 1
		       && jiffies - start < HZ) ;
		if ((apll_reg[0x04 / 4] & 0x1) != 1)
			error("apll[0x04] : %08x\n", apll_reg[0x04 / 4]);

		/* PDM clock */
		tmp = pdmclk_reg[0x30 / 4] & ~0x30;
		pdmclk_reg[0x30 / 4] = tmp | 0x10;

#if 0
		/* LGSR clock */
		lgsr_reg[0x08 / 4] = 1;
		lgsr_reg[0x00 / 4] = 0xc7ff;
#endif

		/* WOV to LGSR path */
		bus_reg[0x30 / 4] = 0x11;
		tmp = lgsr_reg[0x20 / 4] & ~1;
		lgsr_reg[0x20 / 4] = tmp | 1;
	} else if (to == hw_status_running && prev == hw_status_poweroff) {
		/* AIOPLL_AUD */
		apll_reg[0x04 / 4] = 0x04143520;
		apll_reg[0x04 / 4] = 0x04143522;
		start = jiffies;
		while ((apll_reg[0x04 / 4] & 0x1) != 1
		       && jiffies - start < HZ) ;
		if ((apll_reg[0x04 / 4] & 0x1) != 1)
			error("apll[0x04] : %08x\n", apll_reg[0x04 / 4]);

		/* PDM clock */
		tmp = pdmclk_reg[0x30 / 4] & ~0x30;
		pdmclk_reg[0x30 / 4] = tmp;
	} else if (to == hw_status_running && prev == hw_status_standby) {
		/* AIOPLL_AUD */
		apll_reg[0x04 / 4] = 0x04143520;
		apll_reg[0x04 / 4] = 0x04143522;
		start = jiffies;
		while ((apll_reg[0x04 / 4] & 0x1) != 1
		       && jiffies - start < HZ) ;
		if ((apll_reg[0x04 / 4] & 0x1) != 1)
			error("apll[0x04] : %08x\n", apll_reg[0x04 / 4]);

		/* PDM clock */
		tmp = pdmclk_reg[0x30 / 4] & ~0x30;
		pdmclk_reg[0x30 / 4] = tmp;

		/* LGSR clock */
		lgsr_reg[0x08 / 4] = 0x1;	//reg_lgsr__mem_tra_clk_sel -> 330MHz
		lgsr_reg[0x00 / 4] = 0x0;	//reg_lgsr__wov_clk_gate_en -> Enable clock
		lgsr_reg[0x20 / 4] = 0x1;	//reg__wov_sel(WoV MEM I/F) -> WoVSel

		/* WOV to LGSR path */
		bus_reg[0x30 / 4] = 0x11;
	} else if (to == hw_status_running && prev == hw_status_running) {
		/* LGSR clock */
		lgsr_reg[0x08 / 4] = 0x0;	//reg_lgsr__mem_tra_clk_sel -> 660MHz
		lgsr_reg[0x20 / 4] = 0x0;	//reg__wov_sel(WoV MEM I/F) -> SRTRA SEL

		/* WOV to LGSR path */
		bus_reg[0x30 / 4] = 0x0;
	}

	return 0;
}
#elif defined(CHIP_NAME_e60)
static int _switch_hw(enum hw_status prev, enum hw_status to)
{
	if (to == hw_status_standby) {
		CTOP_CTRL_E60Ax_RdFL(CRG_SUB_WOV, crg_wov04);
		CTOP_CTRL_E60Ax_Wr01(CRG_SUB_WOV, crg_wov04,
				     reg_wov__wov_dspclk_sel, 1);
		CTOP_CTRL_E60Ax_WrFL(CRG_SUB_WOV, crg_wov04);

		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_WOV, syn_wov41);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov41,
				     reg_wov__awaddr_s1_wov, 0);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov41,
				     reg_wov__araddr_s1_wov, 0);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_WOV, syn_wov41);
	} else if (to == hw_status_running && prev == hw_status_standby) {
		CTOP_CTRL_E60Ax_RdFL(CRG_SUB_WOV, crg_wov04);
		CTOP_CTRL_E60Ax_Wr01(CRG_SUB_WOV, crg_wov04,
				     reg_wov__wov_dspclk_sel, 0);
		CTOP_CTRL_E60Ax_WrFL(CRG_SUB_WOV, crg_wov04);

		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_WOV, syn_wov41);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov41,
				     reg_wov__awaddr_s1_wov, 2);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov41,
				     reg_wov__araddr_s1_wov, 2);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_WOV, syn_wov41);
	}

	return 0;
}
#else
static int _switch_hw(enum hw_status prev, enum hw_status to)
{
	return 0;
}
#endif

static int switch_hw(enum hw_status to)
{
	static enum hw_status prev = hw_status_poweroff;

	noti("switch hardware from %s to %s...\n", hw_status_name(prev),
	     hw_status_name(to));
	_switch_hw(prev, to);
	info("switch hardware from %s to %s, done.\n", hw_status_name(prev),
	     hw_status_name(to));

	prev = to;
	return 0;
}

static int wov_reset(struct mcu *m, int on)
{
	debug("reset %s\n", on ? "on" : "off");

	if (on) {
		if (lx_chip_rev() != LX_CHIP_REV(E60, A0)) {
			WOV_WR(WOVREG_STATVECTORSEL, 1);
		}

		WOV_WR(WOVREG_CPU_INT_EN, 0);
		WOV_WR(WOVREG_DSP_INT_EN, 0);

		WOV_WR(WOVREG_DSP_DRESET, 0);
		WOV_WR(WOVREG_DSP_BRESET, 0);
		WOV_WR(WOVREG_OCDHALTONRESET, 1);

		WOV_WR(WOVREG_PDEBUGENABLE, 1);
		WOV_WR(WOVREG_PRID, 1);

#ifdef CHIP_NAME_e60
		WOV_WR(WOVREG_OFFSET5, memory_info.addr & 0xFFFFFFFF);
		WOV_WR(WOVREG_OFFSET6,
		       (memory_info.addr & 0xFFFFFFFF) + WOV_FW_MAX_SIZE);
		WOV_WR(WOVREG_OFFSET7,
		       (memory_info.addr & 0xFFFFFFFF) + (WOV_FW_MAX_SIZE * 2));
#else
		WOV_WR(WOVREG_OFFSET5, 0);
		WOV_WR(WOVREG_OFFSET6, 0xc2000000);
		WOV_WR(WOVREG_OFFSET68, 0);
#endif
	} else {
		WOV_WR(WOVREG_DSP_DRESET, 1);
		WOV_WR(WOVREG_DSP_BRESET, 1);

		WOV_WR(WOVREG_CPU_INT_EN, 1);
		WOV_WR(WOVREG_DSP_INT_EN, 1);
	}

	return 0;
}

static int wov_halt(struct mcu *m, int on)
{
	if (!on)
		WOV_WR(WOVREG_PDEBUGENABLE, 1);
	WOV_WR(WOVREG_RUNSTALL, on ? 1 : 0);

	return 0;
}

static int wov_jtag(struct mcu *m, int port)
{
#if defined(CHIP_NAME_o20)
	CTOP_CTRL_O20Ax_RdFL(CTOP_ATG, jtag_mux);

	switch (port) {
	default:
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, jtag_mux, reg_jtag0_sel, 0);
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, jtag_mux, reg_jtag1_sel, 0);
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, jtag_mux, reg_jtag2_sel, 0);
		break;
	case 0:
		CTOP_CTRL_O20Ax_RdFL(CTOP_ND0, enable01);
		CTOP_CTRL_O20Ax_Wr01(CTOP_ND0, enable01, reg_jtag0_disable, 0);
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, jtag_mux, reg_jtag0_sel, 9);
		CTOP_CTRL_O20Ax_WrFL(CTOP_ND0, enable01);

		CTOP_CTRL_O20Ax_RdFL(CTOP_WOV, jtag_mux);
		CTOP_CTRL_O20Ax_Wr02(CTOP_WOV, jtag_mux, reg_jtag0_sel, 1,
				     reg_jtag0_lock, 0);
		CTOP_CTRL_O20Ax_WrFL(CTOP_WOV, jtag_mux);
		break;
	case 1:
		CTOP_CTRL_O20Ax_RdFL(CTOP_FMS, iosel);
		CTOP_CTRL_O20Ax_Wr01(CTOP_FMS, iosel, reg_jtag1_disable, 0);
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, jtag_mux, reg_jtag1_sel, 9);
		CTOP_CTRL_O20Ax_WrFL(CTOP_FMS, iosel);

		CTOP_CTRL_O20Ax_RdFL(CTOP_WOV, jtag_mux);
		CTOP_CTRL_O20Ax_Wr02(CTOP_WOV, jtag_mux, reg_jtag1_sel, 1,
				     reg_jtag1_lock, 0);
		CTOP_CTRL_O20Ax_WrFL(CTOP_WOV, jtag_mux);
		break;
	}

	CTOP_CTRL_O20Ax_WrFL(CTOP_ATG, jtag_mux);
#elif defined(CHIP_NAME_e60)
	switch (port) {
	default:
		break;
	case 2:
		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_EDID, syn_edid008);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_EDID, syn_edid008,
				     reg_pad_hdmi_2_sda_mux_sel, 2);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_EDID, syn_edid008,
				     reg_pad_hdmi_2_scl_mux_sel, 2);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_EDID, syn_edid008,
				     reg_pad_hdmi_1_sda_mux_sel, 2);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_EDID, syn_edid008,
				     reg_pad_hdmi_1_scl_mux_sel, 2);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_EDID, syn_edid008);

		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_SRE, syn_sre_08);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_08,
				     main_debug_jtag_sel, 1);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_SRE, syn_sre_08);

		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_WOV, syn_wov45);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov45,
				     micom_debug_jtag_sel, 1);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_WOV, syn_wov45);

		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_WOV, syn_wov46);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov46,
				     reg_wov__micom_jtag0_sel, 1);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov46,
				     reg_wov__micom_jtag1_sel, 0xF);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_WOV, syn_wov46);
		break;
	case 3:
		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_WOV, syn_wov36);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov36,
				     reg_pad_micom_spi_do_mux_sel, 2);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov36,
				     reg_pad_micom_spi_di_mux_sel, 2);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov36,
				     reg_pad_micom_spi_cs_mux_sel, 2);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov36,
				     reg_pad_micom_spi_clk_mux_sel, 2);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_WOV, syn_wov36);

		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_WOV, syn_wov45);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov45,
				     micom_debug_jtag_sel, 0);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_WOV, syn_wov45);

		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_WOV, syn_wov46);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov46,
				     reg_wov__micom_jtag0_sel, 0xF);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov46,
				     reg_wov__micom_jtag1_sel, 1);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_WOV, syn_wov46);
		break;
	case 4:
		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_WOV, syn_wov32);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov32,
				     reg_pad_dacsck_mux_sel, 0);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov32,
				     reg_pad_daclrck_mux_sel, 0);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov32,
				     reg_pad_daclrch_mux_sel, 0);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov32,
				     reg_pad_audclk_out_mux_sel, 0);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_WOV, syn_wov32);

		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_WOV, syn_wov46);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov46,
				     reg_wov__micom_jtag0_sel, 0xF);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov46,
				     reg_wov__micom_jtag1_sel, 1);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_WOV, syn_wov46);
		break;
	}
#else
	printk(KERN_NOTICE "%s() not implemented for this chip.\n", __func__);
#endif
	return 0;
}

struct wov_image {
	const char *name;
	unsigned int load_addr;
	int max_size;

#define INVALID_OFFSET		    (-1)
	struct {
		int start_addr;
		int loaded_size;
	} reg_offsets;

#define IMAGE_FLAG_TRIGGER		(1<<0)
#define IMAGE_FLAG_INPUT		(1<<1)
#define IMAGE_FLAG_OPTIONAL		(1<<2)
#define IMAGE_FLAG_LGAI_ONLY	(1<<3)
#define IMAGE_FLAG_DSPC_ONLY	(1<<4)
	unsigned int cap_flags;

	void *load_vaddr;
};

#ifdef CHIP_NAME_e60
static struct wov_image wov_images[] = {
	/* *INDENT-OFF* */
	{ "iram0",  0xf21a0000,             0x010000,       { INVALID_OFFSET,         INVALID_OFFSET    }, },
	{ "iram1",  0xf21b0000,             0x008000,       { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_OPTIONAL, },
	{ "dram0",  0xf21c0000,             0x004000,       { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_OPTIONAL, },
	{ "dram1",  0xf21c4000,             0x004000,       { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_OPTIONAL, },
	{ "sram",   0xF1013800,             0x008000,       { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_OPTIONAL, },
	{ "net6",   WOV_FW_RAM (0x00E94800),0x080000,       { WOVIPC_NET6_START_ADDR, WOVIPC_NET6_SIZE  }, IMAGE_FLAG_OPTIONAL, },
	{ "gram6",  WOV_FW_RAM (0x00E93400),0x001400,       { WOVIPC_GRAM6_START_ADDR,WOVIPC_GRAM6_SIZE }, IMAGE_FLAG_OPTIONAL, },
	{ "net5",   WOV_FW_RAM (0x00D73400),0x120000,       { WOVIPC_NET5_START_ADDR, WOVIPC_NET5_SIZE  }, IMAGE_FLAG_OPTIONAL, },
	{ "gram5",  WOV_FW_RAM (0x00D73000),0x000400,       { WOVIPC_GRAM5_START_ADDR,WOVIPC_GRAM5_SIZE }, IMAGE_FLAG_OPTIONAL, },
	{ "net4",   WOV_FW_RAM (0x00CF3000),0x080000,       { WOVIPC_NET4_START_ADDR, WOVIPC_NET4_SIZE  }, IMAGE_FLAG_OPTIONAL, },
	{ "gram4",  WOV_FW_RAM (0x00CF1C00),0x001400,       { WOVIPC_GRAM4_START_ADDR,WOVIPC_GRAM4_SIZE }, IMAGE_FLAG_OPTIONAL, },
	{ "net3",   WOV_FW_RAM (0x00BD1C00),0x120000,       { WOVIPC_NET3_START_ADDR, WOVIPC_NET3_SIZE  }, IMAGE_FLAG_OPTIONAL, },
	{ "gram3",  WOV_FW_RAM (0x00BD1800),0x000400,       { WOVIPC_GRAM3_START_ADDR,WOVIPC_GRAM3_SIZE }, IMAGE_FLAG_OPTIONAL, },
	{ "net2",   WOV_FW_RAM (0x00B51800),0x080000,       { WOVIPC_NET2_START_ADDR, WOVIPC_NET2_SIZE  }, IMAGE_FLAG_OPTIONAL, },
	{ "gram2",  WOV_FW_RAM (0x00B50400),0x001400,       { WOVIPC_GRAM2_START_ADDR,WOVIPC_GRAM2_SIZE }, IMAGE_FLAG_OPTIONAL, },
	{ "net",    WOV_FW_RAM (0x00A30400),0x120000,       { WOVIPC_NET_START_ADDR,  WOVIPC_NET_SIZE   }, },
	{ "gram",   WOV_FW_RAM (0x00A30000),0x000400,       { WOVIPC_GRAM_START_ADDR, WOVIPC_GRAM_SIZE  }, },
	{ "trigger",WOV_FW_RAM (0x00A00000),0x018000,       { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_TRIGGER, },
	{ "ddr",    WOV_FW_RAM (0x00000000),WOV_FW_MAX_SIZE,{ INVALID_OFFSET,         INVALID_OFFSET    }, },
	{ "input",  0xf2000000,             0x008000,       { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_INPUT, },
	/* *INDENT-ON* */
};

static struct wov_image wov_images_a0[] = {
	/* *INDENT-OFF* */
	{ "iram0",  WOV_FW_ROM (0x00000000),WOV_FW_MAX_SIZE,{ INVALID_OFFSET,         INVALID_OFFSET    }, },
	{ "iram1",  WOV_FW_ROM (0x00000000),0x000000,       { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_OPTIONAL, },
	{ "dram0",  WOV_FW_ROM (0x00000000),0x000000,       { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_OPTIONAL, },
	{ "dram1",  WOV_FW_ROM (0x00000000),0x000000,       { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_OPTIONAL, },
	{ "sram",   0xf2000000,             0x012000,       { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_OPTIONAL, },
	{ "net6",   WOV_FW_RAM (0x00E94800),0x080000,       { WOVIPC_NET6_START_ADDR, WOVIPC_NET6_SIZE  }, IMAGE_FLAG_OPTIONAL, },
	{ "gram6",  WOV_FW_RAM (0x00E93400),0x001400,       { WOVIPC_GRAM6_START_ADDR,WOVIPC_GRAM6_SIZE }, IMAGE_FLAG_OPTIONAL, },
	{ "net5",   WOV_FW_RAM (0x00D73400),0x120000,       { WOVIPC_NET5_START_ADDR, WOVIPC_NET5_SIZE  }, IMAGE_FLAG_OPTIONAL, },
	{ "gram5",  WOV_FW_RAM (0x00D73000),0x000400,       { WOVIPC_GRAM5_START_ADDR,WOVIPC_GRAM5_SIZE }, IMAGE_FLAG_OPTIONAL, },
	{ "net4",   WOV_FW_RAM (0x00CF3000),0x080000,       { WOVIPC_NET4_START_ADDR, WOVIPC_NET4_SIZE  }, IMAGE_FLAG_OPTIONAL, },
	{ "gram4",  WOV_FW_RAM (0x00CF1C00),0x001400,       { WOVIPC_GRAM4_START_ADDR,WOVIPC_GRAM4_SIZE }, IMAGE_FLAG_OPTIONAL, },
	{ "net3",   WOV_FW_RAM (0x00BD1C00),0x120000,       { WOVIPC_NET3_START_ADDR, WOVIPC_NET3_SIZE  }, IMAGE_FLAG_OPTIONAL, },
	{ "gram3",  WOV_FW_RAM (0x00BD1800),0x000400,       { WOVIPC_GRAM3_START_ADDR,WOVIPC_GRAM3_SIZE }, IMAGE_FLAG_OPTIONAL, },
	{ "net2",   WOV_FW_RAM (0x00B51800),0x080000,       { WOVIPC_NET2_START_ADDR, WOVIPC_NET2_SIZE  }, IMAGE_FLAG_OPTIONAL, },
	{ "gram2",  WOV_FW_RAM (0x00B50400),0x001400,       { WOVIPC_GRAM2_START_ADDR,WOVIPC_GRAM2_SIZE }, IMAGE_FLAG_OPTIONAL, },
	{ "net",    WOV_FW_RAM (0x00A30400),0x120000,       { WOVIPC_NET_START_ADDR,  WOVIPC_NET_SIZE   }, },
	{ "gram",   WOV_FW_RAM (0x00A30000),0x000400,       { WOVIPC_GRAM_START_ADDR, WOVIPC_GRAM_SIZE  }, },
	{ "trigger",WOV_FW_RAM (0x00A00000),0x018000,       { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_TRIGGER, },
	{ "ddr",    WOV_FW_RAM (0x00000000),WOV_FW_MAX_SIZE,{ INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_OPTIONAL, },
	{ "input",  0xf2000000,             0x008000,       { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_INPUT, },
	/* *INDENT-ON* */
};
#else
static struct wov_image wov_images[] = {
	/* *INDENT-OFF* */
	{ "iram0",      0xf21a0000, 0x020000, { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_LGAI_ONLY, },
	{ "iram1",      0xf21c0000, 0x010000, { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_LGAI_ONLY, },
	{ "dram0",      0xf21d0000, 0x020000, { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_LGAI_ONLY, },
	{ "dram1",      0xf21f0000, 0x010000, { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_LGAI_ONLY, },
	{ "sram",       0xf2000000, 0x1a0000, { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_LGAI_ONLY, },
	{ "net2",       0xf215a000, 0x046000, { WOVIPC_NET2_START_ADDR, WOVIPC_NET2_SIZE  }, IMAGE_FLAG_OPTIONAL, },
	{ "gram2",      0xf2158c00, 0x001400, { WOVIPC_GRAM2_START_ADDR,WOVIPC_GRAM2_SIZE }, IMAGE_FLAG_OPTIONAL, },
	{ "net",        0xf203fc00, 0x119000, { WOVIPC_NET_START_ADDR,  WOVIPC_NET_SIZE   }, },
	{ "gram",       0xf203f800, 0x000400, { WOVIPC_GRAM_START_ADDR, WOVIPC_GRAM_SIZE  }, },
	{ "trigger",    0xf2027800, 0x018000, { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_TRIGGER, },
	{ "input",      0xf201f800, 0x008000, { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_INPUT, },
	{ "dspc_iram0", 0xf21a0000, 0x020000, { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_OPTIONAL|IMAGE_FLAG_DSPC_ONLY, },
	{ "dspc_iram1", 0xf21c0000, 0x010000, { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_OPTIONAL|IMAGE_FLAG_DSPC_ONLY, },
	{ "dspc_dram0", 0xf21d0000, 0x020000, { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_OPTIONAL|IMAGE_FLAG_DSPC_ONLY, },
	{ "dspc_dram1", 0xf21f0000, 0x010000, { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_OPTIONAL|IMAGE_FLAG_DSPC_ONLY, },
	{ "dspc_sram",  0xf2000000, 0x1a0000, { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_OPTIONAL|IMAGE_FLAG_DSPC_ONLY, },
	/* *INDENT-ON* */
};

static struct wov_image wov_images_a0[] = {
	/* *INDENT-OFF* */
	{ "iram0",  0xf21a0000, 0x020000, { INVALID_OFFSET,         INVALID_OFFSET    }, },
	{ "iram1",  0xf21c0000, 0x010000, { INVALID_OFFSET,         INVALID_OFFSET    }, },
	{ "dram0",  0xf21d0000, 0x020000, { INVALID_OFFSET,         INVALID_OFFSET    }, },
	{ "dram1",  0xf21f0000, 0x010000, { INVALID_OFFSET,         INVALID_OFFSET    }, },
	{ "sram",   0xf2000000, 0x1a0000, { INVALID_OFFSET,         INVALID_OFFSET    }, },
	{ "net2",   0xf2189400, 0x006c00, { WOVIPC_NET2_START_ADDR, WOVIPC_NET2_SIZE  }, IMAGE_FLAG_OPTIONAL, },
	{ "gram2",  0xf2189000, 0x000400, { WOVIPC_GRAM2_START_ADDR,WOVIPC_GRAM2_SIZE }, IMAGE_FLAG_OPTIONAL, },
	{ "net",    0xf2070000, 0x119000, { WOVIPC_NET_START_ADDR,  WOVIPC_NET_SIZE   }, },
	{ "gram",   0xf206fc00, 0x000400, { WOVIPC_GRAM_START_ADDR, WOVIPC_GRAM_SIZE  }, },
	{ "trigger",0xf2057c00, 0x018000, { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_TRIGGER, },
	{ "input",  0xf203fc00, 0x018000, { INVALID_OFFSET,         INVALID_OFFSET    }, IMAGE_FLAG_INPUT, },
	/* *INDENT-ON* */
};
#endif

static int wov_prepare_run(struct mcu *m)
{
	int i;

	if (wov_disabled)
		return -EPERM;

	for (i = 0; i < ARRAY_SIZE(wov_images); i++) {
		struct image *img;

		if (wov_images[i].cap_flags &
			~(wov_use_dspc ? IMAGE_FLAG_DSPC_ONLY : IMAGE_FLAG_LGAI_ONLY))
			continue;

		img = fwload_search_image(m, wov_images[i].name);
		if (!img) {
			error("%s image missing for %s\n", wov_images[i].name,
			      m->name);
			return -EINVAL;
		}
		if (img->backup_size > wov_images[i].max_size) {
			error
			    ("%s image of %s, size exceeds max size. %d > %d\n",
			     wov_images[i].name, m->name, img->backup_size,
			     wov_images[i].max_size);
			return -EINVAL;
		}
	}

	return 0;
}

static int wov_copy_to_ddr(struct mcu *m, struct image *_img)
{
	int i;

	if (_img)
		return -EINVAL;

	for (i = 0; i < ARRAY_SIZE(wov_images); i++) {
		struct wov_image *wov_img = wov_images + i;
		struct image *img;

		if (wov_img->cap_flags & (IMAGE_FLAG_TRIGGER|IMAGE_FLAG_INPUT))
			continue;

		if (wov_img->cap_flags &
			(wov_use_dspc ? IMAGE_FLAG_LGAI_ONLY : IMAGE_FLAG_DSPC_ONLY))
			continue;

		if (wov_img->reg_offsets.start_addr != INVALID_OFFSET) {
			WOV_IPC_WR(wov_img->reg_offsets.start_addr,
				   convert_to_mcu_addr(wov_img->load_addr));
		}

		img = fwload_search_image(m, wov_img->name);
		if (!img && wov_img->cap_flags & IMAGE_FLAG_OPTIONAL) {
			if (wov_img->reg_offsets.loaded_size != INVALID_OFFSET) {
				WOV_IPC_WR(wov_img->reg_offsets.loaded_size, 0);
			}

			continue;
		} else if (!img || img->backup_size > wov_img->max_size) {
			return -EINVAL;
		}

		memcpy_toio(wov_img->load_vaddr, img->backup, img->backup_size);

		if (wov_img->reg_offsets.loaded_size != INVALID_OFFSET) {
			WOV_IPC_WR(wov_img->reg_offsets.loaded_size,
				   img->backup_size);
		}
	}

	return 0;
}

static int map_regs(void)
{
	if (wov_ipc)
		return 0;

	wov_ipc = (volatile uint32_t *)ioremap(WOV_IPC_BASE, WOV_IPC_SIZE);
	wov_reg = (volatile uint32_t *)ioremap(WOV_REG_BASE, WOV_REG_SIZE);

	if (!wov_reg || !wov_ipc) {
		error("cannot map wov register.\n");
		if (wov_ipc) {
			iounmap(wov_ipc);
			wov_ipc = NULL;
		}
		if (wov_reg) {
			iounmap(wov_reg);
			wov_reg = NULL;
		}
		return -EIO;
	}

	return 0;
}

static int wov_init(struct mcu *m)
{
	int i;
	int ret;

	ret = map_regs();
	if (ret < 0)
		return ret;

	ret = switch_hw(hw_status_running);
	if (ret < 0) {
		error("cannot init hw. %d\n", ret);
		return ret;
	}

	for (i = 0; i < ARRAY_SIZE(wov_images); i++) {
		struct wov_image *wi = wov_images + i;

#ifdef CHIP_NAME_e60
		if (wi->load_addr < 0xf0000000) {
			wi->load_vaddr = memory_info.vaddr + wi->load_addr;
		} else
#endif
		{
			wi->load_vaddr = ioremap(wi->load_addr, wi->max_size);
			if (!wi->load_addr) {
				error("cannot map %s.\n", wi->name);
				return -ENOMEM;
			}
		}
	}

	return 0;
}

static int wov_suspend(struct device *dev)
{
	info("suspend... reset wov...\n");

#ifdef CHIP_NAME_e60
	if (lx_chip_rev() < LX_CHIP_REV(E60, B0)) {
		CTOP_CTRL_E60Ax_RdFL(CRG_SUB_WOV, crg_wov04);
		CTOP_CTRL_E60Ax_Wr01(CRG_SUB_WOV, crg_wov04,
				     reg_wov__pdm_clk_sel, 0);
		CTOP_CTRL_E60Ax_WrFL(CRG_SUB_WOV, crg_wov04);

		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_WOV, syn_wov17);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov17,
				     reg_wov__sel0_aclk_div, 0);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov17,
				     reg_wov__sel0_aclk_src, 0);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_WOV, syn_wov17);
	}
#endif

	switch_hw(hw_status_standby);

	WOV_IPC_WR(WOVIPC_PDM_HPGAIN,
		   ((mic_tuning_data[0].highpass_filter_coeff & 0xFFFF) << 16) |
		   (mic_tuning_data[1].highpass_filter_coeff & 0xFFFF));
	WOV_IPC_WR(WOVIPC_PDM_ADCHPD,
		   ((mic_tuning_data[0].highpass_filter_on_off & 0xFFFF) << 16)
		   | (mic_tuning_data[1].highpass_filter_on_off & 0xFFFF));
	WOV_IPC_WR(WOVIPC_PDM_SOFT_MUTE,
		   ((mic_tuning_data[0].gain_soft_mute & 0xFFFF) << 16) |
		   (mic_tuning_data[1].gain_soft_mute & 0xFFFF));
	WOV_IPC_WR(WOVIPC_PDM_SINC_SHIFT,
		   ((mic_tuning_data[0].gain_sinc_shift & 0xFFFF) << 16) |
		   (mic_tuning_data[1].gain_sinc_shift & 0xFFFF));
	WOV_IPC_WR(WOVIPC_PDM_S_CYCLES,
		   ((mic_tuning_data[0].s_cycles & 0xFFFF) << 16) |
		   (mic_tuning_data[1].s_cycles & 0xFFFF));
	WOV_IPC_WR(WOVIPC_PDM_DATA_VALID_DELAY,
		   ((mic_tuning_data[0].pdm_data_valid_delay & 0xFFFF) << 16) |
		   (mic_tuning_data[1].pdm_data_valid_delay & 0xFFFF));

#ifdef CHIP_NAME_e60
	WOV_IPC_WR(WOVIPC_PDM_CLKOUT_MUX_SEL, 0);
#endif

	fwload_reset("wov");

	return 0;
}

static int wov_backup_trigger(struct mcu *mcu)
{
	struct wov_image *wtrig, *winput;
	int i;
	uint32_t mem_start, mem_size;
	unsigned int trig_head, trig_tail;

	wtrig = NULL;
	winput = NULL;
	for (i = 0; i < ARRAY_SIZE(wov_images); i++) {
		if (wov_images[i].cap_flags & IMAGE_FLAG_TRIGGER) {
			wtrig = &wov_images[i];
			continue;
		}
		if (wov_images[i].cap_flags & IMAGE_FLAG_INPUT) {
			winput = &wov_images[i];
			continue;
		}
	}

	if (!wtrig || !winput) {
		error("Oops?\n");
		return -1;
	}

	mem_start = convert_to_mcu_addr(wtrig->load_addr);
	mem_start &= 0x0fffffff;
	mem_size = wtrig->max_size;

	trig_tail = WOV_IPC_RD(WOVIPC_TRIGGER_ACTUAL_START_ADDR) & 0x0fffffff;
	trig_head = WOV_IPC_RD(WOVIPC_TRIGGER_END_ADDR) & 0x0fffffff;

	if (trig_tail < mem_start ||
	    trig_head < mem_start ||
	    mem_start + mem_size <= trig_tail ||
	    mem_start + mem_size <= trig_head) {
		error("wrong trigger head, tail. 0x%08x, 0x%08x\n", trig_head,
		      trig_tail);
		return -1;
	}

	info("trigger head, tail 0x%08x, 0x%08x\n", trig_head, trig_tail);
	if (trig_head >= trig_tail) {
		fwload_backup_image(mcu, "trig0",
				    wtrig->load_vaddr + (trig_tail - mem_start),
				    trig_head - trig_tail);
		fwload_backup_image(mcu, "trig1", NULL, 0);
	} else {
		fwload_backup_image(mcu, "trig0",
				    wtrig->load_vaddr + (trig_tail - mem_start),
				    mem_start + mem_size - trig_tail);
		fwload_backup_image(mcu, "trig1",
				    wtrig->load_vaddr, trig_head - mem_start);
	}

	if (backup_pdm_input)
		fwload_backup_image(mcu, "input", winput->load_vaddr,
				    winput->max_size);
	else
		fwload_backup_image(mcu, "input", NULL, 0);

	return 0;
}

static int wov_resume(struct device *dev)
{
	struct mcu *mcu = fwload_dev_to_mcu(dev);
	int reason;

	info("resume... backup wov output...\n");

	switch_hw(hw_status_running);
	reason = WOV_IPC_RD(WOVIPC_RESUME_REASON);
	wov_trigger_by_eft =
	    (WOV_IPC_RD(WOVIPC_TRIGGER_CAUSED_BY) == 1) ? TRUE : FALSE;
	if (reason == 1) {	// wov triggered
		reason = wov_backup_trigger(mcu);
	} else {
		info("not wov triggered. %d\n", reason);
		reason = -1;
	}

	if (reason < 0) {
		info("clear images\n");
		fwload_backup_image(mcu, "trig0", NULL, 0);
		fwload_backup_image(mcu, "trig1", NULL, 0);
		fwload_backup_image(mcu, "input", NULL, 0);
	}
	switch_hw(hw_status_running);

	return 0;
}

static struct dev_pm_ops wov_pm = {
	/* suspend to ram */
	.suspend_late = wov_suspend,
	.resume_early = wov_resume,
};

static struct mcu wov_mcu = {
	.name = "wov",
	.init = wov_init,
	.reset = wov_reset,
	.halt = wov_halt,
	.jtag = wov_jtag,
	.pm = &wov_pm,
	.prepare_run = wov_prepare_run,
	.copy_to_ddr = wov_copy_to_ddr,
};

/* rom 은 초기 code relocation 용도로 쓰고 더이상 사용하지 않으므로 다음과 같이
 * ram 의 뒷 부분을 rom 으로 할당한다.
 *
 * |<------------ ram size ------------>|
 * |           <------ rom size ------->|
 * |                                    |
 * |<--------- hma allocation size ---->|
 */
static phys_addr_t aud1_ram_addr;
static phys_addr_t aud1_rom_addr;
static void *aud1_rom_vaddr;

static int aud1_rom_size = 0x0500000;
static int aud1_ram_size = 0x1000000;
module_param(aud1_rom_size, int, 0640);
module_param(aud1_ram_size, int, 0640);

static int aud1_init(struct mcu *m)
{
	int ret;

	ret = map_regs();
	if (ret < 0)
		return ret;

	aud1_ram_addr =
	    hma_alloc_user(m->hma_name, aud1_ram_size, 4096, "dsp1_ram");
	if (!aud1_ram_addr) {
		error("no mem for aud1 ram. %d\n", aud1_ram_size);
		return -ENOMEM;
	}

	aud1_rom_addr = aud1_ram_addr + aud1_ram_size - aud1_rom_size;
	aud1_rom_vaddr = hma_map(aud1_rom_addr, aud1_rom_size);
	if (!aud1_rom_vaddr) {
		error("cannot hma_map() for load addr\n");
		hma_free(m->hma_name, aud1_ram_addr);
		aud1_ram_addr = 0;
		aud1_rom_addr = 0;
		return -ENOMEM;
	}

	return 0;
}

static struct aud1_image {
	const char *name;
	phys_addr_t allocated;
	unsigned int size;
	void *mapped;

#define AUD1_IMAGE_FLAG_MANUAL_LOAD			(1<<0)
	unsigned int cap_flags;
} aud1_images[] = {
	/* *INDENT-OFF* */
	{ "model",   0x00, 0, NULL, AUD1_IMAGE_FLAG_MANUAL_LOAD },
	{ "weight1", 0x00, 0, NULL, AUD1_IMAGE_FLAG_MANUAL_LOAD },
	{ "weight2", 0x00, 0, NULL, AUD1_IMAGE_FLAG_MANUAL_LOAD },
	/* *INDENT-ON* */
};

static int aud1_prepare_run(struct mcu *m)
{
	int i;
	struct image *r;

	r = fwload_search_image(m, "rom");
	if (!r) {
		error("no rom image loaded for %s\n", m->name);
		return -EINVAL;
	}

	if (r->backup_size > aud1_rom_size) {
		error("too big rom image size. %d > %d\n", r->backup_size,
		      aud1_rom_size);
		return -EINVAL;
	}

	r->load_addr = aud1_rom_vaddr;

	for (i = 0; i < ARRAY_SIZE(aud1_images); i++) {
		if (aud1_images[i].cap_flags & AUD1_IMAGE_FLAG_MANUAL_LOAD)
			continue;

		r = fwload_search_image(m, aud1_images[i].name);
		if (!r) {
			error("no image \"%s\" for \"%s\"\n",
			      aud1_images[i].name, m->name);
			return -1;
		}

		r->mcu_priv = &aud1_images[i];
	}

	return 0;
}

static int aud1_copy_image(struct mcu *m, struct aud1_image *im)
{
	struct image *r;

	debug("copy image %s...\n", im->name);
	r = fwload_search_image(m, im->name);
	if (!r) {
		error("no %s image loaded for %s\n", im->name, m->name);
		return -EINVAL;
	}

	if (im->allocated && im->size == r->backup_size)
		debug("use same memory..\n");
	else {
		char user_name[strlen(im->name) + 8];

		if (im->allocated) {
			hma_unmap(im->mapped);
			hma_free(m->hma_name, im->allocated);
		}

		sprintf(user_name, "dsp1_%s", im->name);
		debug("allocate %s, size %d for %s\n", user_name,
		      r->backup_size, m->name);
		im->allocated =
		    hma_alloc_user(m->hma_name, r->backup_size, 0x1000,
				   user_name);
		if (!im->allocated) {
			error("no mem for %s, mcu %s\n", user_name, m->name);
			return -ENOMEM;
		}
		im->mapped = hma_map(im->allocated, r->backup_size);
		if (!im->mapped) {
			error("cannot map for %s, mcu %s\n", user_name,
			      m->name);
			hma_free(m->hma_name, im->allocated);
			im->allocated = 0;
			return -ENOMEM;
		}
		im->size = r->backup_size;
		r->load_paddr = im->allocated;
		r->load_addr = im->mapped;
	}

	memcpy(r->load_addr, r->backup, r->backup_size);
	return 0;
}

static int aud1_copy_to_ddr(struct mcu *m, struct image *r)
{
	int i;

	if (r) {
		debug("copy image %s, %p to %p, size %d\n", r->name, r->backup,
		      r->load_addr, r->backup_size);
		if (r->mcu_priv)
			aud1_copy_image(m, r->mcu_priv);
		else if (r->load_addr)
			memcpy(r->load_addr, r->backup, r->backup_size);
		else {
			error("no load address for %s\n", r->name);
			return -EINVAL;
		}

		return 0;
	}

	r = fwload_search_image(m, "rom");
	if (!r) {
		error("no image rom for \"%s\"\n", m->name);
		return -1;
	}
	memcpy(r->load_addr, r->backup, r->backup_size);

	for (i = 0; i < ARRAY_SIZE(aud1_images); i++) {
		if (aud1_images[i].cap_flags & AUD1_IMAGE_FLAG_MANUAL_LOAD)
			continue;

		r = fwload_search_image(m, aud1_images[i].name);
		if (!r) {
			error("no image \"%s\" for \"%s\"\n",
			      aud1_images[i].name, m->name);
			return -1;
		}

		debug("copy image %s, size %d\n", r->name, r->backup_size);
		aud1_copy_image(m, &aud1_images[i]);
	}

	return 0;
}

lgwovbus_addr_t fwloadwov_wovbus_addr(phys_addr_t address)
{
	return address;
}

EXPORT_SYMBOL(fwloadwov_wovbus_addr);

static int aud1_reset(struct mcu *m, int on)
{
	debug("reset %s\n", on ? "on" : "off");

	if (on) {
		WOV_WR(WOVREG_STATVECTORSEL, 0);

		WOV_WR(WOVREG_CPU_INT_EN, 0);
		WOV_WR(WOVREG_DSP_INT_EN, 0);

		WOV_WR(WOVREG_DSP_DRESET, 0);
		WOV_WR(WOVREG_DSP_BRESET, 0);
		WOV_WR(WOVREG_OCDHALTONRESET, 1);

		WOV_WR(WOVREG_PDEBUGENABLE, 1);
		WOV_WR(WOVREG_PRID, 1);

		WOV_WR(WOVREG_OFFSET5, fwloadwov_wovbus_addr(aud1_rom_addr));
		WOV_WR(WOVREG_OFFSET6, fwloadwov_wovbus_addr(aud1_ram_addr));

#if defined(CHIP_NAME_e60)
		CTOP_CTRL_E60Ax_RdFL(CRG_SUB_WOV, crg_wov04);
		CTOP_CTRL_E60Ax_Wr01(CRG_SUB_WOV, crg_wov04,
				     reg_wov__wov_dspclk_sel, 0);
		CTOP_CTRL_E60Ax_WrFL(CRG_SUB_WOV, crg_wov04);

		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_WOV, syn_wov41);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov41,
				     reg_wov__awaddr_s1_wov, 2);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov41,
				     reg_wov__araddr_s1_wov, 2);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_WOV, syn_wov41);
#endif
	} else {
		WOV_WR(WOVREG_DSP_DRESET, 1);
		WOV_WR(WOVREG_DSP_BRESET, 1);

		WOV_WR(WOVREG_CPU_INT_EN, 1);
		WOV_WR(WOVREG_DSP_INT_EN, 1);
	}

	return 0;
}

static struct mcu aud1_mcu = {
	.name = "aud1",
	.hma_name = "audio_buffer",
	.init = aud1_init,
	.prepare_run = aud1_prepare_run,
	.copy_to_ddr = aud1_copy_to_ddr,
	.reset = aud1_reset,
	.halt = wov_halt,
	.jtag = wov_jtag,
};

int fwload_wov_get_image_info(const char *name,
			      struct fwload_wov_image_info *info)
{
	struct image *img;
	int i;

	img = fwload_search_image(&aud1_mcu, name);
	if (!img) {
		error("no image for \"%s\"\n", aud1_mcu.name);
		return -1;
	}

	for (i = 0; i < ARRAY_SIZE(aud1_images); i++) {
		if (!strcmp(aud1_images[i].name, name)) {
			img->mcu_priv = &aud1_images[i];
			break;
		}
	}

	if (i >= ARRAY_SIZE(aud1_images)) {
		error("no \"%s\"image for \"%s\"\n", name, aud1_mcu.name);
		return -1;
	}

	aud1_copy_image(&aud1_mcu, (struct aud1_image *)img->mcu_priv);

	info->phys_addr = img->load_paddr;
	info->virt_addr = img->load_addr;
	info->size = img->backup_size;

	return 0;
}

EXPORT_SYMBOL(fwload_wov_get_image_info);

int fwload_wov_free_image(const char *name)
{
	struct image *img;
	struct aud1_image *aud1_img;

	img = fwload_search_image(&aud1_mcu, name);
	if (!img) {
		error("no image for \"%s\"\n", aud1_mcu.name);
		return -1;
	}

	aud1_img = (struct aud1_image *)img->mcu_priv;

	if (aud1_img->allocated) {
		hma_unmap(aud1_img->mapped);
		hma_free(aud1_mcu.hma_name, aud1_img->allocated);
		aud1_img->allocated = 0;
	}

	return 0;
}

EXPORT_SYMBOL(fwload_wov_free_image);

#ifdef CHIP_NAME_e60
phys_addr_t _get_aligned_addr(phys_addr_t addr, unsigned int size)
{
	phys_addr_t bus_addr = LGBUS_GetDDRAddr(addr) & 0xFFFFFFFF;
	int over_align_size = (bus_addr + WOV_MEM_SIZE) & 0x0FFFFFFF;

	if (over_align_size < WOV_MEM_SIZE)	// check 256MB align
	{
		int align_size = WOV_MEM_SIZE - over_align_size;

		if ((size - align_size) < WOV_MEM_SIZE) {
			error("need more memory to align %pap(0x%x)",
			      &bus_addr, size);
			return 0;
		}

		info("align %pap + 0x%x\n", &addr, align_size);
		return addr + align_size;
	}

	return addr;
}
#endif

static int fwwov_init(void)
{
	int ret;

#ifdef CHIP_NAME_e60
	if (lx_chip_rev() == LX_CHIP_REV(E60, A0)) {
		memcpy(wov_images, wov_images_a0, sizeof(wov_images));
	}

	if (hma_pool_info("be-frc-m2", &memory_info.addr, &memory_info.size) !=
	    0) {
		error("Fail to get hma pool info \"be-frc-m2\"\n");
		return -ENOMEM;
	}

	if (memory_info.size < WOV_MEM_SIZE) {
		error("Need more memory 0x%08X\n", memory_info.size);
		return -ENOMEM;
	}

	memory_info.addr =
	    _get_aligned_addr(memory_info.addr, memory_info.size);
	if (memory_info.addr == 0) {
		return -ENOMEM;
	}

	memory_info.size = WOV_MEM_SIZE;
	memory_info.vaddr =
	    vmap_phys((memory_info.addr >=
		       0xC0000000) ? memory_info.addr +
		      0x100000000 : memory_info.addr, memory_info.size);
	if (!memory_info.vaddr) {
		error("cannot map %pap(0x%08X).\n", &memory_info.addr,
		      memory_info.size);
		return -ENOMEM;
	}

	info("Use Memory %pap(0x%08X).\n", &memory_info.addr, memory_info.size);

	memory_info.addr = LGBUS_GetDDRAddr(memory_info.addr) & 0xFFFFFFFF;
	info("Convert M2 DDR %pap.\n", &memory_info.addr);
#else
	if (lx_chip_rev() == LX_CHIP_REV(O20, A0)) {
		memcpy(wov_images, wov_images_a0, sizeof(wov_images));
	}
#endif

	ret = fwload_register(&wov_mcu);
	if (ret < 0)
		return ret;

	return fwload_register(&aud1_mcu);
}

MODULE_LICENSE("GPL");
module_init(fwwov_init);
