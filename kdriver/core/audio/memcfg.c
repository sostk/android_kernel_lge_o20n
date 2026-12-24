
#include <linux/kernel.h>

#include "audio_cfg.h"

/* this file will be included in kdrv_xxxx.ko, not in audio.ko */

LX_AUD_MEM_CFG_S_T gMemCfgAud[] = {
    /* *INDENT-OFF* */
#if defined(CHIP_NAME_o20)
    // for O20 (MS12 1.3)
    {
        .se_memory_name = "aud_se",         /* audio sound engine parameter memory */
        .se_memory_size = 0x001D0000,

        .hma_memory_name = "aud_hma",
        .hma_memory_size = 0x2420000,
    },
    // for O20 (MS12 2.0)
    {
        .se_memory_name = "aud_se",         /* audio sound engine parameter memory */
        .se_memory_size = 0x000C0000,       /* 0.75 MB for sound engine */

        .hma_memory_name = "aud_hma",
        .hma_memory_size = 0x2940000,       /* 41.25 MB for hma */
    },
#elif defined(CHIP_NAME_e60)
    // for E60 (MS12 1.3)
    {
        .se_memory_name = "aud_se",         /* audio sound engine parameter memory */
        .se_memory_size = 0x001D0000,

        .hma_memory_name = "aud_hma",
        .hma_memory_size = 0x2420000,
    },
    // for E60 (MS12 2.0)
    {
        .se_memory_name = "aud_se",         /* audio sound engine parameter memory */
        .se_memory_size = 0x000C0000,       /* 0.75 MB for sound engine */

        .hma_memory_name = "aud_hma",
        .hma_memory_size = 0x2940000,       /* 41.25 MB for hma */
    },
#else
#error unknown chip name
#endif
    /* *INDENT-ON* */
};

EXPORT_SYMBOL (gMemCfgAud);
