
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <poll.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>

#include "aipc.h"
#include "adebug.h"

#include "module/uid.h"
#include "common/link.h"

#include "common/log.h"

logm_define (acont, log_level_debug);

#define trace(fmt,args...)      logm_trace(acont,fmt,##args)
#define debug(fmt,args...)      logm_debug(acont,fmt,##args)
#define info(fmt,args...)       logm_info(acont,fmt,##args)
#define noti(fmt,args...)       logm_noti(acont,fmt,##args)
#define warn(fmt,args...)       logm_warning(acont,fmt,##args)
#define error(fmt,args...)      logm_error(acont,fmt,##args)

static struct aipc *ipc;

struct client_info
{
    struct link link;

    int fd;
    int proc_id;
};

static struct link client_root = LINK_INITIALIZER (client_root);
static int last_proc_id = AUD_MODID_PROC_MIN - 1;

static int acont_register_proc (void *arg, int cfd, const char *cmd_name, int nargs,
    struct aipc_ipc_arg *args)
{
    int pid;
    struct client_info *cinfo;

    info ("new processor. cfd %d, cmd name %s..\n", cfd, cmd_name);

    pid = last_proc_id + 1;
    while (pid != last_proc_id)
    {
        bool have_same;

        have_same = false;
        for_each_link_entry (cinfo, &client_root, link)
        {
            if (cinfo->fd == cfd)
            {
                error ("have same client fd, %d, for pid %d.\n", cinfo->fd, cinfo->proc_id);
                return 0;
            }
            if (cinfo->proc_id == pid)
            {
                debug ("have same pid, %d, for pid %d\n", cinfo->fd, cinfo->proc_id);
                have_same = true;
                break;
            }
        }

        if (!have_same)
        {
            info ("pid %d selected for cfd %d\n", pid, cfd);
            break;
        }

        if (pid == AUD_MODID_PROC_MAX)
            pid = AUD_MODID_PROC_MIN - 1;
        pid++;
    }

    if (pid == last_proc_id)
    {
        error ("no more pid. cfd %d\n", cfd);
        return 0;
    }

    cinfo = calloc (1, sizeof (*cinfo));
    cinfo->fd = cfd;
    cinfo->proc_id = pid;
    link_add_tail (&client_root, &cinfo->link);

    info ("register processor.. pid %d for cfd %d\n", cinfo->proc_id, cfd);
    last_proc_id = pid;

    return cinfo->proc_id;
}

static int acont_add_port_buf_def (void *arg, int cfd, const char *cmd_name, int nargs,
    struct aipc_ipc_arg *args)
{
    return 0;
}

static int acont_add_implement (void *arg, int cfd, const char *cmd_name, int nargs,
    struct aipc_ipc_arg *args)
{
    return 0;
}

static int acont_module_create (void *arg, int cfd, const char *cmd_name, int nargs,
    struct aipc_ipc_arg *args)
{
    return 0;
}

static int acont_module_destroy (void *arg, int cfd, const char *cmd_name, int nargs,
    struct aipc_ipc_arg *args)
{
    return 0;
}

static int acont_lmodule_create (void *arg, int cfd, const char *cmd_name, int nargs,
    struct aipc_ipc_arg *args)
{
    return 0;
}

static int acont_lmodule_destroy (void *arg, int cfd, const char *cmd_name, int nargs,
    struct aipc_ipc_arg *args)
{
    return 0;
}

static int acont_module_connect (void *arg, int cfd, const char *cmd_name, int nargs,
    struct aipc_ipc_arg *args)
{
    return 0;
}

static int acont_module_disconnect_output (void *arg, int cfd, const char *cmd_name, int nargs,
    struct aipc_ipc_arg *args)
{
    return 0;
}

static int acont_module_disconnect_input (void *arg, int cfd, const char *cmd_name, int nargs,
    struct aipc_ipc_arg *args)
{
    return 0;
}

static int acont_role_set (void *arg, int cfd, const char *cmd_name, int nargs,
    struct aipc_ipc_arg *args)
{
    return 0;
}

static int acont_role_search (void *arg, int cfd, const char *cmd_name, int nargs,
    struct aipc_ipc_arg *args)
{
    return 0;
}

static int cb_client_disconnected (void *priv, int cfd)
{
    struct client_info *cinfo;

    for_each_link_entry (cinfo, &client_root, link)
    {
        if (cinfo->fd == cfd)
        {
            info ("cfd %d, pid %d, disconnected.\n", cinfo->fd, cinfo->proc_id);
            link_del (&cinfo->link);
            free (cinfo);
            return 0;
        }
    }

    error ("unknown cfd %d disconnected\n", cfd);
    return 0;
}

static int pollfds_num;
static struct pollfd *pollfds;

static int do_ipc_handle (void)
{
    int nfds;
    int ret;

    nfds = aipc_get_pollfd (ipc, NULL);
    if (pollfds_num < nfds)
    {
        pollfds = realloc (pollfds, sizeof (pollfds[0]) * nfds);
        pollfds_num = nfds;
    }

    aipc_get_pollfd (ipc, pollfds);

    debug ("poll()... nfds %d\n", nfds);
    ret = poll (pollfds, nfds, -1);
    if (ret <= 0)
        error ("poll() error. ret %d, %s\n", ret, strerror (errno));
    else
    {
        debug ("got poll %d\n", ret);
        aipc_handle_pollfd (ipc, pollfds);
    }

    return 0;
}

static void *ipc_handler (void *arg)
{
    while (true)
    {
        do_ipc_handle ();
    }

    return NULL;
}

int acont_init (void)
{
    static const struct
    {
        const char *name;
        int (*func) (void *arg, int cfd, const char *cmd_name, int nargs,
            struct aipc_ipc_arg * args);
    } commands[] =
    {
#define define_command(name)    { #name, name, }
        /* *INDENT-OFF* */
        define_command (acont_register_proc),
        define_command (acont_add_port_buf_def),
        define_command (acont_add_implement),
        define_command (acont_module_create),
        define_command (acont_module_destroy),
        define_command (acont_lmodule_create),
        define_command (acont_lmodule_destroy),
        define_command (acont_module_connect),
        define_command (acont_module_disconnect_output),
        define_command (acont_module_disconnect_input),
        define_command (acont_role_set),
        define_command (acont_role_search),
        /* *INDENT-ON* */
    };

    static pthread_t thread_id;

    int i;
    int ret;

    ipc = aipc_create0 ();
    if (!ipc)
    {
        error ("no aimc0\n");
        return -1;
    }

    aipc_register_cb (ipc, cb_client_disconnected, ipc);
    for (i = 0; i < (sizeof (commands) / sizeof (commands[0])); i++)
        aipc_register_command (ipc, commands[i].name, commands[i].func, NULL);

    ret = pthread_create (&thread_id, NULL, ipc_handler, NULL);
    if (ret != 0)
    {
        error ("pthread_create() failed. %d\n", ret);
        aipc_destroy (ipc);
        return -1;
    }

    adebug_create (ipc);

    return 0;
}
