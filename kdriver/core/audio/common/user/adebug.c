
#include <stdio.h>
#include <stdlib.h>
#include <dlfcn.h>
#include <string.h>
#include <pthread.h>

#include "aipc.h"
#include "adebug.h"

#include "common/log.h"

logm_define (adbg, log_level_debug);

#define trace(fmt,args...)      logm_trace(adbg,fmt,##args)
#define debug(fmt,args...)      logm_debug(adbg,fmt,##args)
#define info(fmt,args...)       logm_info(adbg,fmt,##args)
#define noti(fmt,args...)       logm_noti(adbg,fmt,##args)
#define warn(fmt,args...)       logm_warning(adbg,fmt,##args)
#define error(fmt,args...)      logm_error(adbg,fmt,##args)

struct adebug
{
    void *dlhandle;
    struct aipc *ipc;

    pthread_t logm_hook_thread;
};

static int hook_logm (void *arg, char *str)
{
    struct adebug *dbg = arg;
    pthread_t self;

    self = pthread_self ();

    if (dbg->logm_hook_thread == self)
    {
        aipc_append_additional (dbg->ipc, (void *) str, strlen (str));
    }
    else
    {
        logm_message_defaultf (str);
        free (str);
    }

    return 0;
}

static int cmd_callv (void *arg, int cfd, const char *c_name, int nargs, struct aipc_ipc_arg *args)
{
    struct adebug *dbg = arg;
    int (*func) (int argc, char **argv);
    int i;
    char **argv;
    int ret;

    if (nargs < 1)
    {
        error ("no function name. from cfd %d\n", cfd);
        return -1;
    }

    for (i = 0; i < nargs; i++)
    {
        if (args[i].type != ipc_argtype_str)
        {
            error ("%s arg%d is not string. %d\n", c_name, i, args[i].type);
            break;
        }
    }
    if (i != nargs)
        return -1;

    argv = calloc (nargs + 1, sizeof (argv[0]));
    if (!argv)
    {
        error ("nomem\n");
        return -1;
    }

    for (i = 0; i < nargs; i++)
    {
        argv[i] = args[i].s;
        debug ("callv args%d \"%s\"\n", i, argv[i]);
    }
    argv[i] = NULL;

    func = dlsym (dbg->dlhandle, argv[0]);
    if (!func)
    {
        error ("unknown symbol. %s\n", argv[0]);
        free (argv);
        return -1;
    }

    {
        logm_message_hook_func_t org;

        dbg->logm_hook_thread = pthread_self ();
        org = logm_message_hook (hook_logm, dbg);
        ret = func (nargs, argv);
        logm_message_hook (org, NULL);
        dbg->logm_hook_thread = (pthread_t) 0;
    }

    free (argv);

    return ret;
}

struct adebug *adebug_create (struct aipc *ipc)
{
    struct adebug *dbg;

    dbg = calloc (1, sizeof (*dbg));
    if (!dbg)
    {
        error ("no mem..\n");
        return NULL;
    }

    dbg->dlhandle = dlopen (NULL, 0);
    dbg->ipc = ipc;

    aipc_register_command (ipc, "callv", cmd_callv, dbg);
    return dbg;
}

void adebug_destroy (struct adebug *dbg)
{
    dlclose (dbg->dlhandle);
    free (dbg);
}
