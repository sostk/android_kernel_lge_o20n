/*
 * LG's modules for the tuner call __copy_from_user, which newer arm64 kernels only have as an inline function. This file must not
 * include linux/uaccess.h, the names are the same.
 */
#include <linux/export.h>
#include <linux/string.h>

extern unsigned long __arch_copy_from_user(void *to, const void *from, unsigned long n);
unsigned long __copy_from_user(void *to, const void *from, unsigned long n);

unsigned long __copy_from_user(void *to, const void *from, unsigned long n)
{
	unsigned long left = __arch_copy_from_user(to, from, n);

	if (left)
		memset(to + n - left, 0, left);
	return left;
}
EXPORT_SYMBOL(__copy_from_user);
