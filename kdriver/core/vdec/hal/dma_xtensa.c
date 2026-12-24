
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/interrupt.h>
#include <linux/wait.h>
#include <linux/mutex.h>
#include <linux/io.h>
#ifdef __XTENSA__
#include <linux/pci.h>
#include <linux/dma-mapping.h>
#endif

#define LOG_NAME hal_dma
#define LOG_LEVEL log_level_warning
#include "log.h"
#include "hal/vdec_base.h"

#ifdef __XTENSA__
#define cache_sync(p, s, d) consistent_sync(p, s, d)
#else
#define cache_sync(p, s, d)                                                    \
	do {                                                                       \
	} while (0)
#endif

static volatile uint32_t *mcurc;
static volatile uint32_t *edma;
#define MCURC_IRQ(c) mcurc[(0x40 + (c)) / 4]
#define REG(c) edma[(c) / 4]

static int dma_done;
static DECLARE_WAIT_QUEUE_HEAD(wait);
static DEFINE_MUTEX(lock);

static irqreturn_t dma_irq(int irq, void *data)
{
	uint32_t ctrl;

	if ((MCURC_IRQ(4) & 0x200) == 0)
		return IRQ_NONE;

	ctrl = REG(20);
	log_debug("got irq. 0x%08x\n", ctrl);

	if (ctrl & 1)
		log_error("dma working while irq\n");
	dma_done = 1;
	wake_up(&wait);
	MCURC_IRQ(8) = 0x200;

	return IRQ_HANDLED;
}

int hal_dma_init(void)
{
	int ret;

	edma = ioremap(VDEC_REG_MCU_DMA, 0x100);
	if (!edma) {
		log_error("ioremap failed\n");
		return -1;
	}
	mcurc = ioremap(VDEC_REG_MCU_RC, 0x100);
	if (!mcurc) {
		log_error("ioremap failed\n");
		return -1;
	}

	/* enable irq */
	MCURC_IRQ(0) |= 0x200;

	ret = request_irq(0, dma_irq,
#if defined(CONFIG_VDEC_ON_FPGA)
					  IRQF_SHARED | IRQF_TRIGGER_HIGH,
#else
					  IRQF_SHARED,
#endif
					  "edma", (void *)0x0daa0daa);
	if (ret < 0) {
		log_error("request_irq failed. %d\n", ret);
		return ret;
	}

	return 0;
}

static phys_addr_t bus_to_phys(uint32_t bus)
{
#if 0
	return bus;
#else
	if (bus < mcurc[0x14 / 4]) {
		log_error("unknown bus address. %x\n", bus);
		return 0;
	}
	if (bus < mcurc[0x18 / 4])
		return bus - mcurc[0x14 / 4] + 0x60000000;
	if (bus < mcurc[0x1c / 4])
		return bus - mcurc[0x18 / 4] + 0x80000000;
	return bus - mcurc[0x1c / 4] + 0xa0000000;
#endif
}

int hal_dma_memcpy(phys_addr_t dest, phys_addr_t src, size_t count)
{
	int ret;
	size_t word = count / 4;

	mutex_lock(&lock);

	src = bus_to_phys(src);
	dest = bus_to_phys(dest);
	log_debug("memcpy (0x%08x, 0x%08x, %d)\n", dest, src, count);

	dma_done = 0;
	REG(4) = src;
	REG(8) = dest;
	REG(12) = 0; /* chain */
	REG(16) = (vdec_chip() < VDEC_CHIP_M19) ? word : count;
	REG(20) = 0x3001;

	ret = wait_event_interruptible_timeout(wait, dma_done, HZ * 2);
	if (ret == 0) {
		log_error("dma timeout\n");
		ret = -ETIME;
	} else if (ret > 0) {
		log_debug("memcpy (0x%08x, 0x%08x, %d) done.\n", dest, src, count);

		ret = 0;
	} else
		log_info("signaled.\n");

	mutex_unlock(&lock);

	return ret;
}
EXPORT_SYMBOL(hal_dma_memcpy);

int hal_dma_memcpyv(void *dest, void *src, size_t count)
{
	int ret;
	size_t word = count / 4;

	mutex_lock(&lock);

	log_debug("memcpyv(%p, %p, %d)\n", dest, src, count);

	cache_sync(src, count, PCI_DMA_TODEVICE);
	cache_sync(dest, count, PCI_DMA_FROMDEVICE);

	dma_done = 0;
	REG(4) = (uint32_t)src;
	REG(8) = (uint32_t)dest;
	REG(12) = 0; /* chain */
	/* m19부터 word단위가 아니라 byte단위로 입력을 받는다. */
	REG(16) = (vdec_chip() < VDEC_CHIP_M19) ? word : count;
	REG(20) = 0x3001;

	ret = wait_event_interruptible_timeout(wait, dma_done, HZ * 2);
	if (ret == 0) {
		log_error("dma timeout\n");
		ret = -ETIME;
	} else if (ret > 0) {
		log_debug("memcpy (%p, %p, %d) done.\n", dest, src, count);

		ret = 0;
	} else
		log_info("signaled.\n");

	cache_sync(dest, count, PCI_DMA_FROMDEVICE);

	mutex_unlock(&lock);

	return ret;
}
EXPORT_SYMBOL(hal_dma_memcpyv);
