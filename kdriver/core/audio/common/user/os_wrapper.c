
#include <sys/prctl.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <errno.h>

#include "os/wrapper.h"

#include "logm.h"

logm_define (oswrap, log_level_noti);

#define trace(fmt,args...)      logm_trace(oswrap,fmt,##args)
#define debug(fmt,args...)      logm_debug(oswrap,fmt,##args)
#define info(fmt,args...)       logm_info(oswrap,fmt,##args)
#define noti(fmt,args...)       logm_noti(oswrap,fmt,##args)
#define warn(fmt,args...)       logm_warning(oswrap,fmt,##args)
#define error(fmt,args...)      logm_error(oswrap,fmt,##args)

struct aud_thread
{
    pthread_t thread;
    int (*func) (void *arg);
    void *arg;
    char name[0];
};

/* returns in nano-second */
unsigned long long aud_thread_cycle (void)
{
    struct timespec ts = { };
    clockid_t cid;
    int ret;

    ret = pthread_getcpuclockid (pthread_self (), &cid);
    if (ret < 0)
    {
        error ("cannot get cpuclockid. %d(%s)\n", ret, strerror (ret));
        return 0;
    }

    if (clock_gettime (cid, &ts) < 0)
    {
        error ("cannot get time. %d(%s)\n", errno, strerror (errno));
        return 0;
    }

    return 1000000000ULL * ts.tv_sec + ts.tv_nsec;
}

static void *run_thread (void *arg)
{
    aud_thread_t *t = arg;

    prctl (PR_SET_NAME, t->name, NULL, NULL, NULL);
    t->func (t->arg);

    return NULL;
}

aud_thread_t *aud_thread_create (const char *name,
    int stack_size, int priority, int (*func) (void *arg), void *arg)
{
    aud_thread_t *t;

    t = calloc (1, sizeof (*t) + strlen (name) + 1);
    if (!t)
    {
        error ("no mem\n");
        return NULL;
    }

    strcpy (t->name, name);
    t->func = func;
    t->arg = arg;

    pthread_create (&t->thread, NULL, run_thread, t);

    return t;
}

int aud_thread_destroy (aud_thread_t * t)
{
    pthread_join (t->thread, NULL);
    free (t);

    return 0;
}

int aud_cond_wait_timeout (aud_cond_t * x, aud_mutex_t * m, unsigned long timeout_us)
{
    int ret = 0;                /* return 0 :success, 1: timeout */
    struct timeval cur;
    struct timespec ts;

    gettimeofday (&cur, NULL);
    ts.tv_sec = cur.tv_sec;
    ts.tv_nsec = (cur.tv_usec + timeout_us) * 1000;
    ret = pthread_cond_timedwait (&x->cond, &m->mutex, &ts);
// [TODO] return value should be match with func in xos_wraaper.c

    return ret;
}
