
#include <linux/mutex.h>
#include <linux/io.h>
#include "log.h"
#include "vdec_base.h"
#include "syntop.h"
#include "top_rc.h"

#define SET(a, b, c) (a >= 0 ? b |= (c << a) : b)
#define UNSET(a, b, c) (a >= 0 ? b &= ~(c << a) : b)
#define UNSET_SELF(a) (a >= 0 ? a &= ~(a) : a)

enum syntop_reg {
	CLOCK_SEL = 0,
	CLOCK_GATE = 1,
	CLOCK_SWRST = 2,

	CLOCK_REG_MAX = 3
};
enum syntop_codec {
	VDEC_HEVC_OR_HEVCP1 = 0,
	VDEC_MSVC_OR_G1 = 1,
	VDEC_MEM_CLK = 2,
	VDEC_MSVC396_OR_EDCLK = 3,

	VDEC_CODEC_MAX = 4
};

/* syntop reg struct */
typedef struct {
	phys_addr_t BaseAddr;
	void *remapped;
	int BitNum[CLOCK_REG_MAX][VDEC_CODEC_MAX]; // [3][4]
} VDEC_CLOCK;
VDEC_CLOCK vdec_syn_clock[NUM_OF_VDEC_BLOCK] =
//========= M16P3 ==========//
#if defined(CHIP_NAME_m19)
		{ { /* vdec0 */
#ifdef __XTENSA__
			0xf0007200,
#else
			0xc9c70200,
#endif
			NULL,
			/* {hevc, g1h264, mem, g1msvc396 } */
			{ { 3, 2, 0, -1 }, { 4, 0, 2, 1 }, { 7, 3, 5, -1 } } },
		  { /* vdec1 */
#ifdef __XTENSA__
			0xf0007600,
#else
			0xc9c71200,
#endif
			NULL,
			/* {hevc, g1h264, mem, ed } */
			{ { -1, -1, 0, -1 }, { 6, 5, 4, 8 }, { 9, 7, 6, 11 } } } };
//=========== O20 ============//
#elif defined(CHIP_NAME_o20)
		{ { /* 1) vdec0 */
#ifdef __XTENSA__
			0xf0007000,
#else
			0xc9c70000,
#endif
			NULL,
			/* bit number */
			/* sel   /{hevc / g1h264 / mem / ed or msvc396} */
			/* gate  /{hevc / g1h264 / mem / ed or msvc396} */
			/* swrst /{hevc / g1h264 / mem / ed or msvc396} */
			{ { -1, 0, 8, -1 }, { 2, 1, 6, 16 }, { 17, 1, 5, -1 } } },
		  { /* 2) vdec1 */
#ifdef __XTENSA__
			0xf0007400,
#else
			0xc9c71000,
#endif
			NULL,
			/* bit number */
			/* sel   /{hevc / g1h264 / mem / ed or msvc396} */
			/* gate  /{hevc / g1h264 / mem / ed or msvc396} */
			/* swrst /{hevc / g1h264 / mem / ed or msvc396} */
			{ { -1, -1, 0, -1 }, { 6, 1, 7, 0 }, { 7, 10, 2, 0 } } } };
//=========== E60 ============//
#elif defined(CHIP_NAME_e60)
		{ { /* 1) vdec0 */
#ifdef __XTENSA__
			0xf0007000,
#else
			0xc9803000,
#endif
			NULL,
			/* bit number */
			/* sel   /{hevc / g1h264 / mem / ed or msvc396} */
			/* gate  /{hevc / g1h264 / mem / ed or msvc396} */
			/* swrst /{hevc / g1h264 / mem / ed or msvc396} */
			{ { -1, 0, 8, -1 }, { -1, 1, 5, 15 }, { -1, 1, 19, -1 } } },
		  { /* 2) vdec1 */
#ifdef __XTENSA__
			0xf0007400,
#else
			0xc9812000,
#endif
			NULL,
			/* bit number */
			/* sel   /{hevc / g1h264 / mem / ed or msvc396} */
			/* gate  /{hevc / g1h264 / mem / ed or msvc396} */
			/* swrst /{hevc / g1h264 / mem / ed or msvc396} */
			{ { -1, -1, 0, -1 }, { 7, 1, 2, 0 }, { 7, 10, 2, 0 } } } };

//=========== O18 ============//
#elif defined(CHIP_NAME_o18)
		{ { /* vdec0 */
#ifdef __XTENSA__
			0xf0007000,
#else
			0xc9ff8400,
#endif
			NULL,
			/* {hevc, g1h264, mem, g1msvc396 } */
			{ { 8, 9, 6, -1 }, { 9, 15, -1, 14 }, { 9, 14, 10, -1 } } },
		  { /* vdec1 */
#ifdef __XTENSA__
			0xf0007400,
#else
			0xc9ff0400,
#endif
			NULL,
			/* {hevc, g1h264, mem, ed } */
			{ { -1, -1, 0, -1 }, { 6, 5, -1, 7 }, { 7, 5, 4, 8 } } } };
#endif

extern int ipc_vdec_syntop_set(unsigned int num, int on, unsigned int offset);

static enum vdec_codec_clock cur_clock[NUM_OF_VDEC_BLOCK] = {
	vdec_prev_clock,
};
/****    bit mask[3][2]    ****/
/* clock sel  [vdec0] [vdec1] */
/* clock gate [vdec0] [vdec1] */
/* clock swrst[vdec0] [vdec1] */
int bitmask[CLOCK_REG_MAX][NUM_OF_VDEC_BLOCK] = { { 0, 0 },
												  { 0, 0 },
												  { 0, 0 } };
logm_define(vdec_syntop, log_level_warning);

VDEC_CLOCK *get_syn_clock(int num)
{
	if (num >= NUM_OF_VDEC_BLOCK) {
		return NULL;
	}
	return (&vdec_syn_clock[num]);
}

static int set_reg_bit(int num, enum syntop_reg reg_num, bool set)
{
#if !defined(CONFIG_VDEC_ON_FPGA)
	unsigned int reg;
	static DEFINE_MUTEX(lock);
	E_OFFSET eOffset;
	VDEC_CLOCK *pstSynClock;

	/* Get Sync clock struct */
	pstSynClock = get_syn_clock(num);
	if (!pstSynClock) {
		return -1;
	}
	mutex_lock(&lock);

	switch (reg_num) {
	case CLOCK_GATE:
		eOffset = E_CLOCK_GATE;
		break;
	case CLOCK_SEL:
		eOffset = E_CLOCK_SEL;
		if (vdec_chip() >= VDEC_CHIP_O20 && num == 1)
			eOffset = E_CLOCK_SEL_VD1;
		break;
	case CLOCK_SWRST:
		eOffset = E_SWRST;
#if defined(CHIP_NAME_m19)
		if (num == 0)
			eOffset = E_SWRST_VD0;
#endif
		break;
	default:
		logm_warning(vdec_syntop, "Invalid reg_num %d\n", reg_num);
		return -1;
	}
	reg = readl(pstSynClock->remapped + eOffset);
	if (!set) {
		UNSET_SELF(bitmask[reg_num][num]);
	}
	reg = bitmask[reg_num][num];
	writel(reg, pstSynClock->remapped + eOffset);
	logm_debug(vdec_syntop, "VDEC%d Set:%d [%12s] addr %p, value: 0x%08x\n",
			   num, (int)set,
			   (reg_num == CLOCK_GATE) ?
					   "CLOCK GATE" :
					   ((reg_num == CLOCK_SEL) ? "CLOCK SEL" : "CLOCK_SWRST"),
			   pstSynClock->remapped + eOffset, bitmask[reg_num][num]);
	mutex_unlock(&lock);
#endif
	return 0;
}

#if !defined(CONFIG_VDEC_ON_FPGA)
static bool get_reg_bit(int num, enum syntop_reg reg_num)
{
	unsigned int reg;
	static DEFINE_MUTEX(lock);
	bool ret = true;
	E_OFFSET eOffset;
	VDEC_CLOCK *pstSynClock;

	/* Get Sync clock struct */
	pstSynClock = get_syn_clock(num);
	if (!pstSynClock) {
		return -1;
	}
	mutex_lock(&lock);
	switch (reg_num) {
	case CLOCK_GATE:
		eOffset = E_CLOCK_GATE;
		break;
	case CLOCK_SEL:
		eOffset = E_CLOCK_SEL;
		if (vdec_chip() >= VDEC_CHIP_O20 && num == 1)
			eOffset = E_CLOCK_SEL_VD1;
		break;
	case CLOCK_SWRST:
		eOffset = E_SWRST;
#if defined(CHIP_NAME_m19)
		if (num == 0)
			eOffset = E_SWRST_VD0;
#endif
		break;
	default:
		logm_warning(vdec_syntop, "Invalid reg_num %d\n", reg_num);
		return -1;
	}
	reg = readl(pstSynClock->remapped + eOffset);
	/* gated -> ret = 0 */
	if (reg & (bitmask[reg_num][num]))
		ret = false;
	mutex_unlock(&lock);
	return ret;
}
#endif

#if !defined(CONFIG_VDEC_ON_FPGA)
static int syntop_clockselect_bx(int num, enum vdec_codec_clock clock)
{
	static DEFINE_MUTEX(lock);
	int ret = 0;
	int bit_num = 0;
	VDEC_CLOCK *pstSynClock;

	/* Get Sync clock struct */
	pstSynClock = get_syn_clock(num);
	if (!pstSynClock) {
		return -1;
	}

	mutex_lock(&lock);
	if (num == 0) { /* vdec0 */
		bit_num = pstSynClock->BitNum[CLOCK_SEL][VDEC_MSVC_OR_G1];
		if (vdec_chip() >= VDEC_CHIP_O20) {
			// if we want to select msvc 400MHz in O20.
			// in addition we should set axi2 clk sel bit to 1 from O20.
			// so setting value is 3.
			UNSET(bit_num, bitmask[CLOCK_SEL][num], 3);
		} else {
			UNSET(bit_num, bitmask[CLOCK_SEL][num], 1);
		}
		bit_num = pstSynClock->BitNum[CLOCK_SEL][VDEC_MEM_CLK];
		UNSET(bit_num, bitmask[CLOCK_SEL][num], 3);
		bit_num = pstSynClock->BitNum[CLOCK_GATE][VDEC_MSVC396_OR_EDCLK];
		UNSET(bit_num, bitmask[CLOCK_GATE][num], 1);
	} else { /* vdec1 */
		bit_num = pstSynClock->BitNum[CLOCK_SEL][VDEC_MEM_CLK];
		UNSET(bit_num, bitmask[CLOCK_SEL][num], 1);
	}

	switch (clock) {
	case vdec_msvc_clock: // 400MHz(O20)
		//MSVC clock selection (0 : 533 MHz, 1 : 400MHz)
		bit_num = pstSynClock->BitNum[CLOCK_SEL][VDEC_MSVC_OR_G1];
		if (vdec_chip() >= VDEC_CHIP_O20) {
			// if we want to select msvc 400MHz in O20.
			// in addition we should set axi2 clk sel bit to 1.
			// so setting value is 3.
			SET(bit_num, bitmask[CLOCK_SEL][num], 3);
		} else {
			SET(bit_num, bitmask[CLOCK_SEL][num], 1);
		}
		bit_num = pstSynClock->BitNum[CLOCK_SEL][VDEC_MEM_CLK];
		SET(bit_num, bitmask[CLOCK_SEL][num], 2);
		break;
	case vdec_hevc_clock: // 480MHz(O20)
		bit_num = pstSynClock->BitNum[CLOCK_SEL][VDEC_MEM_CLK];
		SET(bit_num, bitmask[CLOCK_SEL][num], 1);
		break;
	case vdec_4kh264_clock: // 533MHz(O20)
		if (num == 0) {
			bit_num = pstSynClock->BitNum[CLOCK_GATE][VDEC_MSVC396_OR_EDCLK];
			SET(bit_num, bitmask[CLOCK_GATE][num], 1);
			set_reg_bit(num, CLOCK_GATE, true);
		}
		break;
	default: /* it will never happen */
		ret = -1;
		goto end;
	}
	set_reg_bit(num, CLOCK_SEL, true);
end:
	mutex_unlock(&lock);
	return ret;
}
#endif

int syntop_clockselect(unsigned int num, enum vdec_codec_clock clock)
{
	VDEC_CLOCK *pstSynClock;

	/* Get Sync clock struct */
	pstSynClock = get_syn_clock(num);
	if (!pstSynClock) {
		return -1;
	}
	logm_info(vdec_syntop, "clock select vdec%d, %d\n", num, clock);

	/* to restore clock status in suspend/resume */
	if (clock < vdec_prev_clock)
		cur_clock[num] = clock;
	else if (clock == vdec_prev_clock && cur_clock[num] != vdec_prev_clock)
		clock = cur_clock[num];
	else {
		logm_warning(vdec_syntop, "wrong setting %d \n", clock);
		return -1;
	}
#if defined(CONFIG_VDEC_ON_FPGA)
	return 0;
#else
	/* cannot access vdec0 syn in mcu */
	if (vdec_chip_rev() == VDEC_CHIP_REV(E60, A0) && num == 0)
		return 0;
	else
		return syntop_clockselect_bx(num, clock);
#endif
}
EXPORT_SYMBOL(syntop_clockselect);

int syntop_set_default_clock(unsigned int num, enum vdec_codec_clock clock)
{
	if (num >= NUM_OF_VDEC_BLOCK) {
		logm_warning(vdec_syntop, "unknown hardware number %d\n", num);
		return -1;
	}

	cur_clock[num] = clock;
	return 0;
}
EXPORT_SYMBOL(syntop_set_default_clock);

unsigned int syntop_get_clock_mhz(unsigned int num)
{
	if (num >= NUM_OF_VDEC_BLOCK) {
		logm_warning(vdec_syntop, "unknown hardware number %d\n", num);
		return 1;
	}

	switch (cur_clock[num]) {
	case vdec_msvc_clock:
		if (vdec_chip() >= VDEC_CHIP_O20) {
			return 400;
		} else {
			return 396;
		}
	case vdec_hevc_clock:
		return 480;
	case vdec_4kh264_clock:
		if (vdec_chip() >= VDEC_CHIP_O20) {
			return 533;
		} else {
			return 528;
		}
	case vdec_bo_clock:
		if (vdec_chip() == VDEC_CHIP_O20) {
			return 533;
		} else {
			return 662;
		}
	default:
		logm_warning(vdec_syntop, "cur clock is wrong %d\n", cur_clock[num]);
		return 1;
	}
}
EXPORT_SYMBOL(syntop_get_clock_mhz);

#if !defined(CONFIG_VDEC_ON_FPGA)
static int swrst_module(enum vdec_clockgate_module module, bool on)
{
	switch (module) {
	case vdec_clockgate_vdec0_g1:
		return syntop_swrst(vdec_rst_vdec0_vd, on);
	case vdec_clockgate_vdec0_hevc:
		return syntop_swrst(vdec_rst_vdec0_hevc, on);
	case vdec_clockgate_vdec1_g1:
		return syntop_swrst(vdec_rst_vdec1_g1, on);
	case vdec_clockgate_vdec1_hevc:
		return 0;
	default:
		logm_warning(vdec_syntop, "unknown module %d \n", module);
		return -1;
	}
}

static int clockgate(enum vdec_clockgate_module module, bool set, int on)
{
	static DEFINE_MUTEX(lock);
	int num;
	int bit_num;
	int ret = 0;
	int ret2 = 0;
	VDEC_CLOCK *pstSynClock;

	switch (module) {
	case vdec_clockgate_vdec0_g1:
	case vdec_clockgate_vdec0_hevc:
		num = 0;
		break;
	case vdec_clockgate_vdec1_g1:
	case vdec_clockgate_vdec1_hevc:
		num = 1;
		break;
	default:
		logm_warning(vdec_syntop, "unknown module %d \n", module);
		return -1;
	}
	/* Get Sync clock struct */
	pstSynClock = get_syn_clock(num);
	if (!pstSynClock) {
		return -1;
	}

	switch (module) {
	case vdec_clockgate_vdec0_g1:
	case vdec_clockgate_vdec1_g1:
		bit_num = pstSynClock->BitNum[CLOCK_GATE][VDEC_MSVC_OR_G1];
		SET(bit_num, bitmask[CLOCK_GATE][num], 1);
		bit_num = pstSynClock->BitNum[CLOCK_GATE][VDEC_MEM_CLK];
		break;
	case vdec_clockgate_vdec0_hevc:
		bit_num = pstSynClock->BitNum[CLOCK_GATE][VDEC_HEVC_OR_HEVCP1];
		SET(bit_num, bitmask[CLOCK_GATE][num], 1);
		bit_num = pstSynClock->BitNum[CLOCK_GATE][VDEC_MEM_CLK];
		break;
	case vdec_clockgate_vdec1_hevc:
		/* ed clock gating for m16p */
		bit_num = pstSynClock->BitNum[CLOCK_GATE][VDEC_MSVC396_OR_EDCLK];
		SET(bit_num, bitmask[CLOCK_GATE][num], 1);
		bit_num = pstSynClock->BitNum[CLOCK_GATE][VDEC_HEVC_OR_HEVCP1];
		SET(bit_num, bitmask[CLOCK_GATE][num], 1);
		bit_num = pstSynClock->BitNum[CLOCK_GATE][VDEC_MEM_CLK];
		break;
	default:
		logm_warning(vdec_syntop, "unknown module %d \n", module);
		return -1;
	}
	/* bit_mask sum */
	SET(bit_num, bitmask[CLOCK_GATE][num], 1);

	if (!set) {
		return (int)(get_reg_bit(num, CLOCK_GATE));
	}

	/* syntop swrst assertion -> clock gating */
	if (!on) {
		if (module == vdec_clockgate_vdec0_hevc)
			TOP_HAL_ResetMach(HEVC);
		if (module == vdec_clockgate_vdec0_g1 ||
			module == vdec_clockgate_vdec1_g1)
			ret2 = swrst_module(module, true);
	}
	ret = set_reg_bit(num, CLOCK_GATE, !on);
	/* clock gating release -> syntop swrst deassertion */
	if (on) {
		if (module == vdec_clockgate_vdec0_g1 ||
			module == vdec_clockgate_vdec1_g1)
			ret2 = swrst_module(module, false);
	}

	return (ret + ret2);
}
#endif

int syntop_clockgate_set(enum vdec_clockgate_module module, int on)
{
	int ret = 0;
#if !defined(CONFIG_VDEC_ON_FPGA)
	if (vdec_chip_rev() == VDEC_CHIP_REV(E60, A0) &&
		module == vdec_clockgate_vdec0_g1)
		return 0;
	if (module == vdec_clockgate_vdec_hevc) {
		ret = clockgate(vdec_clockgate_vdec0_hevc, true, on);
		ret += clockgate(vdec_clockgate_vdec1_hevc, true, on);
		return ret;
	} else
		return clockgate(module, true, on);
#else
	return ret;
#endif /* !defined(CONFIG_VDEC_ON_FPGA) */
}
EXPORT_SYMBOL(syntop_clockgate_set);

int syntop_clockgate_get(enum vdec_clockgate_module module)
{
	int ret = 0;
#if !defined(CONFIG_VDEC_ON_FPGA)
	if (vdec_chip_rev() == VDEC_CHIP_REV(E60, A0) &&
		module == vdec_clockgate_vdec0_g1)
		return 0;
	if (module == vdec_clockgate_vdec_hevc) {
		ret = clockgate(vdec_clockgate_vdec0_hevc, false, 0);
		ret += clockgate(vdec_clockgate_vdec1_hevc, false, 0);
		return ret;
	} else
		return clockgate(module, false, 0);
#else
	return ret;
#endif
}
EXPORT_SYMBOL(syntop_clockgate_get);

int syntop_swrst(enum vdec_rst_module module, bool on)
{
	int num;
	int bit_num;
	VDEC_CLOCK *pstSynClock;

	logm_info(vdec_syntop, "reset module:%d on:%d \n", module, on);
	switch (module) {
	case vdec_rst_vdec0_hevc:
		return 0;
	case vdec_rst_vdec0_vd:
		num = 0;
		break;
	case vdec_rst_vdec1_g1:
		num = 1;
		break;
	case vdec_rst_vdec1_hevc:
	case vdec_rst_vdec2_av1:
	case vdec_rst_vdec2a_hevc:
	case vdec_rst_vdec2b_hevc:
	case vdec_rst_vdec3a_av1:
	case vdec_rst_vdec3b_av1:
		if (vdec_chip() >= VDEC_CHIP_O20) {
			if (on) {
#ifdef __XTENSA__
				ipc_vdec_syntop_set(module, on, E_SWRST);
#endif
				return 0;
			}
		}
		break;
	default:
		logm_warning(vdec_syntop, "unknown module %d \n", module);
		return -1;
	}
	/* Get Sync clock struct */
	pstSynClock = get_syn_clock(num);
	if (!pstSynClock) {
		return -1;
	}
	switch (module) {
	case vdec_rst_vdec0_vd:
	case vdec_rst_vdec1_g1:
		bit_num = pstSynClock->BitNum[CLOCK_SWRST][VDEC_MSVC_OR_G1];
		break;
	default:
		logm_warning(vdec_syntop, "unknown module %d \n", module);
		return -1;
	}
	/* bit_mask sum */
	SET(bit_num, bitmask[CLOCK_SWRST][num], 1);
	return set_reg_bit(num, CLOCK_SWRST, on);
}
EXPORT_SYMBOL(syntop_swrst);

int syntop_init(void)
{
	int i;

	for (i = 0; i < NUM_OF_VDEC_BLOCK; i++) {
		if (vdec_syn_clock[i].BaseAddr != 0) {
			if (vdec_chip_rev() == VDEC_CHIP_REV(E60, A0) && i == 0)
				continue;

			vdec_syn_clock[i].remapped =
					ioremap(vdec_syn_clock[i].BaseAddr, 16);

			bitmask[CLOCK_SEL][i] =
					readl(vdec_syn_clock[i].remapped + E_CLOCK_SEL);
			bitmask[CLOCK_GATE][i] =
					readl(vdec_syn_clock[i].remapped + E_CLOCK_GATE);
			bitmask[CLOCK_SWRST][i] =
					readl(vdec_syn_clock[i].remapped + E_SWRST);
		}
	}

	return 0;
}
