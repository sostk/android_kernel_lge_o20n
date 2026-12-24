/*
 * Copyright (c) 2017 by SIC Lab. LG Electronics Inc.
 *
 * This program or software including the accompanying associated documentation
 * (“Software”) is the proprietary software of LG Electronics Inc. and or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate written license agreement between you
 * and LG Electronics Inc. (“Authorized License”). Except as set forth in an
 * Authorized License, LG Electronics Inc. grants no license (express or implied),
 * rights to use, or waiver of any kind with respect to the Software, and LG
 * Electronics Inc. expressly reserves all rights in and to the Software and all
 * intellectual property therein. If you have no Authorized License, then you have
 * no rights to use the Software in any ways, and should immediately notify LG
 * Electronics Inc. and discontinue all use of the Software.
 *
 * Alternatively, this file may be used under the terms of the GNU
 * General Public License version 2.0 as published by the Free Software
 * Foundation and appearing in the file LICENSE.GPL included in the
 * packaging of this file.  Please review the following information to
 * ensure the GNU General Public License version 2.0 requirements will be
 * met: https://www.gnu.org/licenses/old-licenses/gpl-2.0.html
 */

#ifndef __OS_WRAPPER_H__
#define __OS_WRAPPER_H__

#include <pthread.h>
#include <sched.h>
#include <unistd.h>

/* SPINLOCK */
typedef struct aud_spinlock
{
    pthread_mutex_t mutex;
} aud_spinlock_t;

#define AUD_SPINLOCK_INITIALIZER(s)     AUD_MUTEX_INITIALIZER(s)

#define aud_spin_init(s)        aud_mutex_init(s)
#define aud_spin_lock_irqsave(s) aud_mutex_lock(s)
#define aud_spin_unlock_irqrestore(s) aud_mutex_unlock(s)

/* MUTEX */
typedef struct aud_mutex
{
    pthread_mutex_t mutex;
} aud_mutex_t;

#define AUD_MUTEX_INITIALIZER(m) \
{ \
    .mutex = PTHREAD_MUTEX_INITIALIZER, \
};

#define aud_mutex_init(m)       pthread_mutex_init(&(m)->mutex, NULL)
#define aud_mutex_lock(m)       pthread_mutex_lock(&(m)->mutex)
#define aud_mutex_unlock(m)     pthread_mutex_unlock(&(m)->mutex)

/* COND */
typedef struct aud_cond
{
    pthread_cond_t cond;
} aud_cond_t;

#define aud_cond_init(c)        pthread_cond_init(&(c)->cond,NULL)
#define aud_cond_wait(c,m)      pthread_cond_wait(&(c)->cond,&(m)->mutex)
#define aud_cond_signal(c)      pthread_cond_signal(&(c)->cond)
int aud_cond_wait_timeout(aud_cond_t * x,
                          aud_mutex_t * m,
                          unsigned long timeout_us);

#define MAIN_THREAD_PRIORITY    0
#define THREAD_HIGH_PRIORITY    5

typedef struct aud_thread aud_thread_t;
aud_thread_t *aud_thread_create(const char *name,
                                int stack_size,
                                int priority,
                                int (*func)(void *param),
                                void *param);
int aud_thread_destroy(aud_thread_t *thread);
static inline void aud_thread_msleep (unsigned int msecs)
{
    usleep (msecs*1000);
}
static inline void aud_thread_usleep (unsigned int usecs)
{
    usleep (usecs);
}
static inline void aud_thread_yield (void)
{
    sched_yield ();
}

extern unsigned long long aud_thread_cycle (void);

#define aud_thread_get_priority()       (0)
#define aud_thread_set_priority(pri)    do{}while(0)

#endif

