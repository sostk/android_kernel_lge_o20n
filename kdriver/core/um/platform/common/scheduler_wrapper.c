#include "scheduler_wrapper.h"
#include "adec_scheduler.h"

#define MAX_MODULE_QUEUE_SIZE   64

typedef struct _ScheduleModuleQueueEntry
{
    ADEC_MODULE_ID mod_id;
} ScheduleModuleQueueEntry;

ScheduleModuleQueueEntry _gSchedModuleQueue[MAX_MODULE_QUEUE_SIZE] ADEC_SECT_DRAM_BSS;
int _gSchedModuleQueueLength ADEC_SECT_DRAM_BSS;
int _gSchedModuleQueueBegin ADEC_SECT_DRAM_BSS;
int _gSchedModuleQueueEnd ADEC_SECT_DRAM_BSS;

void ScheduledModule_Add (ADEC_MODULE_ID _mod_id)
{
}

void ScheduledModule_RunQueue (void *_pparam, int _iparam, JobHandle _handle)
{
}

void ScheduledModule_Set (ScheduledModule * _sch, AdecModule * _module, int _period,
    int _under_period, int _under_max)
{
}

void ScheduledModule_Run (void *_pparam, int _iparam, JobHandle _handle)
{
}

unsigned int ScheduledModule_GetGstc (void *_not_used)
{
    return -1;
}
