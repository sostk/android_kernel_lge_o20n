#ifndef __SCHEDULER_WRAPPER_H__
#define __SCHEDULER_WRAPPER_H__

#include "module/adec_module.h"
#include "adec_scheduler.h"

typedef enum _MODULE_PERIOD{
    MODULE_PERIOD_NORMAL,
    MODULE_PERIOD_UNDERFLOW,
    MODULE_PERIOD_WAIT,
}MODULE_PERIOD;

typedef struct _ScheduledModule{
    AdecModule *module;
    int normal_period;
    int underflow_period;
    int underflow_check_max;
    int no_current_preiod;
    MODULE_PERIOD cur_state;
}ScheduledModule;

#ifdef ADEC_OPT_BUF_USE_EVT
extern void ScheduledModule_Add(ADEC_MODULE_ID _mod_id);
extern void ScheduledModule_RunQueue(void *_pparam, int _iparam, JobHandle _handle);
#endif

extern void ScheduledModule_Set(ScheduledModule *_sch, AdecModule *_module, int _period, int _under_period, int _under_max);
extern void ScheduledModule_Run(void *_pparam, int _iparam, JobHandle _handle);
extern unsigned int ScheduledModule_GetGstc(void *_not_used);

#endif
