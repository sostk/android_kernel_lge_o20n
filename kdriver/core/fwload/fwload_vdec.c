
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/io.h>
#include <linux/slab.h>
#include <linux/uaccess.h>

#include "hma_alloc.h"
#include "fwload_drv.h"
#include "base_drv.h"

#if defined(CHIP_NAME_o18)
typedef unsigned int UINT32;
#include "chip/o18/sys/ctop_ctrl_reg_o18.h"
#elif defined(CHIP_NAME_o20)
typedef unsigned int UINT32;
#include "chip/o20/sys/ctop_ctrl_reg_o20.h"
#elif defined(CHIP_NAME_e60)
typedef unsigned int UINT32;
#include "chip/e60/sys/ctop_ctrl_reg_e60.h"
#elif defined(CHIP_NAME_m19)
typedef unsigned int UINT32;
#include "chip/m19/sys/ctop_ctrl_reg_m19.h"
#elif defined(CHIP_NAME_m17)
typedef unsigned int UINT32;
#include "chip/m17/sys/ctop_ctrl_reg_m17.h"
#endif

#define debug(fmt,args...)	do{ if (debug_vdec > 0) printk(KERN_DEBUG"%16s.%d: "fmt,__func__,__LINE__,##args); }while(0)
#define info(fmt,args...)	printk(KERN_INFO"%16s.%d: "fmt,__func__,__LINE__,##args)
#define error(fmt,args...)	printk(KERN_ERR"%16s.%d: "fmt,__func__,__LINE__,##args)

static int debug_vdec = 1;
module_param(debug_vdec, int, 0640);

#if defined(CHIP_NAME_m17)
#define MCU_REG_BASE	0xc9b00700
#define MCU_REG_SIZE	0x200
#elif defined(CHIP_NAME_m19)
#define MCU_REG_BASE	0xc9b00700
#define MCU_REG_SIZE	0x200
#elif defined(CHIP_NAME_o18)
#define MCU_REG_BASE	0xc9800700
#define MCU_REG_SIZE	0x200
#elif defined(CHIP_NAME_o20)
#define MCU_REG_BASE	0xc9b00700
#define MCU_REG_SIZE	0x200
#elif defined(CHIP_NAME_e60)
#define MCU_REG_BASE	0xc9800700
#define MCU_REG_SIZE	0x200
#else
#error unknown chip name
#endif

#define PROC_CTRL	(0x00/4)	// MCU Processor Control
#define PROC_ID		(0x04/4)	// MCU Processor ID
#define PDBG_DATA	(0x08/4)	// MCU Processor Debug Data
#define PDBG_PC		(0x0C/4)	// MCU Processor Debug PC
#define SROM_OFFSET	(0x10/4)	// MCU System ROM OFFSET Address
#define SRAM_OFFSET_0	(0x14/4)	// MCU System RAM OFFSET 0 Address
#define SRAM_OFFSET_1	(0x18/4)	// MCU System RAM OFFSET 1 Address
#define SRAM_OFFSET_2	(0x1C/4)	// MCU System RAM OFFSET 2 Address
#define E_INTR_EN	(0x30/4)	// MCU External Interrupt Enable
#define E_INTR_ST	(0x34/4)	// MCU External Interrupt Status
#define E_INTR_CL	(0x38/4)	// MCU External Interrupt Clear
#define E_TO_I_EV	(0x3C/4)	// MCU External to Internal Interrupt Event
#define I_INTR_EN	(0x40/4)	// MCU Internal Interrupt Enable
#define I_INTR_ST	(0x44/4)	// MCU Internal Interrupt Status
#define I_INTR_CL	(0x48/4)	// MCU Internal Interrupt Clear
#define I_TO_E_EV	(0x4C/4)	// MCU Internal to External Interrupt Event
#define DEC_MCU_VER	(0x70/4)	// MCU Version

static volatile unsigned int *mcu_reg;

#define mcu_write(r,d)		_mcu_write (#r,r,d)
#define reg_read(r)		_reg_read(#r,r)
#define mcu_write_mask(r,d,m)	_mcu_write_mask(#r,r,d,m)
static inline void _mcu_write(const char *name, int addr, unsigned int data)
{
	debug("%14s(0x%03x) <- %08x\n", name, addr * 4, data);
	mcu_reg[addr] = data;
}

static inline unsigned int _reg_read(const char *name, int addr)
{
	unsigned int ret;

	ret = mcu_reg[addr];
	debug("%14s(0x%03x) -> %08x\n", name, addr * 4, ret);

	return ret;
}

static inline void _mcu_write_mask(const char *name, int addr,
				   unsigned int data, unsigned int mask)
{
	unsigned int reg;

	reg = _reg_read(name, addr);
	reg = (reg & ~mask) | data;
	_mcu_write(name, addr, reg);
}

static char cmd_line[256];
static const char *cmd_mem;
static unsigned char bootparam[512];
static char *vdec_bootopts;
module_param(vdec_bootopts, charp, 0640);

static bool vdec_lite_model;
module_param(vdec_lite_model, bool, 0640);

static phys_addr_t vdec_rom_load_addr;
static void *vdec_rom_load_vaddr;

static int vdec_rom_size = 26 * 1024 * 1024 + (512 * 1024);
module_param(vdec_rom_size, int, 0640);

static int vdec_init(struct mcu *_m);
static void vdec_cleanup(struct mcu *_m);
static int vdec_reset(struct mcu *_m, int on);
static int vdec_halt(struct mcu *_m, int on);
static int vdec_uart(struct mcu *_m, int port);
static int vdec_jtag(struct mcu *_m, int port);
static int vdec_suspend(struct mcu *_m);
static int vdec_resume(struct mcu *_m);
static int vdec_freeze(struct mcu *_m);
static int vdec_thaw(struct mcu *_m);
static int vdec_restore(struct mcu *_m);
static int vdec_prepare_run(struct mcu *_m);

static struct mcu mcu = {
	.name = "vdec",
	.hma_name = "vdec",
	.init = vdec_init,
	.cleanup = vdec_cleanup,
	.reset = vdec_reset,
	.halt = vdec_halt,
	.uart = vdec_uart,
	.jtag = vdec_jtag,
	.suspend = vdec_suspend,
	.resume = vdec_resume,
	.freeze = vdec_freeze,
	.thaw = vdec_thaw,
	.restore = vdec_restore,
	.prepare_run = vdec_prepare_run,
};

static int make_bootparam(void)
{
	unsigned int len;
	int a;

	len = strlen(cmd_line) + 1;
	len = (len + 7) & ~7;

#define add_bp(d)	bootparam[a++] = (d)

	a = 0;

	/* BP_TAG_FIRST */
	add_bp(0x0b);
	add_bp(0x7b);
	add_bp(0x00);
	add_bp(0x00);

	/* BP_TAG_COMMAND_LINE */
	add_bp(0x01);
	add_bp(0x10);
	add_bp(len & 0xff);
	add_bp(len >> 8);
	memcpy(bootparam + a, cmd_line, len);
	a += len;

	/* BP_TAG_LAST */
	add_bp(0x0b);
	add_bp(0x7e);
	add_bp(0x00);
	add_bp(0x00);

	return 0;
}

static int vdec_prepare_run(struct mcu *_m)
{
	struct image *r;

	r = fwload_search_image(&mcu, "rom");
	if (!r) {
		error("no rom image loaded\n");
		return -EINVAL;
	}

	if (!vdec_rom_load_addr) {
		vdec_rom_load_addr =
		    hma_alloc_user(mcu.hma_name, vdec_rom_size, 4096,
				   "vdec_rom");
		if (!vdec_rom_size) {
			error("no mem for vdec rom. %d\n", vdec_rom_size);
			return -ENOMEM;
		}

		vdec_rom_load_vaddr =
		    hma_map(vdec_rom_load_addr, vdec_rom_size);
		if (!vdec_rom_load_vaddr) {
			error("cannot hma_map() for load addr\n");
			hma_free(mcu.hma_name, vdec_rom_load_addr);
			vdec_rom_load_addr = 0;
			return -ENOMEM;
		}
	}

	if (r->backup_size > vdec_rom_size) {
		error("too big rom image size. %d > %d\n", r->backup_size,
		      vdec_rom_size);
		return -EINVAL;
	}

	r->load_addr = vdec_rom_load_vaddr;

	return 0;
}

static int vdec_reset(struct mcu *_m, int on)
{
	if (on) {
		mcu_write_mask(PROC_CTRL, 1 << 28, 1 << 28);
	} else {
		unsigned char *bp;
		struct image *rom;

		rom = fwload_search_image(&mcu, "rom");
		if (!rom) {
			error("no rom image loaded\n");
			return -EINVAL;
		}

		if (rom->load_addr) {
			/* check firmware magic */
			if (!memcmp(rom->load_addr + 4, "MCU2", 4)) {
				char chip_name[8];

				memcpy_fromio(chip_name, rom->load_addr + 12,
					      sizeof(chip_name));
				chip_name[sizeof(chip_name) - 1] = 0;

				debug("firmware image for %s\n", chip_name);
				if (strcmp(chip_name, CHIP_NAME)) {
					error("unknown firmware loaded for "
					      CHIP_NAME ". %s\n", chip_name);
					return -EINVAL;
				}
			}

			mcu_write(SROM_OFFSET, (uint32_t) vdec_rom_load_addr);

			/* update command line */
			sprintf(cmd_line,
				"console=ttyAMA0,115200n81 console=ttyIPC root=mtd1 quiet%s %s "
				"vdec.vdec_run_in_lite_model=%d vdec.vo_run_in_lite_model=%d",
				cmd_mem, (vdec_bootopts
					  && vdec_bootopts[0]) ? vdec_bootopts :
				"", vdec_lite_model, vdec_lite_model);
			info("use mcu command line : \"%s\"\n", cmd_line);

			make_bootparam();

			/* make bootparam */
			bp = rom->load_addr + vdec_rom_size - sizeof(bootparam);
			memcpy(bp, bootparam, sizeof(bootparam));
			mcu_reg[0x100 / 4] = 0;
			mcu_reg[0x104 / 4] =
			    0x50000000 + vdec_rom_size - sizeof(bootparam);
			mcu_reg[0x180 / 4] = 0;
		}

		/* disable all vdec IRQ for live vdec MCU reset */
		{
			static unsigned int *irqen;

			/* clear RC0 INTR_I_EN, BST_INTR_EN register */
			// RC0_base + 0x40 = 0;
			// RC0_base + 0x50 = 0;
			if (!irqen) {
				irqen = ioremap(
#if defined(CHIP_NAME_m17)
						       0xc9b01500,
#elif defined(CHIP_NAME_m19)
						       0xc9b01500,
#elif defined(CHIP_NAME_o18)
						       0xc9801500,
#elif defined(CHIP_NAME_o20)
						       0xc9b01500,
#elif defined(CHIP_NAME_e60)
						       0xc9801500,
#else
#error "unknown chip"
#endif
						       0x100);
			}
			if (irqen) {
				irqen[0x40 / 4] = 0;
				irqen[0x50 / 4] = 0;
			} else
				error("cannot remap irq enable register\n");
		}

		mcu_write_mask(PROC_CTRL, 0, 1 << 28);
	}

	return 0;
}

static int vdec_halt(struct mcu *_m, int on)
{
	if (on) {
		mcu_write_mask(PROC_CTRL, 1 << 0, 1 << 0);
	} else {
		/* enable debug */
		mcu_write_mask(PROC_CTRL, 1 << 2, 1 << 2);

		/* release halt */
		mcu_write_mask(PROC_CTRL, 0, 1 << 0);
	}

	return 0;
}

static int vdec_uart(struct mcu *_m, int port)
{
#if defined(CHIP_NAME_o18)
	CTOP_CTRL_O18A0_RdFL(CTOP_SRE, ctr01);
	switch (port) {
	default:
		CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr01, uart0_sel, 1);
		CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr01, rx_sel_vdec0, 0);
		break;
	case 0:
		CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr01, uart0_sel, 7);
		CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr01, rx_sel_vdec0, 0);
		break;
	}
	CTOP_CTRL_O18A0_WrFL(CTOP_SRE, ctr01);

#elif defined(CHIP_NAME_o20)
	CTOP_CTRL_O20Ax_RdFL(CTOP_ATG, uart_mux);
	switch (port) {
	default:
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, uart_mux, reg_uart0_sel, 1);
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, uart_mux, reg_uart1_sel, 0);
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, uart_mux, reg_uart2_sel, 1);
		break;
	case 0:
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, uart_mux, reg_uart0_sel, 5);
		break;
	case 1:
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, uart_mux, reg_uart1_sel, 5);
		break;
	case 2:
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, uart_mux, reg_uart2_sel, 5);
		break;
	}
	CTOP_CTRL_O20Ax_WrFL(CTOP_ATG, uart_mux);
#elif defined(CHIP_NAME_e60)
	CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_SRE, syn_sre_05);
	switch (port) {
	default:
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_05,
				     reg_main_uart_sel0, 1);
		break;
	case 0:
		if ((lx_chip_rev() & 0xff) < 0xb0) {
			CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_05,
					     reg_main_uart_sel0, 11);
		} else {
			CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_05,
					     reg_main_uart_sel3, 11);
		}
		break;
	case 1:
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_05,
				     reg_main_uart_sel1, 11);
		break;
	case 2:
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_05,
				     reg_main_uart_sel2, 11);
		break;
	case 3:
		if ((lx_chip_rev() & 0xff) < 0xb0) {
			CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_05,
					     reg_main_uart_sel3, 11);
			CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_WOV, syn_wov37);
			CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_WOV, syn_wov37,
					     reg_micom_uart_sel0, 3);
			CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_WOV, syn_wov37);
		} else {
			CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_05,
					     reg_main_uart_sel0, 3);
		}
		break;
	}
	CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_SRE, syn_sre_05);
#elif defined(CHIP_NAME_m19)
	CTOP_CTRL_M19Ax_RdFL(CTOP_GBM, ctop_gbm0_r04);
	switch (port) {
	default:
		CTOP_CTRL_M19Ax_Wr01(CTOP_GBM, ctop_gbm0_r04, reg_uart0_sel, 1);
		break;
	case 0:
		CTOP_CTRL_M19Ax_Wr01(CTOP_GBM, ctop_gbm0_r04, reg_uart0_sel, 5);
		break;
	}
	CTOP_CTRL_M19Ax_WrFL(CTOP_GBM, ctop_gbm0_r04);

#elif defined(CHIP_NAME_m17)
	CTOP_CTRL_M17A0_RdFL(FMS, ctop_fms_r04);
	switch (port) {
	default:
		CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r04, uart0_sel, 1);
		CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r04, rx_sel_vdec0, 0);
		break;
	case 0:
		CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r04, uart0_sel, 5);
		CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r04, rx_sel_vdec0, 0);
		break;
	}
	CTOP_CTRL_M17A0_WrFL(FMS, ctop_fms_r04);

#endif

	return 0;
}

static int vdec_jtag(struct mcu *_m, int port)
{
#if defined(CHIP_NAME_o18)
	CTOP_CTRL_O18A0_RdFL(CTOP_ME1, ctr00);
	CTOP_CTRL_O18A0_RdFL(CTOP_SRE, ctr00);

	CTOP_CTRL_O18A0_Wr01(CTOP_ME1, ctr00, jtag0_disable, 0);	// Set Jtag enable

	CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr00, jtag0_sel, 0);	// Set default value
	CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr00, jtag1_sel, 0);	// Set default value
	CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr00, jtag_sel_vdec, 0);	// Set default value

	switch (port) {
	default:
		CTOP_CTRL_O18A0_Wr01(CTOP_ME1, ctr00, jtag0_disable, 1);	// Disable Jtag
		break;
	case 0:
		CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr00, jtag0_sel, 4);
		CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr00, jtag_sel_vdec, 0);
		break;
	case 1:
		CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr00, jtag1_sel, 4);
		CTOP_CTRL_O18A0_Wr01(CTOP_SRE, ctr00, jtag_sel_vdec, 1);
		break;
	case 2:		// Only enable jtag for ARM
		break;
	}

	CTOP_CTRL_O18A0_WrFL(CTOP_ME1, ctr00);
	CTOP_CTRL_O18A0_WrFL(CTOP_SRE, ctr00);
#elif defined(CHIP_NAME_o20)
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
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, jtag_mux, reg_jtag0_sel, 3);
		CTOP_CTRL_O20Ax_WrFL(CTOP_ND0, enable01);
		break;
	case 1:
		CTOP_CTRL_O20Ax_RdFL(CTOP_FMS, iosel);
		CTOP_CTRL_O20Ax_Wr01(CTOP_FMS, iosel, reg_jtag1_disable, 0);
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, jtag_mux, reg_jtag1_sel, 3);
		CTOP_CTRL_O20Ax_WrFL(CTOP_FMS, iosel);
		break;
	case 2:
		CTOP_CTRL_O20Ax_RdFL(CTOP_FME1, iomux_disable01);
		CTOP_CTRL_O20Ax_Wr01(CTOP_FME1, iomux_disable01,
				     reg_jtag2_disable, 0);
		CTOP_CTRL_O20Ax_Wr01(CTOP_ATG, jtag_mux, reg_jtag2_sel, 3);
		CTOP_CTRL_O20Ax_WrFL(CTOP_FME1, iomux_disable01);
		break;
	}

	CTOP_CTRL_O20Ax_WrFL(CTOP_ATG, jtag_mux);
#elif defined(CHIP_NAME_e60)
	CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_SRE, syn_sre_06);

	switch (port) {
	default:
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_06,
				     reg_main_jtag_sel0, 0);
		break;
	case 0:
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_06,
				     reg_main_jtag_sel0, 11);
		break;
	case 1:
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_06,
				     reg_main_jtag_sel1, 11);
		break;
	case 2:
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_SRE, syn_sre_06,
				     reg_main_jtag_sel2, 11);
		break;
	}

	CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_SRE, syn_sre_06);
#elif defined(CHIP_NAME_m19)
	CTOP_CTRL_M19Ax_RdFL(CTOP_FMS, ctop_fms_r06);
	CTOP_CTRL_M19Ax_RdFL(CTOP_GBM, ctop_gbm0_r01);
	CTOP_CTRL_M19Ax_RdFL(CTOP_GBM, ctop_gbm0_r02);

	CTOP_CTRL_M19Ax_Wr01(CTOP_FMS, ctop_fms_r06, reg_jtag0_disable, 0);	// Set Jtag enable

	CTOP_CTRL_M19Ax_Wr01(CTOP_GBM, ctop_gbm0_r01, reg_jtag0_sel, 0);	// Set default value
	CTOP_CTRL_M19Ax_Wr01(CTOP_GBM, ctop_gbm0_r02, reg_jtag1_sel, 0);	// Set default value

	switch (port) {
	default:
		CTOP_CTRL_M19Ax_Wr01(CTOP_FMS, ctop_fms_r06, reg_jtag0_disable, 1);	// Disable Jtag
		break;
	case 0:
		CTOP_CTRL_M19Ax_Wr01(CTOP_GBM, ctop_gbm0_r01, reg_jtag0_sel, 3);
		break;
	case 1:
		CTOP_CTRL_M19Ax_Wr01(CTOP_GBM, ctop_gbm0_r02, reg_jtag1_sel, 3);
		break;
	case 2:		// Only enable jtag for ARM
		break;
	}

	CTOP_CTRL_M19Ax_WrFL(CTOP_FMS, ctop_fms_r06);
	CTOP_CTRL_M19Ax_WrFL(CTOP_GBM, ctop_gbm0_r01);
	CTOP_CTRL_M19Ax_WrFL(CTOP_GBM, ctop_gbm0_r02);
#elif defined(CHIP_NAME_m17)
	CTOP_CTRL_M17A0_RdFL(FME0, ctop_fme0_r16);
	CTOP_CTRL_M17A0_RdFL(FMS, ctop_fms_r05);

	CTOP_CTRL_M17A0_Wr01(FME0, ctop_fme0_r16, jtag0_enable, 0);	// Set Jtag enable

	CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r05, jtag0_sel, 0);	// Set default value
	CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r05, jtag1_sel, 0);	// Set default value
	CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r05, jtag_sel_vdec0, 0);	// Set default value

	switch (port) {
	default:
		CTOP_CTRL_M17A0_Wr01(FME0, ctop_fme0_r16, jtag0_enable, 1);	// Disable Jtag
		break;
	case 0:
		CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r05, jtag0_sel, 3);
		CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r05, jtag_sel_vdec0, 0);
		break;
	case 1:
		CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r05, jtag1_sel, 3);
		CTOP_CTRL_M17A0_Wr01(FMS, ctop_fms_r05, jtag_sel_vdec0, 1);
		break;
	case 2:		// Only enable jtag for ARM
		break;
	}

	CTOP_CTRL_M17A0_WrFL(FME0, ctop_fme0_r16);
	CTOP_CTRL_M17A0_WrFL(FMS, ctop_fms_r05);
#else
#warning "FIXME: not implemented"
#endif

	return 0;
}

/* suspend to ram */
static uint32_t *suspend_backup;
static int vdec_suspend(struct mcu *_m)
{
	printk("mcu_vdec: suspend...\n");

	suspend_backup = kmalloc(6 * sizeof(uint32_t), GFP_ATOMIC);
	if (!suspend_backup) {
		printk(KERN_ERR "mcu_vdec: no memory. failed.\n");
		return -ENOMEM;
	}

	suspend_backup[0] = reg_read(SROM_OFFSET);
	suspend_backup[1] = reg_read(SRAM_OFFSET_0);
	suspend_backup[2] = reg_read(SRAM_OFFSET_1);
	suspend_backup[3] = reg_read(SRAM_OFFSET_2);
	suspend_backup[4] = reg_read(E_INTR_EN);
	suspend_backup[5] = reg_read(I_INTR_EN);

	printk("mcu_vdec: suspend done.\n");

	return 0;
}

static int vdec_resume(struct mcu *_m)
{
	printk("mcu_vdec: resume...\n");

	if (!suspend_backup) {
		printk(KERN_ERR "mcu_vdec: Oops.\n");
		return -1;
	}

	mcu_write(SROM_OFFSET, suspend_backup[0]);
	mcu_write(SRAM_OFFSET_0, suspend_backup[1]);
	mcu_write(SRAM_OFFSET_1, suspend_backup[2]);
	mcu_write(SRAM_OFFSET_2, suspend_backup[3]);
	mcu_write(E_INTR_EN, suspend_backup[4]);
	mcu_write(I_INTR_EN, suspend_backup[5]);
	kfree(suspend_backup);

	printk("mcu_vdec: resume xtensa from 0x%x\n", mcu_reg[0x180 / 4]);

	mcu_write_mask(PROC_CTRL, 1 << 0, 1 << 0);	/* hold halt */
	mcu_write_mask(PROC_CTRL, 1 << 28, 1 << 28);	/* reset */
	mcu_write_mask(PROC_CTRL, 1 << 2, 1 << 2);	/* enable debug */
	mcu_write_mask(PROC_CTRL, 0, 1 << 0);	/* release halt */

	printk("mcu_vdec: resume done.\n");

	return 0;
}

/* hivernation */
static int vdec_freeze(struct mcu *_m)
{
	printk("mcu_vdec: freeze...\n");

	suspend_backup = kmalloc(4 * sizeof(uint32_t), GFP_ATOMIC);
	if (!suspend_backup) {
		printk(KERN_ERR "mcu_vdec: no memory. failed.\n");
		return -1;
	}

	/* backup hardware registers */
	suspend_backup[0] = reg_read(E_INTR_EN);
	suspend_backup[1] = reg_read(SRAM_OFFSET_0);
	suspend_backup[2] = reg_read(SRAM_OFFSET_1);
	suspend_backup[3] = reg_read(SRAM_OFFSET_2);

	return 0;
}

static int vdec_thaw(struct mcu *_m)
{
	printk("mcu_vdec: thaw...\n");

	if (!suspend_backup) {
		printk(KERN_ERR "mcu_vdec: Oops\n");
		return -1;
	}

	kfree(suspend_backup);
	suspend_backup = NULL;

	return 0;
}

static int vdec_restore(struct mcu *_m)
{
	struct image *rom;

	printk("mcu_vdec: restore...\n");

	if (!suspend_backup) {
		printk(KERN_ERR "mcu_vdec: Oops\n");
		return -1;
	}

	/* restore hardware registers */
	mcu_write(E_INTR_EN, suspend_backup[0]);
	mcu_write(SRAM_OFFSET_0, suspend_backup[1]);
	mcu_write(SRAM_OFFSET_1, suspend_backup[2]);
	mcu_write(SRAM_OFFSET_2, suspend_backup[3]);
	kfree(suspend_backup);
	suspend_backup = NULL;

	rom = fwload_search_image(&mcu, "rom");
	if (!rom || !rom->load_addr || !rom->backup || !rom->backup_size) {
		/* clear mcu boot indicator register */
		mcu_reg[0x100 / 4] = 0;
		mcu_reg[0x104 / 4] = 0;

		/* suspend indicator register */
		mcu_reg[0x180 / 4] = 0;

		printk(KERN_ERR "mcu_vdec: no restoring firmware image yet\n");
		return 0;
	}

	/* copy firmware and boot */
	vdec_halt(_m, 1);
	fwload_copy_to_ddr(&mcu, rom);

	vdec_reset(_m, 1);
	vdec_reset(_m, 0);
	vdec_halt(_m, 0);

	return 0;
}

static int low_clock = 0;
module_param(low_clock, int, 0640);

static const char *init_mem(void)
{
	struct area {
		const char *from;
		const char *name;
		int size;
		phys_addr_t start;	/* physical address */
	} areas[] = {
		/* *INDENT-OFF* */
#if defined(CHIP_NAME_m17)
		{ "ddr0", "dpb",},
		{ "ddr0", "vdec",},
#elif defined(CHIP_NAME_m19)
		{ "ddr0", "dpb",},
		{ "ddr0", "vdec",},
#elif defined(CHIP_NAME_o18)
		{ "ddr0", "dpb",},
		{ "ddr0", "vdec",},
#elif defined(CHIP_NAME_o20)
		{ "ddr0", "vpb",},
		{ "ddr0", "vdec",},
#elif defined(CHIP_NAME_e60)
		{ "ddr0", "vpb",},
		{ "ddr0", "vdec",},
#else
#error "no chip defined."
#endif
		/* *INDENT-ON* */
	};
	int i;
	static char cmdline[128];
	phys_addr_t param_base;

	/* allocate memory pool for MCU */
	for (i = 0; i < ARRAY_SIZE(areas); i++) {
		struct area *a = areas + i;

		/* kdriver/platform/.../platform_init.c will allocate and
		 * register such memory pools. we just get the registered pool
		 * information */
		hma_pool_info(a->name, &a->start, &a->size);
		if (!a->start) {
			error("no mem for \"%s\"\n", a->name);
			break;
		}
	}
	if (i != ARRAY_SIZE(areas)) {
		return NULL;
	}

	/* allocate IPC parameters */
	param_base = hma_alloc_user("vdec", 0x1000 + 0xC4000, 4096, "vdec_ipc");
	info("parameter base %pap\n", &param_base);

#if defined(CHIP_NAME_m17)
	mcu_reg[0x108 / 4] = param_base - 0x40000000 + 0x60000000;
	mcu_write(SRAM_OFFSET_0, 0x40000000);	/* 0x60000000 */
	mcu_write(SRAM_OFFSET_1, 0x60000000);	/* 0x80000000 */
	mcu_write(SRAM_OFFSET_2, 0xa0000000);	/* 0xa0000000 */
#elif defined(CHIP_NAME_m19)
	mcu_reg[0x108 / 4] = param_base - 0x40000000 + 0x60000000;
	mcu_write(SRAM_OFFSET_0, 0x40000000);	/* 0x60000000 */
	mcu_write(SRAM_OFFSET_1, 0x60000000);	/* 0x80000000 */
	mcu_write(SRAM_OFFSET_2, 0xa0000000);	/* 0xa0000000 */
#elif defined(CHIP_NAME_o18)
	mcu_reg[0x108 / 4] = param_base - 0x40000000 + 0x60000000;
	mcu_write(SRAM_OFFSET_0, 0x40000000);	/* 0x60000000 */
	mcu_write(SRAM_OFFSET_1, 0x60000000);	/* 0x80000000 */
	mcu_write(SRAM_OFFSET_2, 0xa0000000);	/* 0xa0000000 */
#elif defined(CHIP_NAME_o20)
	mcu_reg[0x108 / 4] = param_base - 0x20000000 + 0x60000000;
	mcu_write(SRAM_OFFSET_0, 0x20000000);	/* 0x60000000 */
	mcu_write(SRAM_OFFSET_1, 0x40000000);	/* 0x80000000 */
	mcu_write(SRAM_OFFSET_2, 0x60000000);	/* 0xa0000000 */
#elif defined(CHIP_NAME_e60)
	mcu_reg[0x108 / 4] = param_base - 0x60000000 + 0xa0000000;
	mcu_write(SRAM_OFFSET_0, 0x20000000);	/* 0x60000000 */
	mcu_write(SRAM_OFFSET_1, 0x40000000);	/* 0x80000000 */
	mcu_write(SRAM_OFFSET_2, 0x60000000);	/* 0xa0000000 */
#else
#error "unknown chip"
#endif

	/* make additional command line */
	sprintf(cmdline,
		" vdec.pool_size=0 vdec.dpb_pool_size=0 vdec.dpb_base=0x%llx",
		(unsigned long long)areas[0].start);

	return cmdline;
}

static int init = 1;
module_param(init, int, 0640);

static int vdec_init(struct mcu *_m)
{
	if (!init) {
		error("no init flag. do not init.\n");
		return -EINVAL;
	}

	/* get register memory */
	mcu_reg = ioremap(MCU_REG_BASE, MCU_REG_SIZE);
	if (!mcu_reg) {
		error("ioremap failed\n");
		return -ENOMEM;
	}
	memset_io((void *)(mcu_reg + 0x100 / 4), 0, MCU_REG_SIZE - 0x100);

	/* initialize memory */
	cmd_mem = init_mem();
	if (!cmd_mem) {
		error("cannot initialize memory\n");
		iounmap(mcu_reg);
		return -ENOMEM;
	}

	mcu.owner = THIS_MODULE;
	mcu.control_register = mcu_reg;
	mcu.control_register_size = MCU_REG_SIZE;

	return 0;
}

static void vdec_cleanup(struct mcu *_m)
{
	/* halt */
	mcu_write_mask(0, 1 << 0, 1 << 0);

	iounmap(mcu_reg);
}

static int fwvdec_init(void)
{
	return fwload_register(&mcu);
}

MODULE_LICENSE("GPL");
module_init(fwvdec_init);
