
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include <sys/mman.h>
#include <poll.h>
#include <stdbool.h>
#include <assert.h>

#include "imc/adec_imc.h"
#include "imc/adec_imc_cmd.h"
#include "imc/aimc.h"
#include "imc/aimc_internal.h"
#include "module/adec_module.h"
#include "os/wrapper.h"
#include "ipc/adec_ipc.h"
#include "audio_uimc.h"
#include "autils.h"
#include "aipc.h"
#include "acontroller.h"
#include "adebug.h"

#include "common/log.h"

#define IPC_MIN_PARAM_LENGTH    256
#define IPC_MAX_PARAM_LENGTH    (IPC_MIN_PARAM_LENGTH*10)

logm_define (aud, log_level_noti);
logm_define (aimc, log_level_noti);

#define trace(fmt,args...)      logm_trace(aimc,fmt,##args)
#define debug(fmt,args...)      logm_debug(aimc,fmt,##args)
#define info(fmt,args...)       logm_info(aimc,fmt,##args)
#define noti(fmt,args...)       logm_noti(aimc,fmt,##args)
#define warn(fmt,args...)       logm_warning(aimc,fmt,##args)
#define error(fmt,args...)      logm_error(aimc,fmt,##args)

/* command handler */
struct command_handler
{
    struct link list;

    unsigned int target;
    int (*handler) (void *arg, unsigned int cmd, void *param, unsigned int param_size);
    void *arg;
    int old;
};

struct aimc_event
{
    struct aimc *imc;
    struct link list;

    unsigned int action_id;
    unsigned int count;

    int (*handler) (void *arg, void *param, unsigned int param_size);
    void *handler_arg;
    unsigned int event;
    unsigned int target;
    int repeat;
};

struct aimc
{
    int fd;
    char name[16];
    unsigned int processor_id;
    struct aud_mutex lock;
    struct _ImcInfo imc_info;

    volatile int running_handler;
    aud_thread_t *handler_thread;
    int handler_pipe[2];
    pthread_cond_t handler_sync_cond;
    pthread_mutex_t handler_sync_lock;

    IpcHeader *ipc_header;
    uint32_t ipc_param_length;

    struct link command_list;
    struct aud_mutex command_lock;
    bool command_need_response;
    ImcResponseParameter command_response;

    struct link event_list;

    struct aipc *aipc;
    struct adebug *adbg;

    pthread_mutex_t imc_process_lock;
};


#define container_of(type,member,ptr) (type*)(((long)(ptr))-(long)(&((type *)(0))->member))

static int aimc__sync (void *arg, int cfd, const char *cmd_name, int nargs,
    struct aipc_ipc_arg *args)
{
    info ("sync..\n");
    return 0;
}

static int aimc__ipc_send (void *arg, int cfd, const char *cmd_name, int nargs,
    struct aipc_ipc_arg *args)
{
    struct aimc *imc = arg;
    int param_length;
    struct _IpcHeader *header;

    param_length = args[0].i - sizeof (*header);
    header = args[1].m;

    pthread_mutex_lock (&imc->imc_process_lock);
    debug ("process imc header.. param_length %d\n", param_length);
    IMC_ProcessHeader (&imc->imc_info, header);
    debug ("process imc header done.\n");
    pthread_mutex_unlock (&imc->imc_process_lock);

    return 0;
}

struct aimc *aimc_create (void)
{
    static int use_aipc = -1;

    int rc;
    struct aimc *imc;

    imc = calloc (1, sizeof (*imc));
    if (!imc)
    {
        error ("no mem\n");
        return NULL;
    }

    imc->fd = open ("/dev/lg/audio_uimc", O_RDWR);
    if (imc->fd < 0)
        imc->fd = open ("/dev/audio_uimc", O_RDWR);
    if (imc->fd < 0)
    {
        error ("cannot open audio_uimc. %s\n", strerror (errno));
        goto failed;
    }

    aud_mutex_init (&imc->lock);
    aud_mutex_init (&imc->command_lock);

    link_init (&imc->command_list);
    link_init (&imc->event_list);

    imc->ipc_param_length = IPC_MIN_PARAM_LENGTH;
    imc->ipc_header = calloc (sizeof (*imc->ipc_header) + imc->ipc_param_length, 1);
    if (!imc->ipc_header)
    {
        error ("no mem\n");
        goto failed;
    }

    if (use_aipc < 0)
        use_aipc = autil_option_int ("aimc_use_aipc", 0);
    if (use_aipc)
    {
        imc->aipc = aipc_create ();
        if (!imc->aipc)
        {
            error ("no aipc\n");
            goto failed;
        }
        imc->processor_id = aipc_get_proc_id (imc->aipc);

        pthread_mutex_init (&imc->imc_process_lock, NULL);

        aipc_register_command (imc->aipc, "aimc__sync", aimc__sync, imc);
        aipc_register_command (imc->aipc, "aimc__ipc_send", aimc__ipc_send, imc);

        imc->adbg = adebug_create (imc->aipc);
        if (!imc->adbg)
        {
            error ("no adebug\n");
            goto failed;
        }
    }
    else
    {
        struct auimc_info info;

        rc = ioctl (imc->fd, AUIMC_IO_GET_INFO, &info);
        if (rc < 0)
        {
            error ("AUIMC_IO_GET_INFO - %s\n", strerror (errno));
            goto failed;
        }
        imc->processor_id = info.proc_id;
    }

    snprintf (imc->name, sizeof (imc->name), "aimc_%d", imc->processor_id);

    IMC_Init (&imc->imc_info, imc->processor_id);
    IMC_SetLocalImc (&imc->imc_info);

    return imc;

  failed:
    if (imc->aipc)
        aipc_destroy (imc->aipc);
    if (imc->adbg)
        adebug_destroy (imc->adbg);
    if (imc->ipc_header)
        free (imc->ipc_header);
    if (imc->fd > 0)
        close (imc->fd);
    free (imc);

    return NULL;
}

void aimc_finalize (struct aimc *imc)
{
    // TODO: cancel event & command

    aimc_handler_destory (imc);

    if (imc->aipc)
        aipc_destroy (imc->aipc);
    if (imc->adbg)
        adebug_destroy (imc->adbg);
    free (imc->ipc_header);
    close (imc->fd);
    free (imc);
}

static int handler_thread (void *arg)
{
    struct aimc *imc = arg;
    struct pollfd *pfds = NULL;
    int pfds_allocated = 0;
    int timeout = -1;

    while (imc->running_handler)
    {
        int ret;
        int nfds;

        nfds = 2;
        if (imc->aipc)
            nfds += aipc_get_pollfd (imc->aipc, NULL);

        if (pfds_allocated < nfds)
        {
            pfds = realloc (pfds, sizeof (pfds[0]) * nfds);
            assert (pfds != NULL);

            pfds_allocated = nfds;
        }
        pfds[0].fd = imc->handler_pipe[0];
        pfds[0].events = POLLIN;
        pfds[1].fd = imc->fd;
        pfds[1].events = POLLIN;
        if (imc->aipc)
            aipc_get_pollfd (imc->aipc, &pfds[2]);

        ret = poll (pfds, nfds, timeout);
        if (ret < 0)
        {
            error ("poll error\n");
            break;
        }
        else if (ret == 0)
        {
            timeout = -1;
            debug ("sync done..\n");
            pthread_mutex_lock (&imc->handler_sync_lock);
            pthread_cond_broadcast (&imc->handler_sync_cond);
            pthread_mutex_unlock (&imc->handler_sync_lock);
        }
        else
        {
            if (pfds[0].revents & POLLIN)
            {
                char buf[32] = { };

                buf[0] = 0;
                read (imc->handler_pipe[0], buf, sizeof (buf));
                buf[sizeof (buf) - 1] = 0;
                debug ("got command \"%s\"\n", buf);

                if (!strcmp (buf, "sync"))
                {
                    debug ("sync start..\n");
                    /* uimc 등에 pending 된 모든 ipc 를 처리하고 sync 동작을
                     * 끝낸다.
                     *
                     * timeout 을 0으로 설정하고 다른 ipc 를 모두 처리한 다음
                     * 더이상 처리할 ipc 가 없을 때, poll() 의 return 값이 0일
                     * 때, sync 동작을 마친다. */
                    timeout = 0;
                }
            }

            if (pfds[1].revents & POLLIN)
            {
                ret = aimc_process (imc);
                if (ret)
                    break;
            }

            if (imc->aipc)
                aipc_handle_pollfd (imc->aipc, &pfds[2]);
        }
    }

    if (pfds)
        free (pfds);

    return 0;
}

int aimc_handler_create (struct aimc *imc)
{
    if (imc->handler_thread)
    {
        error ("already created\n");
        return -1;
    }

    imc->running_handler = 1;
    if (pipe (imc->handler_pipe) < 0)
    {
        error ("no pipe. %s\n", strerror (errno));
        return -1;
    }
    pthread_cond_init (&imc->handler_sync_cond, NULL);
    pthread_mutex_init (&imc->handler_sync_lock, NULL);
    imc->handler_thread = aud_thread_create (imc->name, 32 * 1024, MAIN_THREAD_PRIORITY,
        handler_thread, imc);
    if (!imc->handler_thread)
    {
        error ("can't create handler thread\n");
        return -1;
    }

    return 0;
}

/* deprecated */
int aimc_create_handler (struct aimc *imc)
{
    return aimc_handler_create (imc);
}

int aimc_handler_sync (struct aimc *imc)
{
    pthread_mutex_lock (&imc->handler_sync_lock);
    debug ("sync handler.\n");
    write (imc->handler_pipe[1], "sync", 4);
    pthread_cond_wait (&imc->handler_sync_cond, &imc->handler_sync_lock);
    debug ("sync done.\n");
    pthread_mutex_unlock (&imc->handler_sync_lock);

    return 0;
}

void aimc_handler_destory (struct aimc *imc)
{
    if (imc->handler_thread)
    {
        imc->running_handler = 0;
        write (imc->handler_pipe[1], "wakeup", 6);

        aud_thread_destroy (imc->handler_thread);
        close (imc->handler_pipe[0]);
        close (imc->handler_pipe[1]);

        imc->handler_thread = NULL;
    }
}

void aimc_handler_wait (struct aimc *imc)
{
    if (imc->handler_thread && imc->running_handler)
    {
        aud_thread_destroy (imc->handler_thread);
    }
}

/* deprecated */
void aimc_destroy_handler (struct aimc *imc)
{
    aimc_handler_destory (imc);
}

unsigned int aimc_get_processor_id (struct aimc *imc)
{
    return imc->processor_id;
}

int aimc_ipc_header_get (struct _ImcInfo *imc_info,
    unsigned int processor_from, struct _IpcHeader **ipc_header)
{
    /* Is it necessary ? */
    return 0;
}

int aimc_ipc_header_done (struct _ImcInfo *imc_info, unsigned int processor_from)
{
    /* Is it necessary ? */
    return 0;
}

int aimc_process (struct aimc *imc)
{
    int rc;
    struct auimc_ipc_header aipc = { };

    /* support multithread ? */

    aipc.timeout = 0;           /* no wait */
    while (1)
    {
        aipc.param_length = imc->ipc_param_length;
        aipc.header = imc->ipc_header;

        rc = ioctl (imc->fd, AUIMC_IO_IPC_READ, &aipc);
        if (rc < 0)
        {
            error ("AUIMC_IO_IPC_READ - %s\n", strerror (errno));
            return rc;
        }
        else if (rc > 0)
        {
            pthread_mutex_lock (&imc->imc_process_lock);
            IMC_ProcessHeader (&imc->imc_info, aipc.header);
            pthread_mutex_unlock (&imc->imc_process_lock);
            break;
        }
        else if (rc == 0)       /* need more param_length */
        {
            if (imc->ipc_param_length >= IPC_MAX_PARAM_LENGTH)
            {
                error ("ipc_param_length over max(%d)\n", imc->ipc_param_length);
                return -1;
            }

            imc->ipc_param_length += IPC_MIN_PARAM_LENGTH;
            free (imc->ipc_header);
            imc->ipc_header = calloc (sizeof (*imc->ipc_header) + imc->ipc_param_length, 1);
            if (!imc->ipc_header)
            {
                error ("no mem\n");
                return -1;
            }
        }
    }

    return 0;
}

int aimc_send_command (struct aimc *imc,
    unsigned int cmd, unsigned int source, unsigned int target,
    void *param, unsigned int param_size)
{
    ImcCommandParameter imcParam = { 0, };
    ADEC_RESULT res;
    unsigned int response_id = 0;

    imcParam.cmd = cmd;
    imcParam.callback = NULL;
    imcParam.callbackParam = NULL;
    imcParam.param = param;
    imcParam.paramLength = param_size;
    imcParam.requestInterrupt = IMC_INTERRUPT_NOT_REQUIRED;
    imcParam.requestResponse = IMC_RESPONSE_NOT_REQUIRED;
    imcParam.source = source;
    imcParam.target = target;

    res = IMC_SendCommand (&imc->imc_info, &imcParam, &response_id);

    return -res;
}

int aimc_send_command_sync (struct aimc *imc,
    unsigned int cmd, unsigned int source, unsigned int target,
    void *param, unsigned int param_size)
{
// TODO:
    return 0;
}

int aimc_set_property (struct aimc *imc, unsigned int target, char *prop_fmt, ...)
{
    ImcCmdSetProp *param;
    int len;
    va_list ap;

    va_start (ap, prop_fmt);
    len = vsnprintf (NULL, 0, prop_fmt, ap);
    va_end (ap);

    param = malloc (sizeof (*param) + len + 1);
    if (!param)
    {
        error ("no mem. %s\n", prop_fmt);
        return -1;
    }

    param->len = len;

    va_start (ap, prop_fmt);
    vsnprintf (param->str, len + 1, prop_fmt, ap);
    va_end (ap);

    info ("'%08x' len %d, prop '%s'\n", target, len, param->str);
    aimc_send_command (imc, ADEC_CMD_SET_PROP, 0, target, param, sizeof (*param) + len + 1);

    free (param);
    return 0;
}

int aimc_add_processor (struct aimc *imc)
{
    return 0;
}

int aimc_add_port_buf_def (struct aimc *imc, const char *name, int def_num, int max_num_au,
    int max_access_size)
{
    int ret;

    if (imc->aipc)
    {
        int call_ret = 0;

        ret = aipc_call (imc->aipc, 0, &call_ret, "acont_add_port_buf_def",
            ipc_argtype_str, name,
            ipc_argtype_int, def_num,
            ipc_argtype_int, max_num_au, ipc_argtype_int, max_access_size, 0);
        if (ret < 0)
            return ret;
        return call_ret;
    }
    else
    {
        struct auimc_implement_port_buf_def implportbufdef = { };

        strncpy (implportbufdef.name, name, sizeof (implportbufdef.name) - 1);
        implportbufdef.name[sizeof (implportbufdef.name) - 1] = 0;
        implportbufdef.def_num = def_num;
        implportbufdef.max_num_au = max_num_au;
        implportbufdef.max_access_size = max_access_size;

        ret = ioctl (imc->fd, AUIMC_IO_ADD_IMPL_PORT_BUF_DEF, &implportbufdef);
        if (ret < 0)
            error ("AUIMC_IO_ADD_IMPL_PORT_BUF_DEF - %s\n", strerror (errno));
        return ret;
    }
}

int aimc_add_implement (struct aimc *imc, const char *name, unsigned int rank)
{
    int ret;

    if (imc->aipc)
    {
        int call_ret = 0;

        ret = aipc_call (imc->aipc, 0, &call_ret, "acont_add_implement",
            ipc_argtype_str, name, ipc_argtype_int, rank, 0);
        if (ret < 0)
            return ret;
        return call_ret;
    }
    else
    {
        struct auimc_implement implement;

        strncpy (implement.name, name, sizeof (implement.name));
        implement.name[sizeof (implement.name) - 1] = 0;
        implement.rank = rank;

        ret = ioctl (imc->fd, AUIMC_IO_ADD_IMPL, &implement);
        if (ret < 0)
            error ("AUIMC_IO_ADD_IMPL - %s\n", strerror (errno));

        return ret;
    }
}

int aimc_add_processor_done (struct aimc *imc)
{
    if (imc->aipc)
    {
        int call_ret = 0;
        int ret;

        ret = aipc_call (imc->aipc, 0, &call_ret, "aimc__sync", 0);
        if (ret < 0)
            return ret;
        return 0;
    }

    return 0;
}

int aimc_ipc_send (struct _ImcInfo *imc_info, unsigned int target_processor,
    struct _IpcHeader *ipc_header, void *param)
{
    int ret;
    IpcHeader *h;
    struct aimc *imc = container_of (struct aimc, imc_info, imc_info);

    h = malloc (sizeof (*h) + ipc_header->paramLength);
    if (!h)
    {
        error ("no mem\n");
        return -1;
    }

    memcpy (h, ipc_header, sizeof (*h));
    if (ipc_header->paramLength)
        memcpy (h->param, param, ipc_header->paramLength);

    if (imc->aipc && target_processor >= ADEC_CORE_MAX)
    {
        int call_ret = 0;

        ret = aipc_call (imc->aipc, target_processor, &call_ret, "aimc__ipc_send",
            ipc_argtype_int, ipc_header->paramLength,
            ipc_argtype_mem, h, sizeof (*h) + ipc_header->paramLength, 0);
        if (ret < 0 || call_ret < 0)
            error ("aipc_call() failed. %d, %d\n", ret, call_ret);
    }
    else
    {
        struct auimc_ipc_header aipc = { };

        aipc.timeout = 0;       /* not used */
        aipc.param_length = ipc_header->paramLength;
        aipc.header = h;

        ret = ioctl (imc->fd, AUIMC_IO_IPC_WRITE, &aipc);
        if (ret < 0)
            error ("AUIMC_IO_IPC_WRITE - %s\n", strerror (errno));
    }

    free (h);

    return ret;
}

/* event */
int aimc_raise_event (struct aimc *imc,
    unsigned int event, unsigned int source, void *param, unsigned int param_size)
{
    ADEC_RESULT res;
    ImcEventParameter p = { 0, };

    p.requestInterrupt = IMC_INTERRUPT_REQUIRED;
    p.param = param;
    p.paramLen = param_size;

    res = IMC_RaiseEvent (&imc->imc_info, event, source, &p);

    return -res;
}

static void event_handler (void *param, int param_size, void *arg)
{
    struct aimc_event *evt = arg;

    evt->count++;
    evt->handler (evt->handler_arg, param, param_size);
}

struct aimc_event *aimc_register_event (struct aimc *imc,
    unsigned int event, unsigned int target, int repeat,
    int (*handler) (void *arg, void *param, unsigned int param_size), void *handler_arg)
{
    ImcActionParameter action;
    unsigned int action_id;
    struct aimc_event *imc_evt;
    int rc;

    imc_evt = calloc (1, sizeof (*imc_evt));
    if (!imc_evt)
    {
        error ("no memory\n");
        return NULL;
    }

    action.actionType = IMC_ACTION_GET_CALLBACK;
    action.repeatType = repeat ? IMC_ACTION_REPEAT : IMC_ACTION_ONCE;
    action.target = 0;          /* is it necessary ???? */
    action.actionParam.notiParam.noti = event_handler;
    action.actionParam.notiParam.param = imc_evt;
    action.actionParam.notiParam.level = 1;
    rc = IMC_RegisterEvent (&imc->imc_info, event, target, &action_id, &action);
    if (rc != ADEC_ERR_NONE)
    {
        error ("IMC_RegisterEvent : [%d]\n", rc);
        free (imc_evt);
        return NULL;
    }

    imc_evt->imc = imc;
    imc_evt->action_id = action_id;
    imc_evt->handler = handler;
    imc_evt->handler_arg = handler_arg;
    imc_evt->event = event;
    imc_evt->target = target;
    imc_evt->repeat = repeat;

    aud_mutex_lock (&imc->lock);
    link_add_tail (&imc->event_list, &imc_evt->list);
    aud_mutex_unlock (&imc->lock);

    return imc_evt;
}

void aimc_cancel_event (struct aimc *imc, struct aimc_event *evt)
{
    int rc;

    rc = IMC_CancelEvent (&imc->imc_info, evt->event, evt->target, evt->action_id);
    if (rc != ADEC_ERR_NONE)
        error ("IMC_CancelEvent : [%d]\n", rc);

    aud_mutex_lock (&imc->lock);
    link_del (&evt->list);
    aud_mutex_unlock (&imc->lock);

    free (imc);
}


struct aimc_event *aimc_register_named_event (struct aimc *imc,
    const char *event_name, unsigned int target, int repeat,
    int (*handler) (void *arg, void *param, unsigned int param_size), void *handler_arg)
{
    struct aimc_event *evt;

    evt = calloc (1, sizeof (*evt));
    if (!evt)
    {
        error ("no mem\n");
        return NULL;
    }

    evt->event = IMC_RegisterNamedEvent (&imc->imc_info,
        event_name, target, !repeat, handler, handler_arg);
    if (!evt->event)
    {
        error ("cannot register event. %s\n", event_name);
        free (evt);
        return NULL;
    }

    return evt;
}

void aimc_unregister_named_event (struct aimc *imc, struct aimc_event *evt)
{
    IMC_UnregisterNamedEvent (&imc->imc_info, evt->event);
    free (evt);
}

void aimc_clear_named_event_on_uid (struct aimc *imc, unsigned int uid)
{
    IMC_UnregisterNamedEvent_onUID (&imc->imc_info, uid);
}

int aimc_raise_named_event (struct aimc *imc, unsigned int target,
    const char *name, void *param, unsigned int param_size)
{
    return IMC_RaiseNamedEvent (&imc->imc_info, target, name, param, param_size);
}


static int register_command_handler (struct aimc *imc, unsigned int target,
    int (*command_handler) (void *arg, unsigned int cmd, void *param, unsigned int param_size),
    void *command_handler_arg, int old)
{
    struct command_handler *new;
    int res = 0;
    int found = 0;

    aud_mutex_lock (&imc->command_lock);

    for_each_link_entry (new, &imc->command_list, list)
    {
        if (new->target == target)
        {
            found = 1;
            break;
        }
    }

    if (!found)
    {
        new = calloc (1, sizeof (*new));
        if (new)
        {
            new->target = target;
            new->old = old;

            link_add_tail (&imc->command_list, &new->list);
        }
    }

    if (new)
    {
        new->handler = command_handler;
        new->arg = command_handler_arg;
    }
    else
    {
        error ("Oops\n");
        res = -1;
    }
    aud_mutex_unlock (&imc->command_lock);

    return res;
}

int aimc_register_command_handler (struct aimc *imc, unsigned int target,
    int (*command_handler) (void *arg, unsigned int cmd, void *param, unsigned int param_size),
    void *command_handler_arg)
{
    return register_command_handler (imc, target, command_handler, command_handler_arg, 0);
}

void aimc_unregister_command_handler (struct aimc *imc, unsigned int target)
{
    struct command_handler *now;
    int found = 0;

    aud_mutex_lock (&imc->command_lock);

    for_each_link_entry (now, &imc->command_list, list)
    {
        if (now->target == target)
        {
            found = 1;
            link_del (&now->list);
            free (now);
            break;
        }
    }

    if (!found)
        error ("no such uid. %x\n", target);
    aud_mutex_unlock (&imc->command_lock);
}

int aimc__register_command_handler (struct _ImcInfo *imc_info, unsigned int target,
    int (*command_handler) (void *arg, unsigned int cmd, void *param, unsigned int param_size),
    void *command_handler_arg)
{
    return register_command_handler (container_of (struct aimc, imc_info, imc_info), target,
        command_handler, command_handler_arg, 1);
}

void aimc__unregister_command_handler (struct _ImcInfo *imc_info, unsigned int target)
{
    aimc_unregister_command_handler (container_of (struct aimc, imc_info, imc_info), target);
}

int aimc_dispatch_command (struct _ImcInfo *imc_info, unsigned int target,
    unsigned int cmd, void *param, unsigned int param_size,
    unsigned int sender, unsigned int message_id, unsigned int flags)
{
    struct aimc *imc = container_of (struct aimc, imc_info, imc_info);
    struct command_handler *now, handler;
    int res = 0;
    int found = 0;

    aud_mutex_lock (&imc->command_lock);
    for_each_link_entry (now, &imc->command_list, list)
    {
        if (now->target == target)
        {
            found = 1;
            handler = *now;
            break;
        }
    }
    aud_mutex_unlock (&imc->command_lock);

    if (found)
    {
        if (handler.old)
        {
            PFN_ImcCmdProc h;
            AdecModule *module;
            ImcSenderInfo sender_info = { };

            debug ("from %x to %x, cmd %x\n", sender, target, cmd);
            sender_info.module = sender;
            sender_info.id = message_id;
            if (flags & AIMC_DISPATCH_FLAG_REQUIRE_RESPONSE)
            {
                sender_info.requesetReponse = IMC_RESPONSE_REQUIRED;
                debug ("request response.\n");
            }

            h = (void *) handler.handler;
            module = handler.arg;

            if (module)
                aud_mutex_lock (&module->processing_lock);
            res = h (handler.arg, cmd, &sender_info, param, param_size);
            if (module)
                aud_mutex_unlock (&module->processing_lock);

            res = -res;
        }
        else
        {
            imc->command_need_response = false;
            if (flags & AIMC_DISPATCH_FLAG_REQUIRE_RESPONSE)
            {
                memset (&imc->command_response, 0, sizeof (imc->command_response));
                imc->command_response.target.module = sender;
                imc->command_response.target.core = imc->processor_id;
                imc->command_response.target.id = message_id;
                imc->command_response.sender = target;
                imc->command_response.requestInterrupt = IMC_INTERRUPT_REQUIRED;
                imc->command_response.cmd = cmd;

                imc->command_need_response = true;
            }

            res = handler.handler (handler.arg, cmd, param, param_size);
            if (imc->command_need_response)
            {
                imc->command_response.result = res;
                IMC_Response (imc_info, &imc->command_response);
            }
        }
    }
    else
    {
        error ("no handler for %x\n", target);
        res = -1;
    }

    return res;
}

int aimc_command_response (struct aimc *imc, int result, void *param, unsigned int param_size)
{
    if (!imc->command_need_response)
    {
        info ("command does not need response.\n");
        return 0;
    }

    imc->command_response.result = result;
    imc->command_response.param = param;
    imc->command_response.paramLen = param_size;

    IMC_Response (&imc->imc_info, &imc->command_response);

    imc->command_need_response = false;

    return 0;
}


void *aimc_mmap (struct aimc *imc, unsigned int offset, unsigned int size)
{
    void *a;

    a = mmap (0, size, PROT_READ | PROT_WRITE, MAP_SHARED, imc->fd, offset);
    if (a == MAP_FAILED)
    {
        error ("mmap failed - offset:0x%x size:%d\n", offset, size);
        return NULL;
    }

    return a;
}

void aimc_munmap (struct aimc *imc, unsigned int offset, void *addr, unsigned int size)
{
    if (UIMC_HMA_MMAP_OFFSET <= offset && offset < UIMC_VMALLOC_MMAP_OFFSET)
        ioctl (imc->fd, AUIMC_IO_MUNMAP, &offset);

    munmap (addr, size);
}

/* module control API */
unsigned int aimc_module_create (struct aimc *imc, const char *module_name, int preferred_processor)
{
    int ret;

    if (imc->aipc)
    {
        int call_ret = 0;

        ret = aipc_call (imc->aipc, 0, &call_ret, "acont_module_create",
            ipc_argtype_str, module_name, ipc_argtype_int, preferred_processor, 0);
        if (ret < 0)
            return 0;
        return call_ret;
    }
    else
    {
        struct auimc_module param = { };

        snprintf (param.name, sizeof (param.name), "%s", module_name);

        if (preferred_processor == 0)   /* current processor */
            param.preferred_processor = imc->processor_id;
        else
            param.preferred_processor = preferred_processor;

        ret = ioctl (imc->fd, AUIMC_IO_CREATE_MODULE, &param);
        if (ret < 0)
        {
            error ("AUIMC_IO_CREATE_MODULE - %s\n", strerror (errno));
            return 0;
        }

        return param.uid;
    }
}

int aimc_module_destroy (struct aimc *imc, unsigned int module_uid)
{
    int ret;

    if (imc->aipc)
    {
        int call_ret = 0;

        ret = aipc_call (imc->aipc, 0, &call_ret, "acont_module_destroy",
            ipc_argtype_int, module_uid, 0);
        if (ret < 0)
            return ret;
        return 0;
    }
    else
    {
        ret = ioctl (imc->fd, AUIMC_IO_DESTROY_MODULE, &module_uid);
        if (ret < 0)
        {
            error ("AUIMC_IO_DESTROY_MODULE - %s\n", strerror (errno));
            return -1;
        }
    }

    return 0;
}

unsigned int aimc_lmodule_create (struct aimc *imc, unsigned int module_id)
{
    int ret;

    if (imc->aipc)
    {
        int call_ret = 0;

        ret = aipc_call (imc->aipc, 0, &call_ret, "acont_lmodule_create",
            ipc_argtype_int, module_id, 0);
        if (ret < 0)
            return 0;
        return call_ret;
    }
    else
    {
        ret = ioctl (imc->fd, AUIMC_IO_CREATE_LEGACY_MODULE, &module_id);
        if (ret < 0)
        {
            error ("AUIMC_IO_CREATE_LEGACY_MODULE - %s\n", strerror (errno));
            return 0;
        }

        return module_id;
    }
}

int aimc_lmodule_destroy (struct aimc *imc, unsigned int module_id)
{
    int ret;

    if (imc->aipc)
    {
        int call_ret = 0;

        ret = aipc_call (imc->aipc, 0, &call_ret, "acont_lmodule_destroy",
            ipc_argtype_int, module_id, 0);
        if (ret < 0)
            return ret;
        return 0;
    }
    else
    {
        ret = ioctl (imc->fd, AUIMC_IO_DESTROY_LEGACY_MODULE, &module_id);
        if (ret < 0)
        {
            error ("AUIMC_IO_DESTROY_LEGACY_MODULE - %s\n", strerror (errno));
            return -1;
        }

        return 0;
    }
}

int aimc_module_connect (struct aimc *imc,
    unsigned int uid1, int port1, unsigned int uid2, int port2)
{
    int ret;

    if (imc->aipc)
    {
        int call_ret = 0;

        ret = aipc_call (imc->aipc, 0, &call_ret, "acont_module_connect",
            ipc_argtype_int, uid1,
            ipc_argtype_int, port1, ipc_argtype_int, uid2, ipc_argtype_int, port2, 0);
        if (ret < 0)
            return ret;
        return call_ret;
    }
    else
    {
        struct auimc_connect param = { };

        param.out_uid = uid1;
        param.out_port = port1;
        param.in_uid = uid2;
        param.in_port = port2;

        ret = ioctl (imc->fd, AUIMC_IO_CONNECT_MODULE, &param);
        if (ret < 0)
        {
            error ("AUIMC_IO_CONNECT_MODULE - %s\n", strerror (errno));
            return -1;
        }
    }

    return 0;
}

int aimc_module_disconnect_output (struct aimc *imc, unsigned int uid, int port)
{
    int ret;

    if (imc->aipc)
    {
        int call_ret = 0;

        ret = aipc_call (imc->aipc, 0, &call_ret, "acont_module_disconnect_output",
            ipc_argtype_int, uid, ipc_argtype_int, port, 0);
        if (ret < 0)
            return ret;
        return call_ret;
    }
    else
    {
        struct auimc_disconnect param = { };

        param.uid = uid;
        param.port = port;

        ret = ioctl (imc->fd, AUIMC_IO_DISCONNECT_MODULE_OUTPUT, &param);
        if (ret < 0)
        {
            error ("AUIMC_IO_DISCONNECT_MODULE_OUTPUT - %s\n", strerror (errno));
            return -1;
        }
    }

    return 0;
}

int aimc_module_disconnect_input (struct aimc *imc, unsigned int uid, int port)
{
    int ret;

    if (imc->aipc)
    {
        int call_ret = 0;

        ret = aipc_call (imc->aipc, 0, &call_ret, "acont_module_disconnect_input",
            ipc_argtype_int, uid, ipc_argtype_int, port, 0);
        if (ret < 0)
            return ret;
        return call_ret;
    }
    else
    {
        struct auimc_disconnect param = { };

        param.uid = uid;
        param.port = port;

        ret = ioctl (imc->fd, AUIMC_IO_DISCONNECT_MODULE_INPUT, &param);
        if (ret < 0)
        {
            error ("AUIMC_IO_DISCONNECT_MODULE_INPUT - %s\n", strerror (errno));
            return -1;
        }
    }

    return 0;
}

int aimc_role_set (struct aimc *imc, unsigned int uid, const char *name)
{
    int ret;

    if (imc->aipc)
    {
        int call_ret = 0;

        ret = aipc_call (imc->aipc, 0, &call_ret, "acont_role_set",
            ipc_argtype_int, uid, ipc_argtype_str, name, 0);
        if (ret < 0)
            return ret;
    }
    else
    {
        struct auimc_role role = { };

        strncpy (role.name, name, sizeof (role.name));
        role.name[sizeof (role.name) - 1] = 0;
        role.uid = uid;

        ret = ioctl (imc->fd, AUIMC_IO_SET_ROLE, &role);
        if (ret < 0)
        {
            error ("AUIMC_IO_SET_ROLE - %s\n", strerror (errno));
            return -1;
        }
    }

    return 0;
}

unsigned int aimc_role_search (struct aimc *imc, const char *name)
{
    int ret;

    if (imc->aipc)
    {
        int call_ret = 0;

        ret = aipc_call (imc->aipc, 0, &call_ret, "acont_role_search", ipc_argtype_str, name, 0);
        if (ret < 0)
            return ret;
        return call_ret;
    }
    else
    {
        struct auimc_role role = { };

        strncpy (role.name, name, sizeof (role.name));
        role.name[sizeof (role.name) - 1] = 0;

        ret = ioctl (imc->fd, AUIMC_IO_SEARCH_ROLE, &role);
        if (ret < 0)
        {
            error ("AUIMC_IO_SET_ROLE - %s\n", strerror (errno));
            return 0;
        }

        return role.uid;
    }
}

int aimc_cache_sync (struct aimc *imc, enum aimc_cache_ops ops,
    unsigned int shbuf_offset, unsigned int offset, unsigned int size)
{
    struct auimc_cache cache = { };
    int ret;

    if (shbuf_offset < UIMC_HMA_MMAP_OFFSET || UIMC_VMALLOC_MMAP_OFFSET <= shbuf_offset)
        /* its not hma memory. cache sync not required */
        return 0;

    if (ops == aimc_cache_ops_fromdev)
        cache.direction = AUIMC_CACHE_FROMDEV;
    else
        cache.direction = AUIMC_CACHE_TODEV;
    cache.shbuf_offset = shbuf_offset;
    cache.offset = offset;
    cache.size = size;

    ret = ioctl (imc->fd, AUIMC_IO_CACHE_SYNC, &cache);
    if (ret < 0)
    {
        error ("AUIMC_IO_CACHE_SYNC - %s\n", strerror (errno));
        return -1;
    }

    return 0;
}
