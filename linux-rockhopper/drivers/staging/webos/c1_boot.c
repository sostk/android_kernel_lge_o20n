/*
 * Help for starting this kernel with kexec on the LG C1. Only does something with "c1boot" in the boot line.
 *
 *  - Answers the micom (the TV's control chip) from the first moment. It resets the TV after about 10 seconds of silence,
 *    LG's own driver comes later and takes over with c1_boot_micom_stop().
 *  - Stops the watchdog that webOS may have left running.
 *  - Shows the kernel's messages on the TV's screen, in the picture memory that webOS left switched on.
 *
 * c1boot                       all of it, with the C1's addresses
 * c1_boot.screen_s=<seconds>   how long the messages stay on the screen at most, 0 = no messages, default 120. They
 *                              end with Android's first picture
 * c1_boot.keep=1               also write the messages to video encoder and JPEG memory that webOS rarely uses. If the restart leaves
 *                              it alone they can be read there from webOS (tv/diag/keep.c)
 * c1_boot.limit_s=<seconds>    restart the TV after this time, back to webOS. For tries with nobody at the TV. 0 = never,
 *                              also later through /sys/module/c1_boot/parameters/limit_s
 *                              With a limit the chip's own watchdog runs too: when the kernel hangs so badly that the limit does not
 *                              work, it restarts the TV after about 20 seconds
 * c1_boot.hang_s=<seconds>     to test that: from then on nobody looks after the watchdog and the limit does nothing
 * c1_boot.disk=1               also write the messages to the USB drive from the moment the kernel sees it, straight to unused sectors
 *                              in front of the first partition (only if that is called c1_boot). Survives everything. LG's drivers
 *                              wait until "kdrv: start ..." is written, so the last line tells where it stopped. All messages, also
 *                              the ones the console leaves out. The first 128 KB stay, the rest goes round. Read sectors 1024 to
 *                              2047: from the first empty 4 KB page after 128 KB to the end comes before what is in front of it
 * c1_boot.trace=<n>           with c1_boot.disk=1: also write the next n start functions, each before it runs. Slower
 * c1_boot.memwatch=<MB>        fill so much free memory with a pattern at the start, look at it every 5 seconds and tell who changed it:
 *                              finds parts of the TV that webOS started and that still write into memory. Only for tests
 * c1boot=<micom>,<watchdog>,<picture 1>,<picture 2>   other addresses, for tests in the emulator. 0 = leave out
 *
 * Micom request as in LG's ucom_o20_func.c: length and type, a counting number, the command (0xc0 = "anything new?").
 *
 * SPDX-License-Identifier: GPL-2.0
 */
#include <linux/bio.h>
#include <linux/clk.h>
#include <linux/blkdev.h>
#include <linux/ioprio.h>
#include <linux/kmsg_dump.h>
#include <linux/mutex.h>
#include <linux/genhd.h>
#include <linux/kthread.h>
#include <linux/mm.h>
#include <linux/sched.h>
#include <linux/notifier.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/console.h>
#include <linux/delay.h>
#include <linux/font.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/reboot.h>
#include <linux/spinlock.h>
#include <linux/timer.h>
#include <asm/cacheflush.h>

#define fontdata_8x16 c1_boot_fontdata
#define font_vga_8x16 c1_boot_font
#include "../../../lib/fonts/font_8x16.c"

#define PET_MS		100
#define XRES		1920
#define YRES		1080
#define PIC_SIZE	(XRES * YRES * 4)
#define ZOOM		2
#define CW		(8 * ZOOM)
#define CH		(16 * ZOOM)
#define COLS		(XRES / CW - 2)		/* a TV may cut the edge */
#define ROWS		(YRES / CH - 2)

static unsigned long addr[4] = { 0xf0004000, 0xfd200000, 0x57418000, 0x56c00000 };
static bool wanted;
static unsigned int screen_s = 120;
module_param(screen_s, uint, 0444);
static unsigned int limit_s;
module_param(limit_s, uint, 0644);

/* ---- micom ---- */
static void __iomem *micom;
static DEFINE_SPINLOCK(micom_lock);
static bool micom_ours;
static unsigned int asked, no_answer;
static u32 number;

static void micom_ask(void)
{
	int i;

	writel(0x0403, micom + 0x200);
	writel(0xface0000 | (++number & 0xffff), micom + 0x204);
	writel(0xc0, micom + 0x208);
	writel(0, micom + 0x180);
	writel(1, micom + 0x280);
	asked++;
	for (i = 0; i < 2000; i++) {	/* usually answers at once */
		if (readl(micom + 0x180) & 1)
			return;
		udelay(1);
	}
	no_answer++;
}

static void pet(unsigned long unused);
static DEFINE_TIMER(pet_timer, pet, 0, 0);

static void pet(unsigned long unused)
{
	unsigned long flags;

	spin_lock_irqsave(&micom_lock, flags);
	if (micom_ours) {
		micom_ask();
		mod_timer(&pet_timer, jiffies + msecs_to_jiffies(PET_MS));
	}
	spin_unlock_irqrestore(&micom_lock, flags);
}

/* LG's driver is ready and does it from now on */
void c1_boot_micom_stop(void)
{
	unsigned long flags;

	if (!micom_ours)
		return;
	spin_lock_irqsave(&micom_lock, flags);
	micom_ours = false;
	spin_unlock_irqrestore(&micom_lock, flags);
	pr_info("c1boot: micom goes to LG's driver, asked %u times, %u without answer\n", asked, no_answer);
}

/* picture and video memory counts as normal memory for this kernel, ioremap refuses that */
static void __iomem *map_mem(phys_addr_t at, size_t size)
{
	unsigned int i, n = PAGE_ALIGN(size) >> PAGE_SHIFT;
	struct page **pages;
	void *v;

	if (!pfn_valid(at >> PAGE_SHIFT))
		return ioremap_wc(at, size);
	pages = kmalloc_array(n, sizeof(*pages), GFP_KERNEL);
	if (!pages)
		return NULL;
	for (i = 0; i < n; i++)
		pages[i] = pfn_to_page((at >> PAGE_SHIFT) + i);
	v = vmap(pages, n, VM_MAP, pgprot_writecombine(PAGE_KERNEL));
	kfree(pages);
	return (void __iomem *)v;
}

/* ---- messages on the screen ---- */
static u32 __iomem *pic[2];
static unsigned int row, col;
static unsigned long screen_end;
static bool screen_off;

static void line_clear(unsigned int r)
{
	unsigned int p, y;

	for (p = 0; p < 2; p++)
		for (y = 0; pic[p] && y < CH; y++)
			memset_io(pic[p] + ((r + 1) * CH + y) * XRES, 0, XRES * 4);
}

static void put(unsigned char c)
{
	const unsigned char *g = c1_boot_font.data;
	unsigned int p, x, y;

	g += c * 16;
	for (p = 0; p < 2; p++) {
		if (!pic[p])
			continue;
		for (y = 0; y < CH; y++) {
			u32 __iomem *d = pic[p] + ((row + 1) * CH + y) * XRES + (col + 1) * CW;

			for (x = 0; x < CW; x++)
				__raw_writel(g[y / ZOOM] & (0x80 >> (x / ZOOM)) ? 0xffffffff : 0xff000000, d + x);
		}
	}
}

/* no scrolling, that is slow: goes on at the top again, the empty line shows where the newest message ends */
static void next_line(void)
{
	col = 0;
	row = (row + 1) % ROWS;
	line_clear(row);
	line_clear((row + 1) % ROWS);
}

static void screen_write(struct console *con, const char *s, unsigned int n)
{
	if (screen_off)
		return;
	if (time_after(jiffies, screen_end) && !oops_in_progress) {
		screen_off = true;
		return;
	}
	for (; n; n--, s++) {
		if (*s == '\n') {
			next_line();
			continue;
		}
		if (col >= COLS)
			next_line();
		put(*s < ' ' ? ' ' : *s);
		col++;
	}
	wmb();
}

/* Android shows its first picture. The messages would be written over it, as a scrambled line that moves down */
void c1boot_screen_stop(void)
{
	screen_off = true;
}

static struct console screen_console = {
	.name = "c1screen",
	.write = screen_write,
	.flags = CON_PRINTBUFFER | CON_ENABLED | CON_ANYTIME,
	.index = -1,
};

/* ---- messages in memory ---- */
#define KEEP_SIZE	(256 * 1024)
/* only memory that is set aside for the video encoder and JPEG. Not the parts with "CMA ... enabled" in the log: there the kernel
 * also puts programs, and this would write over them. Not the video decoder's (0x53800000, 0x54400000) either: the messages landed
 * in its input and damaged the first picture */
static unsigned long keep_at[] = { 0x5e900000, 0x5e800000 };
static bool keep;
module_param(keep, bool, 0444);
module_param_array(keep_at, ulong, NULL, 0444);
static u8 __iomem *keep_mem[ARRAY_SIZE(keep_at)];
static u32 keep_len;

static void keep_write(struct console *con, const char *s, unsigned int n)
{
	int i;

	n = min_t(u32, n, KEEP_SIZE - 16 - keep_len);
	if (!n)
		return;
	for (i = 0; i < ARRAY_SIZE(keep_at); i++)
		if (keep_mem[i])
			memcpy_toio(keep_mem[i] + 16 + keep_len, s, n);
	keep_len += n;
	wmb();
	for (i = 0; i < ARRAY_SIZE(keep_at); i++)
		if (keep_mem[i])
			__raw_writel(keep_len, keep_mem[i] + 8);
	wmb();
}

static struct console keep_console = {
	.name = "c1keep",
	.write = keep_write,
	.flags = CON_PRINTBUFFER | CON_ENABLED | CON_ANYTIME,
	.index = -1,
};

static void __init keep_init(void)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(keep_at); i++) {
		keep_mem[i] = keep_at[i] ? map_mem(keep_at[i], KEEP_SIZE) : NULL;
		if (!keep_mem[i])
			continue;
		memset_io(keep_mem[i], 0, KEEP_SIZE);
		memcpy_toio(keep_mem[i], "C1KEEP01", 8);
	}
	register_console(&keep_console);
}

/* ---- messages on the USB drive ---- */
#define DISK_SECTOR	1024	/* up to 2048, where the first partition begins */
#define DISK_SIZE	(512 * 1024)
static bool disk;
module_param(disk, bool, 0444);
static u8 *disk_buf;
static struct block_device *disk_dev;
static u32 disk_len, disk_done;
extern initcall_t c1_boot_step;

#define DISK_HEAD	(128 * 1024)	/* the beginning, stays */
#define DISK_RING	(DISK_SIZE - DISK_HEAD)

/* disk_len and disk_done count on and on, the page behind the newest one is always empty and marks the end */
static u32 disk_at(u32 n)
{
	return n < DISK_HEAD ? n : DISK_HEAD + (n - DISK_HEAD) % DISK_RING;
}

static DEFINE_MUTEX(disk_mutex);
static struct kmsg_dumper disk_reader = { .active = true };

/* everything new in the kernel's message memory, whatever the console level is */
static void disk_collect(void)
{
	static char line[1024];
	size_t n;
	u32 i;

	mutex_lock(&disk_mutex);
	while (disk_len - disk_done < DISK_RING / 2 && kmsg_dump_get_line(&disk_reader, true, line, sizeof(line), &n))
		for (i = 0; i < n; i++, disk_len++) {
			if (!(disk_len & ~PAGE_MASK)) {
				memset(disk_buf + disk_at(disk_len), 0, PAGE_SIZE);
				memset(disk_buf + disk_at(disk_len + PAGE_SIZE), 0, PAGE_SIZE);
			}
			disk_buf[disk_at(disk_len)] = line[i];
		}
	mutex_unlock(&disk_mutex);
}

/* only a drive whose first partition is called c1_boot and leaves the place in front of it free */
static struct block_device *disk_find(void)
{
	char name[] = "sda";
	struct block_device *b, *whole = NULL;
	dev_t dev;

	for (; name[2] <= 'd' && !whole; name[2]++) {
		dev = blk_lookup_devt(name, 1);
		if (!dev)
			continue;
		b = blkdev_get_by_dev(dev, FMODE_READ, NULL);
		if (IS_ERR(b))
			continue;
		if (b->bd_part->info && b->bd_part->start_sect == DISK_SECTOR + DISK_SIZE / 512 &&
		    !strcmp((char *)b->bd_part->info->volname, "c1_boot"))
			whole = blkdev_get_by_dev(disk_devt(b->bd_disk), FMODE_READ | FMODE_WRITE, NULL);
		blkdev_put(b, FMODE_READ);
		if (IS_ERR(whole))
			whole = NULL;
	}
	return whole;
}

static int disk_page(u32 at)
{
	struct bio *bio = bio_alloc(GFP_NOIO, 1);
	int ret;

	if (!bio)
		return -ENOMEM;
	bio->bi_bdev = disk_dev;
	bio->bi_iter.bi_sector = DISK_SECTOR + at / 512;
	bio_add_page(bio, virt_to_page(disk_buf + at), PAGE_SIZE, 0);
	ret = submit_bio_wait(WRITE_FLUSH_FUA, bio);
	bio_put(bio);
	return ret;
}

static int disk_thread(void *unused)
{
	struct sched_param first = { .sched_priority = 1 };
	unsigned long next = jiffies;
	bool late = false;
	u32 len, at;

	sched_setscheduler(current, SCHED_FIFO, &first);
	while (!(disk_dev = disk_find())) {
		if (time_after(jiffies, (unsigned long)INITIAL_JIFFIES + 60 * HZ))
			return 0;
		msleep(20);
	}
	pr_info("c1boot: messages also go to the USB drive\n");
	set_task_ioprio(current, IOPRIO_PRIO_VALUE(IOPRIO_CLASS_RT, 0));	/* before all of Android's writing */
	for (at = 0; at < DISK_SIZE; at += PAGE_SIZE)	/* remove the old ones */
		if (disk_page(at))
			break;
	while (1) {
		if (time_after_eq(jiffies, next) && time_before(jiffies, (unsigned long)INITIAL_JIFFIES + 90 * HZ)) {
			next = jiffies + HZ / 2;
			pr_info("c1boot: alive, last step %pf, micom asked %u, no answer %u\n", c1_boot_step, asked, no_answer);
		}
		disk_collect();
		mutex_lock(&disk_mutex);
		len = disk_len;
		mutex_unlock(&disk_mutex);
		if (disk_done != len) {
			for (at = disk_done & PAGE_MASK; at < len; at += PAGE_SIZE)
				if (disk_page(disk_at(at)))
					return 0;	/* the drive is gone */
			if ((disk_done ^ len) & PAGE_MASK || !disk_done)
				disk_page(disk_at(at));	/* the empty one */
			disk_done = len;
		}
		/* the start is over: Android's reads come first now, and the drive gets the messages of 2 seconds in one go */
		if (!late && time_after(jiffies, (unsigned long)INITIAL_JIFFIES + 90 * HZ)) {
			late = true;
			set_task_ioprio(current, IOPRIO_PRIO_VALUE(IOPRIO_CLASS_BE, 4));
		}
		msleep(late ? 2000 : 20);
	}
	return 0;
}

/* wait until everything so far is on the drive, but never for long */
void c1_boot_flush(void)
{
	static bool waited;
	int i;
	u32 len;

	if (!disk_buf)
		return;
	for (i = 0; !waited && !disk_dev && i < 300; i++)
		msleep(20);
	waited = true;
	disk_collect();
	len = ACCESS_ONCE(disk_len);
	for (i = 0; disk_dev && ACCESS_ONCE(disk_done) < len && i < 50; i++)
		msleep(10);
}

/* c1_boot.trace=<n>: the n start functions after LG's drivers, each is on the drive before it runs */
static int trace;
module_param(trace, int, 0444);

void c1_boot_trace(initcall_t fn)
{
	if (trace <= 0 || !ACCESS_ONCE(disk_dev))
		return;
	trace--;
	pr_info("c1boot: step %pf\n", fn);
	c1_boot_flush();
}

static void __init disk_init(void)
{
	disk_buf = (u8 *)__get_free_pages(GFP_KERNEL | __GFP_ZERO, get_order(DISK_SIZE));
	if (!disk_buf)
		return;
}

/* the kernel can only look for drives after subsys_initcall */
static int __init disk_start(void)
{
	if (disk_buf && IS_ERR(kthread_run(disk_thread, NULL, "c1-disk")))
		pr_err("c1boot: no messages on the USB drive\n");
	return 0;
}
fs_initcall(disk_start);

/* ---- tell the crashed step by time ---- */
/*
 * c1_boot.tell=1, 10 or 100: at a panic wait 4 s for each count of that digit of the number of the last started initcall
 * (place in __initcall_start.., 999: the start was finished) before the restart. For when no log gets out at all.
 */
static int tell;
module_param(tell, int, 0444);
initcall_t c1_boot_step;
extern initcall_t __initcall_start[], __initcall_end[];
static int step_count;
static initcall_t *steps;

static int tell_panic(struct notifier_block *nb, unsigned long e, void *msg)
{
	int i, n = 999;

	if (system_state != SYSTEM_RUNNING && steps)
		for (i = 0; i < step_count; i++)
			if (steps[i] == c1_boot_step)
				n = i;
	pr_emerg("c1boot: last step %d, %pf\n", n, c1_boot_step);
	for (i = n / tell % 10 * 40; i > 0; i--) {
		if (micom)
			micom_ask();
		mdelay(100);
	}
	return NOTIFY_DONE;
}
static struct notifier_block tell_nb = { .notifier_call = tell_panic, .priority = INT_MAX };

static void __init tell_init(void)
{
	step_count = __initcall_end - __initcall_start;
	steps = kmemdup(__initcall_start, step_count * sizeof(*steps), GFP_KERNEL);
	atomic_notifier_chain_register(&panic_notifier_list, &tell_nb);
}

/* ---- the chip's watchdog (ARM SP805) ----
 * Counts down from "load" two times, the first end gives an interrupt (nobody listens), the second one resets the chip.
 */
#define WDOG_S		20
static void __iomem *wdog;
static u32 wdog_load;

static void wdog_set(int control)
{
	writel(0x1acce551, wdog + 0xc00);
	writel(wdog_load, wdog);
	writel(1, wdog + 0xc);		/* the interrupt of a first end is forgotten */
	if (control >= 0)
		writel(control, wdog + 8);
	writel(0, wdog + 0xc00);
	readl(wdog + 0xc00);
}

/* its clock is not known, so it is measured. Interrupt only (1), that can not reset anything */
static void __init wdog_start(void)
{
	u32 a, b, hz;

	wdog_load = 0xffffffff;
	wdog_set(1);
	a = readl(wdog + 4);
	mdelay(10);
	b = readl(wdog + 4);
	hz = (a - b) * 100;
	if (b >= a || hz < 10000) {
		pr_err("c1boot: the watchdog does not count (%08x %08x), not used\n", a, b);
		wdog_set(0);
		iounmap(wdog);
		wdog = NULL;
		return;
	}
	wdog_load = min_t(u64, (u64)hz * WDOG_S / 2, 0xffffffff);
	wdog_set(3);
	pr_info("c1boot: watchdog with %u Hz restarts the TV %u s after a hang\n", hz, (u32)div_u64((u64)wdog_load * 2, hz));
}

/* clocks that nobody asked for are switched off at the end of the start */
static int __init wdog_clock(void)
{
	struct device_node *n = wdog ? of_find_compatible_node(NULL, NULL, "arm,sp805") : NULL;
	struct clk *c = n ? of_clk_get(n, 0) : NULL;

	if (wdog && (IS_ERR_OR_NULL(c) || clk_prepare_enable(c)))
		pr_warn("c1boot: no clock for the watchdog\n");
	of_node_put(n);
	return 0;
}
late_initcall(wdog_clock);

/* ---- time limit ---- */
static unsigned int hang_s;
module_param(hang_s, uint, 0444);
static void limit(unsigned long unused);
static DEFINE_TIMER(limit_timer, limit, 0, 0);

static bool past(unsigned int s)
{
	return s && time_after_eq(jiffies, (unsigned long)INITIAL_JIFFIES + s * HZ);
}

static void limit(unsigned long unused)
{
	if (past(hang_s)) {
		pr_emerg("c1boot: hang_s, now only the watchdog is left\n");
		return;
	}
	if (past(limit_s)) {
		pr_emerg("c1boot: time is up, restarting\n");
		emergency_restart();
	}
	if (wdog)
		wdog_set(-1);
	mod_timer(&limit_timer, jiffies + HZ);
}

/* ---- start ---- */
static int __init c1boot_param(char *s)
{
	int i;

	wanted = true;
	for (i = 0; s && *s && i < ARRAY_SIZE(addr); i++) {
		addr[i] = simple_strtoul(s, &s, 0);
		if (*s == ',')
			s++;
	}
	return 0;
}
early_param("c1boot", c1boot_param);

static int __init c1_boot_init(void)
{
	void __iomem *w;
	int i;

	if (!wanted)
		return 0;
	if (addr[0])
		micom = ioremap(addr[0], 0x1000);
	if (micom) {
		u32 last = readl(micom + 0x204);

		/* the micom remembers the last number, go on from there */
		if (last >> 16 == 0xface)
			number = last & 0xffff;
		micom_ours = true;
		pet(0);
		pr_info("c1boot: micom, last number %08x, first answer %s\n", last, no_answer ? "missing" : "ok");
	}
	if (addr[1]) {
		w = ioremap(addr[1], 0x1000);
		if (w) {
			pr_info("c1boot: watchdog control was %x\n", readl(w + 8));
			writel(0x1acce551, w + 0xc00);
			writel(0, w + 8);
			if (limit_s) {
				wdog = w;
				wdog_start();
			} else {
				iounmap(w);
			}
		}
	}
	if (limit_s)
		limit(0);
	if (tell > 0)
		tell_init();
	if (keep)
		keep_init();
	if (disk)
		disk_init();
	if (screen_s) {
		screen_end = jiffies + screen_s * HZ;
		for (i = 0; i < 2; i++) {
			if (addr[2 + i])
				pic[i] = map_mem(addr[2 + i], PIC_SIZE);
			if (pic[i])
				memset_io(pic[i], 0, PIC_SIZE);
		}
		if (pic[0] || pic[1])
			register_console(&screen_console);
	}
	return 0;
}
early_initcall(c1_boot_init);

/* ---- memwatch: does something write into memory that nobody uses? ---- */
static unsigned int memwatch;
module_param(memwatch, uint, 0444);
#define WATCH_ORDER	(MAX_ORDER - 1)
#define WATCH_BYTES	(PAGE_SIZE << WATCH_ORDER)
#define WATCH_WORD	0xa5a5a5a5a5a5a5a5ULL
static u64 **watched;
static unsigned int watched_n;

static int memwatch_thread(void *unused)
{
	unsigned int told = 0, round, n, k;

	for (round = 1; !kthread_should_stop(); round++) {
		unsigned int found = 0;

		for (n = 0; n < watched_n; n++) {
			u64 *w = watched[n];

			__flush_dcache_area(w, WATCH_BYTES);	/* clean lines go away, what follows comes from the memory itself */
			for (k = 0; k < WATCH_BYTES / 8; k++) {
				if (likely(w[k] == WATCH_WORD))
					continue;
				if (told++ < 400)
					pr_err("memwatch: %pa is %016llx, %*pE\n", &(phys_addr_t){ virt_to_phys(w + k) }, w[k], 8, w + k);
				found++;
				w[k] = WATCH_WORD;
			}
			__flush_dcache_area(w, WATCH_BYTES);
			cond_resched();
		}
		pr_err("memwatch: round %u, %u words changed\n", round, found);
		msleep(5000);
	}
	return 0;
}

static int __init memwatch_start(void)
{
	unsigned int most = (memwatch << 20) / WATCH_BYTES, k;
	phys_addr_t low = ~(phys_addr_t)0, high = 0;

	if (!memwatch)
		return 0;
	watched = kcalloc(most, sizeof(*watched), GFP_KERNEL);
	while (watched && watched_n < most) {
		u64 *w = (u64 *)__get_free_pages(GFP_KERNEL | __GFP_NOWARN | __GFP_NORETRY, WATCH_ORDER);

		if (!w)
			break;
		for (k = 0; k < WATCH_BYTES / 8; k++)
			w[k] = WATCH_WORD;
		__flush_dcache_area(w, WATCH_BYTES);
		low = min(low, virt_to_phys(w));
		high = max(high, virt_to_phys(w) + WATCH_BYTES);
		watched[watched_n++] = w;
	}
	pr_err("memwatch: %lu MB between %pa and %pa\n", (watched_n * WATCH_BYTES) >> 20, &low, &high);
	if (watched_n)
		kthread_run(memwatch_thread, NULL, "c1-memwatch");
	return 0;
}
core_initcall(memwatch_start);
