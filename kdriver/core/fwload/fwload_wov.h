#ifndef _FWLOAD_WOV_H_
#define _FWLOAD_WOV_H_

#include <linux/kernel.h>

struct fwload_wov_mic_tuning_data {
    unsigned int highpass_filter_on_off;
    unsigned int highpass_filter_coeff;
    unsigned int gain_soft_mute;
    unsigned int gain_sinc_shift;
    unsigned int s_cycles;
    unsigned int pdm_data_valid_delay;
};

struct fwload_wov_image_info {
    phys_addr_t  phys_addr;
    void *       virt_addr;
    unsigned int size;
};

int fwload_wov_set_mic_tuning_data (struct fwload_wov_mic_tuning_data *data);
int fwload_wov_get_image_info (const char *name, struct fwload_wov_image_info *info);
int fwload_wov_free_image(const char *name);

typedef uint32_t lgwovbus_addr_t;
lgwovbus_addr_t fwloadwov_wovbus_addr (phys_addr_t address);

#endif
