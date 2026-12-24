
#include <linux/kernel.h>

#include "utils.h"

/* debug only
 *
 * returned buffer is not safe on MT
 */
const char *vdec_flag_name(unsigned int flags, struct flag *pt)
{
	static char buf[128];
	char *p;
	int l, w;

	p = buf;
	l = sizeof(buf);

	w = snprintf(p, l, "%x", flags);
	p += w;
	l -= w;

	if (flags) {
		int c;

		*(p++) = '(';
		l--;

		c = 0;
		while (pt->f) {
			if (flags & pt->f) {
				if (l <= 2)
					break;

				w = snprintf(p, l, "%s%s", c > 0 ? "," : "", pt->n);
				p += w;
				l -= w;

				c++;
			}

			pt++;
		}

		*(p++) = ')';
		l--;
	}

	*(p++) = 0;
	l--;

	if (l <= 0)
		printk(KERN_ERR "Oops. %s.%d, %x\n", __func__, __LINE__, flags);

	buf[sizeof(buf) - 1] = 0;

	return buf;
}
