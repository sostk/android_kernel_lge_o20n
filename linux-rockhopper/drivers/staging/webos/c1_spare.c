/*
 * The memory that LG keeps for copy protected films ("vpb", 320 MB). Android's videos and the HDMI inputs have their own, so nobody uses
 * it, and Linux doesn't know that it exists. Whether the TV's security lets the processor in is not known: a wrong access may stop the TV.
 * On the kernel command line, without it everything is as LG made it:
 *
 *   c1_spare=test	Linux leaves it alone, /sys/module/c1_spare/parameters/step tries it:
 *			1 reads one word	2 reads a page of every MB	3 writes one page and puts the old content back
 *			4 fills everything and looks	5 looks again, after the TV did other things	6 fills it with the opposite and looks
 *			each only after the one before was fine. It runs on its own, "result" and the kernel log tell how it went.
 *			When it stays at "did not finish" the TV's security has stopped it
 *   c1_spare=ram	normal memory for Linux
 *
 * The last 16 MB stay LG's, the sound driver takes some of them. "=test,64M@0x90000000" is another place, for the emulator.
 *
 * SPDX-License-Identifier: GPL-2.0
 */
#include <linux/bitops.h>
#include <linux/c1_spare.h>
#include <linux/delay.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/err.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/memblock.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/sched.h>
#include <linux/sizes.h>
#include <linux/string.h>

#define SPARE_BASE	0x33800000UL
#define SPARE_SIZE	(304UL * SZ_1M)
#define STEPS		6

static phys_addr_t base = SPARE_BASE;
static unsigned long size = SPARE_SIZE;
static enum { SPARE_OFF, SPARE_TEST, SPARE_RAM } mode;

static int done;		/* the last step that was fine */
static unsigned long busy;
static u64 salt = 0x9e3779b97f4a7c15ULL;
static char result[160] = "nothing tried";
static unsigned int wait_ms = 3000;	/* so the log is on the USB drive before something happens */

static int __init spare_setup(char *p)
{
	if (!p)
		return 0;
	if (!strncmp(p, "test", 4)) {
		mode = SPARE_TEST;
		p += 4;
	} else if (!strncmp(p, "ram", 3)) {
		mode = SPARE_RAM;
		p += 3;
	} else {
		return 0;
	}
	if (*p == ',') {
		size = memparse(p + 1, &p);
		base = *p == '@' ? memparse(p + 1, &p) : 0;
	}
	if (*p || !size || !base || !IS_ALIGNED(base | size, SZ_1M) || memblock_overlaps_region(&memblock.memory, base, size)) {
		pr_err("c1_spare: not usable, nothing changed\n");
		mode = SPARE_OFF;
		return 0;
	}
	if (mode == SPARE_RAM)
		memblock_add(base, size);
	pr_info("c1_spare: %lu MB at %pa, %s\n", size >> 20, &base, mode == SPARE_RAM ? "normal memory now" : "only for tests");
	return 0;
}
early_param("c1_spare", spare_setup);

/* how much of LG's area at this place is not LG's any more */
unsigned long c1_spare_taken(phys_addr_t start, unsigned long all)
{
	return mode != SPARE_OFF && start == base && size < all ? size : 0;
}

/* different everywhere, else a place that shows up twice would not be noticed */
static u64 pattern(phys_addr_t at)
{
	return ((u64)at * 0xff51afd7ed558ccdULL) ^ salt;
}

/* what: 0 only reads, 1 fills, 2 compares. Every "every"th byte range of a page. Returns the number of wrong words or an error */
static long walk(int what, unsigned long every, phys_addr_t *first)
{
	phys_addr_t at;
	long bad = 0;

	for (at = base; at < base + size; at += SZ_1M) {
		u64 __iomem *map = (u64 __iomem *)ioremap_wc(at, SZ_1M);
		unsigned long i;

		if (!map)
			return -ENOMEM;
		for (i = 0; i < SZ_1M / 8; i++) {
			if ((i * 8) % every >= PAGE_SIZE)
				continue;
			if (what == 1) {
				__raw_writeq(pattern(at + i * 8), map + i);
			} else {
				u64 v = __raw_readq(map + i);

				if (what == 2 && v != pattern(at + i * 8) && !bad++)
					*first = at + i * 8;
			}
		}
		wmb();
		iounmap(map);
		cond_resched();
	}
	return bad;
}

static long one_page(phys_addr_t *first)
{
	u64 __iomem *map = (u64 __iomem *)ioremap_wc(base, PAGE_SIZE);
	long bad = 0;
	int i;

	if (!map)
		return -ENOMEM;
	for (i = 0; i < PAGE_SIZE / 8; i++) {
		const u64 old = __raw_readq(map + i);

		__raw_writeq(pattern(base + i * 8), map + i);
		mb();
		if (__raw_readq(map + i) != pattern(base + i * 8) && !bad++)
			*first = base + i * 8;
		__raw_writeq(old, map + i);
		mb();
	}
	iounmap(map);
	return bad;
}

static long fill_and_look(phys_addr_t *first)
{
	const long r = walk(1, PAGE_SIZE, first);

	return r ? r : walk(2, PAGE_SIZE, first);
}

/* A thread of its own: a forbidden access ends it, and the program that asked would take the lock of all parameters with it */
static int do_step(void *arg)
{
	const int step = (long)arg;
	phys_addr_t first = 0;
	long bad = 0;

	pr_warn("c1_spare: step %d starts\n", step);
	msleep(wait_ms);

	if (step == 1) {
		void __iomem *map = ioremap_wc(base, PAGE_SIZE);

		if (map) {
			pr_info("c1_spare: the first word is %08x\n", __raw_readl(map));
			iounmap(map);
		} else {
			bad = -ENOMEM;
		}
	} else if (step == 2) {
		bad = walk(0, SZ_1M, &first);
	} else if (step == 3) {
		bad = one_page(&first);
	} else if (step == 4) {
		bad = fill_and_look(&first);
	} else if (step == 5) {
		bad = walk(2, PAGE_SIZE, &first);
	} else {
		salt = ~salt;
		bad = fill_and_look(&first);
	}

	if (bad < 0)
		snprintf(result, sizeof(result), "step %d: error %ld", step, bad);
	else if (bad)
		snprintf(result, sizeof(result), "step %d: %ld words wrong, the first at %pa", step, bad, &first);
	else
		snprintf(result, sizeof(result), "step %d fine", step);
	pr_warn("c1_spare: %s\n", result);
	if (bad)
		done = min(done, step - 1);
	else
		done = max(done, step);
	smp_mb__before_atomic();
	clear_bit(0, &busy);
	return 0;
}

static int set_step(const char *val, const struct kernel_param *kp)
{
	struct task_struct *task;
	int step, err = kstrtoint(val, 0, &step);

	if (err)
		return err;
	if (mode != SPARE_TEST || step < 1 || step > STEPS)
		return -EPERM;
	/* stays set when a step is ended in the middle: then no more steps */
	if (test_and_set_bit(0, &busy))
		return -EBUSY;
	if (step > done + 1) {
		clear_bit(0, &busy);
		return -EPERM;
	}
	snprintf(result, sizeof(result), "step %d did not finish", step);
	task = kthread_run(do_step, (void *)(long)step, "c1_spare");
	if (IS_ERR(task)) {
		snprintf(result, sizeof(result), "step %d: error %ld", step, PTR_ERR(task));
		clear_bit(0, &busy);
		return PTR_ERR(task);
	}
	return 0;
}

static const struct kernel_param_ops step_ops = {
	.set = set_step,
	.get = param_get_int,
};
module_param_cb(step, &step_ops, &done, 0600);
module_param_string(result, result, sizeof(result), 0400);
module_param(wait_ms, uint, 0600);
