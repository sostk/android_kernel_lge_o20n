#ifndef _VDEC_UTILS_H_
#define _VDEC_UTILS_H_

struct flag {
	unsigned int f;
	const char *n;
};

const char *vdec_flag_name(unsigned int flags, struct flag *pt);

#endif
