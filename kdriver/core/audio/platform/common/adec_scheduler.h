#ifndef __ADEC_SECHEDULER_H__
#define __ADEC_SECHEDULER_H__

typedef void* JobHandle;
typedef struct _JobSpec JobSpec;
typedef unsigned int (*PFN_GetClock)(void *_param);
typedef void (*PFN_DoJob)(void *_pparam, int _iparam, JobHandle _handle);

struct _JobSpec{
    void           *policy;
    JobSpec        *next;
    JobSpec        *prev;
    PFN_DoJob       job_func;
    void           *job_pparam;
    int             job_iparam;
    unsigned int    period;
    int             runnig_flag;
    unsigned int    tag;
};

typedef struct _JobInfo{
    unsigned int    target_time;
    JobSpec        *job_spec;
}JobInfo;

typedef struct _SchedulePolicy{
    unsigned char   job_max;
    unsigned char   job_cnt;
    unsigned short   threshold;
    void           *clock_param;
    PFN_GetClock    clock_func;
    JobInfo        *job_queue;
    JobSpec        *head;
    JobSpec        *tail;
}SchedulePolicy;

int Scheduler_InitPolicy(SchedulePolicy *_policy,
                         PFN_GetClock _clock_func,
                         void *_clock_param,
                         JobInfo _job_array[],
                         unsigned int _job_array_length);
JobHandle Scheduler_AddJob(SchedulePolicy *_policy,
                           PFN_DoJob _job,
                           void *_pparam,
                           int _iparam,
                           unsigned int _offset,
                           unsigned int _period);
int Scheduler_CancelJob(JobHandle _job);
// @return Previous period
unsigned int Scheduler_SetPeriod(JobHandle _job, unsigned int _period);
unsigned int Scheduler_GetPeriod(JobHandle _job);
int Scheduler_ClearPolicy(SchedulePolicy *_policy);
/**
 * @return Smaller than 0 : error code.
 *         Otherwise : Number of jobs, have been executed.
 */
int Scheduler_Run(SchedulePolicy *_policy);

#endif
