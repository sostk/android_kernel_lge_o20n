
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/pm.h>
#include <asm/io.h>

#include "fwload.h"
#include "fwload_drv.h"
#include "fwload_wov.h"
#include "hma_alloc.h"

static int debug_level;
module_param(debug_level, int, 0644);

#define debug(fmt,args...)	do{ if (debug_level > 0) printk(KERN_DEBUG"%16s.%d: "fmt,__func__,__LINE__,##args); }while(0)
#define info(fmt,args...)	printk(KERN_INFO"%16s.%d: "fmt,__func__,__LINE__,##args)
#define noti(fmt,args...)	printk(KERN_INFO"%16s.%d: "fmt,__func__,__LINE__,##args)
#define error(fmt,args...)	printk(KERN_ERR"%16s.%d: "fmt,__func__,__LINE__,##args)

static volatile uint32_t *aud_reg;

#if defined(CHIP_NAME_e60)
#define AUD_REG_BASE	0xf2810700
#elif defined(CHIP_NAME_o20)
#define AUD_REG_BASE	0xc9a00700
#else
#error "chip not defined"
#endif

#define AUD_REG_SIZE	0x100

#define AUD_WR(name, value)	do{ aud_reg[name / 4] = (value); }while(0)
#define AUD_RD(name)		(aud_reg[name / 4])

#define AUDREG_INT0_ID          0x000
#define AUDREG_INT0_CLR         0x004
#define AUDREG_INT0_EN          0x008
#define AUDREG_RUNSTALL0        0x018
#define AUDREG_STATVECSEL0      0x020
#define AUDREG_PWAITMODE0       0x028
#define AUDREG_DSP0PRID         0x030
#define AUDREG_SWRESET          0x038
#define AUDREG_MON_SEL          0x03c
#define AUDREG_DIRQ0            0x040
#define AUDREG_DIRQ1            0x044
#define AUDREG_DEBUGEN0         0x048
#define AUDREG_NMIINT0          0x050
#define AUDREG_XOCDMODE0        0x058
#define AUDREG_DEBUGDATA0       0x060
#define AUDREG_DEBUGPC0         0x068
#define AUDREG_DEBUGSTAT0       0x070
#define AUDREG_GSTCC0HREG       0x078
#define AUDREG_GSTCC0LREG       0x07c
#define AUDREG_DSP0OFFSET5      0x094
#define AUDREG_DSP0OFFSET6      0x098
#define AUDREG_DSP0OFFSET7      0x09c
#define AUDREG_DSP0OFFSET8      0x0a0
#define AUDREG_DSP0OFFSET9      0x0a4
#define AUDREG_DSP0OFFSETA      0x0a8
#define AUDREG_GSTCC2HREG       0x0c0
#define AUDREG_GSTCC2LREG       0x0c4
#define AUDREG_GSTCC3HREG       0x0c8
#define AUDREG_GSTCC3LREG       0x0cc
#define AUDREG_DSP0OFFSET61     0x0d8
#define AUDREG_GSTCC1HREG       0x0e0
#define AUDREG_GSTCC1LREG       0x0e4
#define AUDREG_GSTCCENABLE      0x0e8
#define AUDREG_SCT0BYPASSCMDA   0x0ec
#define AUDREG_MAINBYPASSCMDA   0x0f4
#define AUDREG_AXIBUSUSER0      0x0f8

#define SWRESET_DSP0_BRESET             (1U<<12)
#define SWRESET_DSP0_DRESET             (1U<<21)

/* rom 은 초기 code relocation 용도로 쓰고 더이상 사용하지 않으므로 다음과 같이
 * ram 의 뒷 부분을 rom 으로 할당한다.
 *
 * |<------------ ram size ------------>|
 * |           <------ rom size ------->|
 * |                                    |
 * |<--------- hma allocation size ---->|
 */
static phys_addr_t aud0_ram_addr;
static phys_addr_t aud0_rom_addr;
static void *aud0_rom_vaddr;

static int aud0_rom_size = 0x0700000;
static int aud0_ram_size = 0x1090000;
module_param(aud0_rom_size, int, 0640);
module_param(aud0_ram_size, int, 0640);

static int aud_init(struct mcu *m)
{
	aud_reg = ioremap(AUD_REG_BASE, AUD_REG_SIZE);
	if (!aud_reg) {
		error("cannot map register\n");
		return -EIO;
	}

	aud0_ram_addr =
	    hma_alloc_user(m->hma_name, aud0_ram_size, 4096, "dsp0_ram");
	if (!aud0_ram_addr) {
		error("no mem for aud0 ram. %d\n", aud0_ram_size);
		return -ENOMEM;
	}

	aud0_rom_addr = aud0_ram_addr + aud0_ram_size - aud0_rom_size;
	aud0_rom_vaddr = hma_map(aud0_rom_addr, aud0_rom_size);
	if (!aud0_rom_vaddr) {
		error("cannot hma_map() for load addr\n");
		hma_free(m->hma_name, aud0_ram_addr);
		aud0_ram_addr = 0;
		aud0_rom_addr = 0;
		return -ENOMEM;
	}

	return 0;
}

static int aud_prepare_run(struct mcu *m)
{
	struct image *r;

	r = fwload_search_image(m, "rom");
	if (!r) {
		error("no rom image loaded for %s\n", m->name);
		return -EINVAL;
	}

	if (r->backup_size > aud0_rom_size) {
		error("too big rom image size. %d > %d\n", r->backup_size,
		      aud0_rom_size);
		return -EINVAL;
	}

	r->load_addr = aud0_rom_vaddr;

	return 0;
}

static int aud_reset(struct mcu *m, int on)
{
	uint32_t swreset_bits;

	debug("reset %s\n", on ? "on" : "off");
	swreset_bits = SWRESET_DSP0_BRESET | SWRESET_DSP0_DRESET;

	if (on) {
		AUD_WR(AUDREG_STATVECSEL0, 0);

		AUD_WR(AUDREG_SWRESET, AUD_RD(AUDREG_SWRESET) & ~swreset_bits);
		AUD_WR(AUDREG_INT0_EN, 0);
		AUD_WR(AUDREG_DSP0PRID, 0);
		AUD_WR(AUDREG_DSP0OFFSET5,
		       fwloadwov_wovbus_addr(aud0_rom_addr));
		AUD_WR(AUDREG_DSP0OFFSET6,
		       fwloadwov_wovbus_addr(aud0_ram_addr));
		AUD_WR(AUDREG_DIRQ0, 0);
	} else {
		AUD_WR(AUDREG_SWRESET, AUD_RD(AUDREG_SWRESET) | swreset_bits);
		AUD_WR(AUDREG_INT0_EN, 1);
	}

	return 0;
}

static int aud_halt(struct mcu *m, int on)
{
	if (!on)
		AUD_WR(AUDREG_DEBUGEN0, 1);
	AUD_WR(AUDREG_RUNSTALL0, on ? 1 : 0);

	return 0;
}

static struct mcu aud0_mcu = {
	.name = "aud0",
	.hma_name = "audio_buffer",
	.init = aud_init,
	.prepare_run = aud_prepare_run,
	.reset = aud_reset,
	.halt = aud_halt,
};

static int fwaud_init(void)
{
	return fwload_register(&aud0_mcu);
}

MODULE_LICENSE("GPL");
module_init(fwaud_init);
