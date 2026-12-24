
#define _GNU_SOURCE
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>

#include "common/logm_user.h"
#include "logm.h"

logm_define (audlog, log_level_noti);

// for nice function name printing
static int audlog (const char *format, va_list ap)
{
    return logmm_vprintl (&logmm_module_audlog, log_level_noti, __func__, __LINE__, format, ap);
}

int logm_message_default (const char *format, va_list ap)
{
    return audlog (format, ap);
}

int logm_message_defaultf (const char *format, ...)
{
    int ret;
    va_list ap;

    va_start (ap, format);
    ret = audlog (format, ap);
    va_end (ap);

    return ret;
}

static logm_message_hook_func_t message_hook;
static void *message_hook_arg;
static pthread_mutex_t hook_lock = PTHREAD_MUTEX_INITIALIZER;

/* hooking 이 두번 연달아 하고 원래 값으로 복구할때 원래 값으로 복구되지 않는
 * 문제가 있을 수 있다.
 *
 * hooking 을 두 모듈에서 하지 않도록, 만약 그렇다면 원래 값에 대한 복구 순서가
 * 잘 지켜지도록 해야 한다.
 */
logm_message_hook_func_t logm_message_hook (logm_message_hook_func_t new_handler, void *arg)
{
    logm_message_hook_func_t old_handler;

    pthread_mutex_lock (&hook_lock);
    old_handler = message_hook;
    message_hook = new_handler;
    message_hook_arg = arg;
    pthread_mutex_unlock (&hook_lock);

    return old_handler;
}

int logm_message (const char *format, ...)
{
    va_list ap;
    int ret;

    va_start (ap, format);
    if (!message_hook)
        ret = logm_message_default (format, ap);
    else
    {
        pthread_mutex_lock (&hook_lock);
        if (!message_hook)
            ret = logm_message_default (format, ap);
        else
        {
            char *str;

            ret = vasprintf (&str, format, ap);
            if (ret < 0)
                fprintf (stderr, "%s.%d: error. %s\n", __func__, __LINE__, strerror (errno));
            else
            {
                ret = message_hook (message_hook_arg, str);
            }
        }
        pthread_mutex_unlock (&hook_lock);
    }
    va_end (ap);

    return ret;
}
