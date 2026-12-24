#ifndef _MODULE_MLOG_H_
#define _MODULE_MLOG_H_

#include <stdarg.h>

#include "common/log.h"

struct aud_module;

extern int aud_module_vprint (struct aud_module *m, enum log_level l, const char *func, int line, const char *fmt, va_list args);
extern int aud_module_print (struct aud_module *m, enum log_level l, const char *func, int line, const char *fmt, ...);

/* user library doesnot have the function */
#include "common/aud_config.h"
#if (ADEC_OPT_CODE == CODE_USER)
static inline int logmm_printlm (const char *name, enum log_level l,
    const char *func, int line, const char *format, ...)
{
    return 0;
}
#endif

#define logp_print(p,l,f,args...) \
    do \
    { \
        if (p->module.log_mask&(1<<(l))) \
            logmm_printlm (p->module.name, (l), __func__, __LINE__, f, ##args); \
    } \
    while (0)

#define logp_error(p,f,args...) logp_print((p),log_level_error,f,##args)
#define logp_warn(p,f,args...)  logp_print((p),log_level_warning,f,##args)
#define logp_noti(p,f,args...)  logp_print((p),log_level_noti,f,##args)
#define logp_info(p,f,args...)  logp_print((p),log_level_info,f,##args)
#define logp_debug(p,f,args...) logp_print((p),log_level_debug,f,##args)
#define logp_trace(p,f,args...) logp_print((p),log_level_trace,f,##args)

#endif
