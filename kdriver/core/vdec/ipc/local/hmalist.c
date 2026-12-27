
#include <linux/kernel.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/io.h>

#include "hma_alloc.h"

#include "log.h"

struct _hmalist {
	struct _hmalist *next;

	phys_addr_t addr;
	char pool[0];
};
static struct _hmalist *hmalist_root;
static DEFINE_SPINLOCK(hmalist_lock);

int append_hmalist(const char *pool, phys_addr_t addr)
{
	struct _hmalist *new;
	unsigned long flag;
	int pool_len;

	if (!pool) {
		logm_error(ipc_vdummy, "no pool for addr %pap\n", &addr);
		return -EINVAL;
	}

	pool_len = strlen(pool);

	new = kmalloc(sizeof(*new) + pool_len + 1, GFP_KERNEL);
	if (!new) {
		logm_error(ipc_vdummy, "no memory for %llx on %s\n", (long long)addr,
				   pool);
		return -ENOMEM;
	}
	strcpy(new->pool, pool);
	new->addr = addr;

	spin_lock_irqsave(&hmalist_lock, flag);
	new->next = hmalist_root;
	hmalist_root = new;
	spin_unlock_irqrestore(&hmalist_lock, flag);

	return 0;
}

int remove_hmalist(const char *pool, phys_addr_t addr)
{
	struct _hmalist *now, *pre;
	unsigned long flag;

	now = hmalist_root;
	pre = NULL;
	spin_lock_irqsave(&hmalist_lock, flag);
	while (now) {
		if (now->addr == addr && !strcmp(now->pool, pool)) {
			if (now == hmalist_root)
				hmalist_root = now->next;
			else
				pre->next = now->next;
			break;
		}
		pre = now;
		now = now->next;
	}
	spin_unlock_irqrestore(&hmalist_lock, flag);

	if (!now) {
		logm_error(ipc_vdummy, "unknown memory to remove. %llx from %s\n",
				   (long long)addr, pool);
		return -EINVAL;
	}

	kfree(now);

	return 0;
}

bool in_hmalist(const char *pool, phys_addr_t addr)
{
	struct _hmalist *now;
	unsigned long flag;

	spin_lock_irqsave(&hmalist_lock, flag);
	for (now = hmalist_root; now; now = now->next)
		if (now->addr == addr && !strcmp(now->pool, pool))
			break;
	spin_unlock_irqrestore(&hmalist_lock, flag);

	return now;
}

int remove_hmalist_all(void)
{
	struct _hmalist *now;
	unsigned long flag;

	spin_lock_irqsave(&hmalist_lock, flag);
	now = hmalist_root;
	hmalist_root = NULL;
	spin_unlock_irqrestore(&hmalist_lock, flag);

	while (now) {
		struct _hmalist *next;

		logm_info(ipc_vdummy, "free %llx from %s\n", (long long)now->addr,
				  now->pool);

		hma_free(now->pool, now->addr);
		next = now->next;
		kfree(now);

		now = next;
	}

	return 0;
}

/* vim: set sw=4 et!: */
