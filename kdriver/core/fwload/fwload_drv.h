#ifndef _FWLOAD_DRV_H
#define _FWLOAD_DRV_H

#include <linux/module.h>
#include <linux/mutex.h>

struct image
{
	struct list_head list;

	char name[32];
	unsigned char *load_addr;

	phys_addr_t load_paddr;
	void *mcu_priv;

	/* image backup for hivernation */
	void *backup;
	unsigned int backup_size;
	struct mutex lock;
};

struct mcu_control;
struct mcu
{
	struct module *owner;
	const char *name;
	const char *hma_name;

	int (*init) (struct mcu*);
	void (*cleanup) (struct mcu*);
	int (*reset) (struct mcu*, int);
	int (*halt) (struct mcu*, int);
	int (*uart) (struct mcu*, int);
	int (*jtag) (struct mcu*, int);

	struct dev_pm_ops *pm;
	int (*suspend) (struct mcu*);
	int (*resume) (struct mcu*);
	int (*freeze) (struct mcu*);
	int (*thaw) (struct mcu*);
	int (*restore) (struct mcu*);

	int (*prepare_run) (struct mcu *m);
	int (*copy_to_ddr) (struct mcu *m, struct image *img);

	volatile unsigned int *control_register;
	int control_register_size;

	struct list_head images;

	struct mcu_control *control;
};

void fwload_free_image (struct mcu *m, struct image *r);
void fwload_free_image2 (const char *mcu_name, struct image *r);
void fwload_free_imagen (struct mcu *m, const char *img_name);
void fwload_free_imagen2 (const char *mcu_name, const char *img_name);

int fwload_backup_image (struct mcu *m, const char *img_name, const void *data, int size);
int fwload_backup_image2 (const char *mcu_name, const char *img_name, const void *data, int size);
int fwload_backup_image2_user (const char *mcu_name, const char *img_name, const void *data, int size);

struct image *fwload_search_image (struct mcu *m, const char *img_name);
struct image *fwload_search_image2(const char *mcu_name, const char *img_name);
int fwload_copy_to_ddr (struct mcu *m, struct image *r);
int fwload_copy_to_ddr2 (const char *mcu_name, struct image *r);

int fwload_register (struct mcu *m);

/* used at struct mcu::pm member functions */
struct mcu *fwload_dev_to_mcu (struct device *dev);

#endif
