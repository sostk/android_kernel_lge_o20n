#ifndef _COMMON_AUD_CONFIG_H_
#define _COMMON_AUD_CONFIG_H_

#ifndef CODE_USER
#define CODE_USER       1
#define CODE_KERNEL     2
#define CODE_DSP        3
#endif

#ifndef ADEC_OPT_CODE
/* get build dependent configurations */
#include "common/aud_config_build.h"
#endif

#endif
