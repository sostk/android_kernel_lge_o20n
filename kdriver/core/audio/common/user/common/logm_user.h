#ifndef _AUDIO_LOGM_USER_H_
#define _AUDIO_LOGM_USER_H_

#include <stdio.h>

#include "logm.h"

#define log_backtrace()                 do{}while(0)

extern int logm_message (const char *format, ...);

int logm_message_default (const char *format, va_list ap);
int logm_message_defaultf (const char *format, ...);

typedef int (*logm_message_hook_func_t) (void *arg, char *str);
logm_message_hook_func_t logm_message_hook (logm_message_hook_func_t func, void *arg);

#endif
