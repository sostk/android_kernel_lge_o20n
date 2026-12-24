#ifndef _HAL_SYNTOP_H_
#define _HAL_SYNTOP_H_

typedef enum {
#if defined(CHIP_NAME_o18)
	E_CLOCK_SEL = 0x4,
	E_CLOCK_GATE = 0x0,
	E_SWRST = 0x8,
	E_CLOCK_SEL_VD1 = E_CLOCK_SEL, // vd1 clock sel offset
#elif defined(CHIP_NAME_m19)
	E_CLOCK_SEL = 0x4,
	E_CLOCK_GATE = 0x0,
	E_SWRST = 0x8,
	// In M16P3, offset of the vdec0_SYN SWRST is 0x0c.
	E_SWRST_VD0 = 0xC,
	E_CLOCK_SEL_VD1 = E_CLOCK_SEL, // vd1 clock sel offset
#elif defined(CHIP_NAME_o20)
	E_CLOCK_GATE = 0x0,
	E_SWRST = 0x4,
	E_CLOCK_SEL = 0xC, // vd0 clock sel offset
	E_CLOCK_SEL_VD1 = 0x8, // vd1 clock sel offset
#elif defined(CHIP_NAME_e60)
	E_CLOCK_GATE = 0x0,
	E_SWRST = 0x4,
	E_CLOCK_SEL = 0xC, // vd0 clock sel offset
	E_CLOCK_SEL_VD1 = 0x8, // vd1 clock sel offset
#endif
} E_OFFSET;

enum vdec_codec_clock {
	vdec_msvc_clock,
	vdec_hevc_clock,
	vdec_hevcp1_clock = vdec_hevc_clock,
	vdec_4kh264_clock,
	vdec_bo_clock,
	vdec_prev_clock
};
enum vdec_clockgate_module {
	vdec_clockgate_vdec0_g1,
	vdec_clockgate_vdec0_hevc,
	vdec_clockgate_vdec1_g1,
	vdec_clockgate_vdec1_hevc,
	vdec_clockgate_vdec_hevc,
	vdec_clockgate_vdec2_av1,
};
enum vdec_rst_module {
	vdec_rst_vdec0_vd,
	vdec_rst_vdec0_hevc,
	vdec_rst_vdec1_g1,
	vdec_rst_vdec1_hevc,
	vdec_rst_vdec2_av1,
	vdec_rst_vdec2a_hevc,
	vdec_rst_vdec2b_hevc,
	vdec_rst_vdec3a_av1,
	vdec_rst_vdec3b_av1,
	vdec_rst_mod_max,
};
/*
   m16+: g1msvc(396mhz), hevcp1(480mhz), g14kh264(528mhz)
 */

/* m17 num - 0 : vdec0, 1 : vdec1
 * clock - vdec0 (g1 low:396mhz, hevc high:480mhz) */
int syntop_clockselect(unsigned int num, enum vdec_codec_clock clock);
int syntop_set_default_clock(unsigned int num, enum vdec_codec_clock clock);
unsigned int syntop_get_clock_mhz(unsigned int num);
int syntop_clockgate_set(enum vdec_clockgate_module module, int on);
int syntop_clockgate_get(enum vdec_clockgate_module module);
int syntop_swrst(enum vdec_rst_module module, bool on);
int syntop_init(void);

#endif
