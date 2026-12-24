
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <unistd.h>
#include <poll.h>
#include <string.h>
#include <errno.h>

#include "common/link.h"

#include "autils.h"
#include "aipc.h"
#include "logm.h"

logm_define (aipc, log_level_debug);

#define trace(fmt,args...)      logm_trace(aipc,fmt,##args)
#define debug(fmt,args...)      logm_debug(aipc,fmt,##args)
#define info(fmt,args...)       logm_info(aipc,fmt,##args)
#define noti(fmt,args...)       logm_noti(aipc,fmt,##args)
#define warn(fmt,args...)       logm_warning(aipc,fmt,##args)
#define error(fmt,args...)      logm_error(aipc,fmt,##args)

struct command_desc
{
    struct link link;

    const char *command_name;
    int (*func) (void *arg, int cfd, const char *c_name, int nargs, struct aipc_ipc_arg * args);
    void *func_arg;
};

struct client_info
{
    int fd;
};

struct server_info
{
    int fd;
    int proc_id;

    int user;
};

struct additional_info
{
    struct link link;

    void *data;
    unsigned int size;
};

struct aipc
{
    struct link command_root;

    int proc_id;
    int listen_fd;
    int controller_fd;

    int clients_num;
    struct client_info *clients;

    /* callee additional data */
    struct link additional_root;

    /* callers returned additional data */
    void *last_additional_data;
    unsigned int last_additional_size;

    int servers_num;
    struct server_info *servers;

    int (*cb_client_disconnect) (void *priv, int cfd);
    void *cb_priv;

    bool the_one;
};

static int create_socket (const char *name_fmt, ...)
{
    struct sockaddr_un name;
    int fd;
    va_list ap;

    memset (&name, 0, sizeof (name));
    name.sun_family = AF_UNIX;
    va_start (ap, name_fmt);
    vsnprintf (name.sun_path, sizeof (name.sun_path), name_fmt, ap);
    va_end (ap);

    info ("create socket name, \"%s\"\n", name.sun_path);

    fd = socket (AF_UNIX, SOCK_SEQPACKET, 0);
    if (fd < 0)
    {
        error ("socket() failed. %s\n", strerror (errno));
        return -1;
    }

    unlink (name.sun_path);
    if (bind (fd, (const struct sockaddr *) &name, sizeof (struct sockaddr_un)) < 0)
    {
        error ("bind() failed. %s\n", strerror (errno));
        close (fd);
        return -1;
    }

    if (listen (fd, 20) < 0)
    {
        error ("connect() failed. %s\n", strerror (errno));
        close (fd);
        return -1;
    }

    return fd;
}

static int connect_socket (const char *name_fmt, ...)
{
    struct sockaddr_un name;
    int fd;
    va_list ap;

    memset (&name, 0, sizeof (name));
    name.sun_family = AF_UNIX;
    va_start (ap, name_fmt);
    vsnprintf (name.sun_path, sizeof (name.sun_path), name_fmt, ap);
    va_end (ap);

    fd = socket (AF_UNIX, SOCK_SEQPACKET, 0);
    if (fd < 0)
    {
        error ("socket() failed. %s\n", strerror (errno));
        return -1;
    }

    if (connect (fd, (const struct sockaddr *) &name, sizeof (struct sockaddr_un)) < 0)
    {
        error ("connect() failed. %s\n", strerror (errno));
        close (fd);
        return -1;
    }

    info ("connect socket name, \"%s\". fd%d\n", name.sun_path, fd);
    return fd;
}

struct ipc_header
{
    unsigned int desc_size;
    unsigned int arg_count;

#define AIPC_FLAG_SYNC          (1<<0)
#define AIPC_FLAG_SKIP_ADDI     (1<<1)
    unsigned int flags;
};

struct aipc_ipc_desc
{
    unsigned int arg_count;
    struct aipc_ipc_arg *args;

    // same value with struct ipc_header::flags
    unsigned int flags;

    unsigned int name_size;
    char *name;

    void *read_buffer;
};

struct ipc_response
{
    int error;
    int call_return;
    unsigned int additional_size;
};

/* ipc format
 *
 * 먼저 (struct ipc_header) 를 읽은 후 다음 ipc description 을 읽는다.
 *
 * ipc description 은 다음과 같다.
 * {
 *     - unsigned int name_size;    // include tailing null
 *     - char name[name_size];      // null terminated string
 *     - char align8[xxx];          // 8 byte alignment padding
 *     for (i=0; i<header.arg_count; i++)
 *     {
 *         - unsigned int (enum ipc_argtype) type;
 *         - unsigned int size;     // sizeof data_*. for str, include tailing zero, 8 aligned
 *         switch (type)
 *         {
 *             case bool:
 *                 - bool data_bool;
 *                 break;
 *    
 *             case int:
 *                 - int data_int;
 *                 break;
 *    
 *             case int:
 *                 - int data_int;
 *                 break;
 *    
 *             case longlong:
 *                 - int data_longlong;
 *                 break;
 *    
 *             case double:
 *                 - int data_double;
 *                 break;
 *    
 *             case str:
 *                 - char data_str[size];   // null terminated
 *                 break;
 *    
 *             default:
 *                 - char data_etc[size];
 *                 break;
 *         }
 *         - char align8[xxx];      // 8 byte alignment padding
 *     }
 * }
 */
#define PALIGN(p)       (void *)(((unsigned long)(p) + 7)&~7)
#define ALIGN8(p)       (((int)(p) + 7)&~7)
static struct aipc_ipc_desc *ipc_read (int fd)
{
    struct ipc_header header;
    ssize_t read_size;

    void *read_buffer, *p;
    struct aipc_ipc_desc *desc;

    int i;

    trace ("read header.. from fd%d\n", fd);
    read_size = read (fd, &header, sizeof (header));
    if (read_size != sizeof (header))
    {
        error ("read size differ. %d != %d\n", read_size, sizeof (header));
        return NULL;
    }

    debug ("header: desc_size %d, arg_count %d\n", header.desc_size, header.arg_count);
    read_buffer = malloc (header.desc_size);
    if (!read_buffer)
    {
        error ("no mem for read_buffer. desc_size %d, arg_count %d\n",
            header.desc_size, header.arg_count);
        return NULL;
    }
    read_size = read (fd, read_buffer, header.desc_size);
    if (read_size != header.desc_size)
    {
        error ("no desc. %d, %d. %s\n", read_size, header.desc_size, strerror (errno));
        free (read_buffer);
        return NULL;
    }
    desc = malloc (sizeof (struct aipc_ipc_desc) + sizeof (struct aipc_ipc_arg) * header.arg_count);
    if (!desc)
    {
        error ("no mem for desc. desc_size %d, arg_count %d\n", header.desc_size, header.arg_count);
        free (read_buffer);
        return NULL;
    }

    desc->flags = header.flags;
    p = read_buffer;

    desc->name_size = *(unsigned int *) p;
    trace ("name size %d\n", desc->name_size);
    if (desc->name_size <= 1)
    {
        error ("no name.\n");
        free (read_buffer);
        free (desc);
        return NULL;
    }
    p += sizeof (unsigned int);

    desc->name = p;
    desc->name[desc->name_size - 1] = 0;
    p += desc->name_size;

    p = PALIGN (p);

    desc->arg_count = header.arg_count;
    desc->args = (void *) desc + sizeof (*desc);
    for (i = 0; i < header.arg_count; i++)
    {
        struct aipc_ipc_arg *a = &desc->args[i];

        a->type = *(unsigned int *) p;
        p += sizeof (unsigned int);

        a->size = *(unsigned int *) p;
        p += sizeof (unsigned int);

        trace ("args[%d] type %d, size %d\n", i, a->type, a->size);
        switch (a->type)
        {
            case ipc_argtype_bool:
                a->b = *(int *) p;
                break;

            case ipc_argtype_int:
                a->i = *(int *) p;
                break;

            case ipc_argtype_longlong:
                a->ll = *(long long *) p;
                break;

            case ipc_argtype_double:
                a->d = *(double *) p;
                break;

            case ipc_argtype_str:
                if (a->size == 0)
                {
                    error ("no argument string at %s\n", desc->name);
                    free (read_buffer);
                    free (desc);
                    return NULL;
                }
                a->s = p;
                a->s[a->size - 1] = 0;
                break;

            case ipc_argtype_mem:
                a->m = p;
                break;

            default:
                error ("unknown argument type. %d\n", a->type);
                free (read_buffer);
                free (desc);
                return NULL;
        }

        p = PALIGN (p + a->size);
    }

    desc->read_buffer = read_buffer;
    return desc;
}

static int ipc_free_desc (struct aipc_ipc_desc *desc)
{
    free (desc->read_buffer);
    free (desc);
    return 0;
}

/* returns arg size */
static unsigned int ipc_copy_arg (struct aipc_ipc_arg *arg, void *dest)
{
    int a_size;

    switch (arg->type)
    {
        case ipc_argtype_bool:
        case ipc_argtype_int:
            a_size = sizeof (int);
            break;

        case ipc_argtype_longlong:
            a_size = sizeof (long long);
            break;

        case ipc_argtype_double:
            a_size = sizeof (double);
            break;

        case ipc_argtype_str:
            a_size = strlen (arg->s) + 1;
            break;

        case ipc_argtype_mem:
            a_size = arg->size;
            break;

        default:
            error ("unknown arg type, %d\n", arg->type);
            return 0;
    }

    if (dest)
    {
        *(unsigned int *) dest = arg->type;
        dest += sizeof (unsigned int *);

        *(unsigned int *) dest = a_size;
        dest += sizeof (unsigned int *);

        switch (arg->type)
        {
            case ipc_argtype_bool:
            case ipc_argtype_int:
                *(unsigned int *) dest = arg->b;
                break;

            case ipc_argtype_longlong:
                *(long long *) dest = arg->ll;
                break;

            case ipc_argtype_double:
                *(double *) dest = arg->d;
                break;

            case ipc_argtype_str:
                memcpy (dest, arg->s, a_size + 1);
                break;

            case ipc_argtype_mem:
                memcpy (dest, arg->m, a_size);
                break;

            default:
                error ("unknown arg type, %d\n", arg->type);
                return 0;
        }
    }

    return a_size;
}

static int ipc_send (int fd, unsigned int flags, const char *name, int argc, struct aipc_ipc_arg *args) //va_list vap)
{
    int name_len;
    int args_size;
    int write_size;
    int written_size;
    void *write_buf, *p;
    int i;

    struct ipc_header header;

    args_size = 0;
    for (i = 0; i < argc; i++)
    {
        int type;
        unsigned int a_size;

        type = args[i].type;
        a_size = ipc_copy_arg (&args[i], NULL);
        if (a_size == 0)
        {
            error ("unknown arg at %s\n", name);
            return -1;
        }

        args_size += ALIGN8 (sizeof (type) + sizeof (a_size) + a_size);
    }

    name_len = strlen (name);
    write_size = ALIGN8 (sizeof (unsigned int) + name_len + 1) + args_size;
    debug ("send ipc to fd%d, %s, write size %d, args %d, flags 0x%x\n", fd, name,
        write_size, argc, flags);

    write_buf = calloc (1, write_size);
    if (!write_buf)
    {
        error ("no mem for %s. write size %d, args size %d, args count %d\n",
            name, write_size, args_size, argc);
        return -1;
    }

    p = write_buf;
    *(unsigned int *) p = name_len + 1;
    trace ("name size %d\n", name_len + 1);
    p += sizeof (unsigned int);

    memcpy (p, name, name_len + 1);
    p += name_len + 1;
    p = PALIGN (p);

    for (i = 0; i < argc; i++)
    {
        unsigned int a_size;

        a_size = ipc_copy_arg (&args[i], p);
        p += sizeof (unsigned int);
        p += sizeof (unsigned int);
        p += a_size;

        p = PALIGN (p);
    }

    if (write_size != (p - write_buf))
    {
        error ("write size != (p - write_buf). %d != (%p - %p)\n", write_size, p, write_buf);
        free (write_buf);
        return -1;
    }

    memset (&header, 0, sizeof (header));
    header.desc_size = write_size;
    header.arg_count = argc;
    header.flags = flags;
    written_size = write (fd, &header, sizeof (header));
    if (written_size != sizeof (header))
    {
        error ("write(header) failed. %d. %s\n", written_size, strerror (errno));
        free (write_buf);
        return -1;
    }

    written_size = write (fd, write_buf, write_size);
    if (written_size != write_size)
    {
        error ("write(desc) failed. %d. %s\n", written_size, strerror (errno));
        free (write_buf);
        return -1;
    }

    free (write_buf);
    return 0;
}

static int ipc_send_and_wait (int fd, int *call_ret, const char *name, int argc,
    struct aipc_ipc_arg *args, void **additional_data, unsigned int *additional_size)
{
    struct ipc_response response;
    int read_size;
    unsigned int flags;

    debug ("call %s..\n", name);

    flags = AIPC_FLAG_SYNC;
    if (!additional_data)
        flags |= AIPC_FLAG_SKIP_ADDI;
    if (ipc_send (fd, flags, name, argc, args) < 0)
        return -1;

    read_size = read (fd, &response, sizeof (response));
    if (read_size != sizeof (response))
    {
        error ("read(response) failed. %d, %s\n", read_size, strerror (errno));
        return -1;
    }

    debug ("response error %d, return %d, additional_size %d\n", response.error,
        response.call_return, response.additional_size);
    if (response.additional_size > 0)
    {
        void *buf;

        buf = malloc (response.additional_size);
        if (!buf)
        {
            error ("no mem. %d\n", response.additional_size);
            return -1;
        }
        else
        {
            read_size = read (fd, buf, response.additional_size);
            if (read_size != response.additional_size)
            {
                error ("read(additional) failed. %d(%d), %s\n", read_size,
                    response.additional_size, strerror (errno));
                free (buf);
                return -1;
            }

            if (additional_data && additional_size)
            {
                *additional_data = buf;
                *additional_size = response.additional_size;
            }
            else
                free (buf);
        }
    }

    if (call_ret)
        *call_ret = response.call_return;

    return response.error;
}

static const char *socket_basename;
static const char *get_socket_basename (void)
{
    if (socket_basename)
        return socket_basename;

    socket_basename = autil_option_str ("aipc_socket_base");
    if (socket_basename)
        return socket_basename;

    socket_basename = strdup ("/tmp/aipc");
    return socket_basename;
}

/* pid:
 *  0 for controller.
 */
static struct aipc *_create (int pid)
{
    struct aipc *ipc;

    ipc = calloc (1, sizeof (*ipc));
    if (!ipc)
    {
        error ("no mem\n");
        return NULL;
    }

    link_init (&ipc->command_root);
    link_init (&ipc->additional_root);
    get_socket_basename ();

    ipc->listen_fd = create_socket ("%s.%d", socket_basename, pid);
    ipc->controller_fd = -1;
    ipc->proc_id = pid;

    info ("create aipc at %s.%d fd%d\n", socket_basename, pid, ipc->listen_fd);

    return ipc;
}

/* Im the controller! */
struct aipc *aipc_create0 (void)
{
    struct aipc *ipc;

    info ("create0..\n");
    ipc = _create (0);
    if (!ipc)
        return NULL;

    ipc->the_one = true;
    return ipc;
}

struct aipc *aipc_create (void)
{
    struct aipc *ipc;
    int cfd;
    int pid;

    info ("create..\n");
    get_socket_basename ();
    cfd = connect_socket ("%s.0", socket_basename);
    if (cfd < 0)
    {
        error ("no connection to controller.\n");
        return NULL;
    }

    if (ipc_send_and_wait (cfd, &pid, "acont_register_proc", 0, NULL, NULL, NULL) < 0)
    {
        error ("\"acont_register_proc\" failed\n");
        close (cfd);
        return NULL;
    }

    info ("my proc_id %d\n", pid);
    ipc = _create (pid);
    if (!ipc)
    {
        close (cfd);
        return NULL;
    }

    ipc->controller_fd = cfd;
    return ipc;
}

void aipc_destroy (struct aipc *ipc)
{
    free (ipc);
}

int aipc_connect (struct aipc *ipc, int target)
{
    int fd;
    int i;
    struct server_info *n;

    for (i = 0; i < ipc->servers_num; i++)
    {
        if (ipc->servers[i].proc_id == target)
        {
            ipc->servers[i].user++;
            info ("use existing target. %d, user %d\n", target, ipc->servers[i].user);
            return 0;
        }
    }

    info ("new connection to %d\n", target);
    fd = connect_socket ("%s.%d", socket_basename, target);
    if (fd < 0)
    {
        error ("no connection to %d\n", target);
        return -1;
    }

    n = realloc (ipc->servers, sizeof (ipc->servers[0]) * (ipc->servers_num + 1));
    if (n == NULL)
    {
        error ("no mem. %d\n", ipc->servers_num);
        close (fd);
        return -1;
    }

    ipc->servers = n;
    ipc->servers[ipc->servers_num].fd = fd;
    ipc->servers[ipc->servers_num].proc_id = target;
    ipc->servers[ipc->servers_num].user = 1;
    ipc->servers_num++;

    return 0;
}

int aipc_disconnect (struct aipc *ipc, int target)
{
    int i;

    for (i = 0; i < ipc->servers_num; i++)
    {
        if (ipc->servers[i].proc_id == target)
        {
            ipc->servers[i].user--;
            if (ipc->servers[i].user == 0)
            {
                info ("disconnect to %d\n", target);
                close (ipc->servers[i].fd);
                ipc->servers_num--;
                if (ipc->servers_num - i > 0)
                {
                    memmove (&ipc->servers[i], &ipc->servers[i + 1],
                        sizeof (ipc->servers[0]) * (ipc->servers_num - i));
                }
            }
            else
                info ("decreased user count %d. user %d\n", target, ipc->servers[i].user);

            return 0;
        }
    }

    error ("unknown target. %d\n", target);
    return -1;
}

int aipc_call_to (struct aipc *ipc, int target, int *call_ret, const char *name,
    int argc, struct aipc_ipc_arg *args)
{
    int i;
    int fd;
    int result;

    if (target == 0)
        fd = ipc->controller_fd;
    else
    {
        fd = -1;
        for (i = 0; i < ipc->servers_num; i++)
        {
            if (ipc->servers[i].proc_id == target)
            {
                fd = ipc->servers[i].fd;
                break;
            }
        }
    }

    if (fd < 0)
    {
        error ("call \"%s\" to unknown target %d\n", name, target);
        return -1;
    }

    if (ipc->last_additional_data)
        free (ipc->last_additional_data);
    ipc->last_additional_data = NULL;
    ipc->last_additional_size = 0;
    result =
        ipc_send_and_wait (fd, call_ret, name, argc, args, &ipc->last_additional_data,
        &ipc->last_additional_size);

    return result;
}

/* caller should free() the returned pointer */
int aipc_get_last_additional_data (struct aipc *ipc, void **data)
{
    if (!ipc->last_additional_data)
    {
        *data = NULL;
        return 0;
    }

    *data = ipc->last_additional_data;

    ipc->last_additional_data = NULL;
    return ipc->last_additional_size;
}

int aipc_calla (struct aipc *ipc, int target, int *call_ret, const char *name,
    struct aipc_ipc_arg *args)
{
    int argc;

    for (argc = 0; args[argc].type != 0; argc++);

    return aipc_call_to (ipc, target, call_ret, name, argc, args);
}

int aipc_callv (struct aipc *ipc, int target, int *call_ret, const char *name, va_list ap)
{
    va_list aq;
    enum ipc_argtype type;
    int argc;
    struct aipc_ipc_arg *args;
    int i;
    int ret;

    va_copy (aq, ap);
    for (argc = 0; (type = va_arg (aq, int)) != 0; argc++)
    {
        switch (type)
        {
            case ipc_argtype_bool:
            case ipc_argtype_int:
                va_arg (aq, int);
                break;

            case ipc_argtype_longlong:
                va_arg (aq, long long);
                break;

            case ipc_argtype_double:
                va_arg (aq, double);
                break;

            case ipc_argtype_str:
                va_arg (aq, char *);
                break;

            case ipc_argtype_mem:
                va_arg (aq, void *);
                va_arg (aq, int);
                break;

            default:
                error ("unknown type. %d, %d at %s\n", argc, type, name);
                return -1;
        }
    }
    va_end (aq);

    debug ("ipc %s(), argc %d\n", name, argc);
    args = malloc (sizeof (args[0]) * argc);
    if (!args)
    {
        error ("no mem for %s()\n", name);
        return -1;
    }

    for (i = 0; i < argc; i++)
    {
        args[i].type = va_arg (ap, int);
        switch (args[i].type)
        {
            case ipc_argtype_bool:
            case ipc_argtype_int:
                args[i].b = va_arg (ap, int);
                break;

            case ipc_argtype_longlong:
                args[i].ll = va_arg (ap, long long);
                break;

            case ipc_argtype_double:
                args[i].d = va_arg (ap, double);
                break;

            case ipc_argtype_str:
                args[i].s = va_arg (ap, char *);
                break;

            case ipc_argtype_mem:
                args[i].m = va_arg (ap, void *);
                args[i].size = va_arg (ap, int);
                break;

            default:
                error ("unknown type. %d, %d at %s()\n", i, args[i].type, name);
                return -1;
        }
    }

    ret = aipc_call_to (ipc, target, call_ret, name, argc, args);
    free (args);

    return ret;
}

int aipc_call (struct aipc *ipc, int target, int *call_ret, const char *name, ...)
{
    va_list ap;
    int ret;

    va_start (ap, name);
    ret = aipc_callv (ipc, target, call_ret, name, ap);
    va_end (ap);

    return ret;
}

int aipc_register_cb (struct aipc *ipc, int (*cb_client_disconnect) (void *priv, int cfd),
    void *priv)
{
    ipc->cb_client_disconnect = cb_client_disconnect;
    ipc->cb_priv = priv;
    return 0;
}

int aipc_get_proc_id (struct aipc *ipc)
{
    return ipc->proc_id;
}

int aipc_get_pollfd (struct aipc *ipc, struct pollfd *fds)
{
    int nfds;

    nfds = 1;
    nfds += ipc->clients_num;
    if (ipc->controller_fd >= 0)
        nfds++;

    if (fds)
    {
        int i;

        memset (fds, 0, sizeof (fds[0]) * nfds);

        i = 0;
        fds[i].fd = ipc->listen_fd;
        fds[i].events = POLLIN;
        i++;

        for (; i < ipc->clients_num + 1; i++)
        {
            fds[i].fd = ipc->clients[i - 1].fd;
            fds[i].events = POLLIN;
        }

        if (ipc->controller_fd >= 0)
        {
            fds[i].fd = ipc->controller_fd;
            fds[i].events = POLLIN;
            i++;
        }
    }

    return nfds;
}

/* "data" will be free()ed */
int aipc_append_additional (struct aipc *ipc, void *data, unsigned int size)
{
    struct additional_info *addi;

    addi = calloc (1, sizeof (*addi));
    if (!addi)
    {
        error ("nomem\n");
        return -1;
    }

    addi->data = data;
    addi->size = size;

    link_add_tail (&ipc->additional_root, &addi->link);
    return 0;
}

static void empty_additional (struct aipc *ipc)
{
    while (!link_empty (&ipc->additional_root))
    {
        struct additional_info *addi;

        addi = link_first (struct additional_info, link, &ipc->additional_root);
        link_del (&addi->link);
        free (addi->data);
        free (addi);
    }
}

static int additional_size (struct aipc *ipc, unsigned int *_naddi)
{
    struct additional_info *addi;
    unsigned int naddi;
    unsigned int total_size;

    naddi = 0;
    total_size = 0;
    for_each_link_entry (addi, &ipc->additional_root, link)
    {
        total_size += addi->size;
        naddi++;
    }

    *_naddi = naddi;
    return total_size;
}

static int write_additional (struct aipc *ipc, int fd, unsigned int naddi, unsigned int total_size)
{
    int result = 0;
    struct additional_info *addi;

    debug ("write total %d(%d) to fd%d\n", total_size, naddi, fd);
    if (naddi == 0)
        return 0;

    if (naddi == 1)
    {
        unsigned int written;

        addi = link_first (struct additional_info, link, &ipc->additional_root);
        written = write (fd, addi->data, addi->size);
        if (written != addi->size)
        {
            error ("write() error. %d, %d, %s\n", written, addi->size, strerror (errno));
            result = -1;
        }
    }
    else
    {
        void *data;

        data = malloc (total_size);
        if (!data)
        {
            error ("no mem. %d, %d\n", total_size, naddi);
            result = -1;
        }
        else
        {
            unsigned int written;

            written = 0;
            for_each_link_entry (addi, &ipc->additional_root, link)
            {
                memcpy (data + written, addi->data, addi->size);
                written += addi->size;

                if (written >= total_size)
                    break;
            }

            written = write (fd, data, total_size);
            if (written != total_size)
            {
                error ("write() error. %d, %d, %s\n", written, total_size, strerror (errno));
                result = -1;
            }

            free (data);
        }
    }

    empty_additional (ipc);
    return result;
}

static int ipc_process (struct aipc *ipc, struct client_info *client)
{
    struct aipc_ipc_desc *desc;
    struct command_desc *cmd, *now;

    int call_ret;
    struct ipc_response response = { };
    unsigned int naddi = 0;

    trace ("read ipc..\n");
    desc = ipc_read (client->fd);
    if (!desc)
        return -1;

    debug ("got ipc %s(), %d args\n", desc->name, desc->arg_count);
    cmd = NULL;
    for_each_link_entry (now, &ipc->command_root, link)
    {
        if (!strcmp (now->command_name, desc->name))
        {
            cmd = now;
            break;
        }
    }

    call_ret = 0;
    if (!cmd)
    {
        error ("no command register for %s(), from client fd %d\n", desc->name, client->fd);
        response.error = -1;
    }
    else
    {
        empty_additional (ipc);

        call_ret = cmd->func (cmd->func_arg, client->fd, desc->name, desc->arg_count, desc->args);
        response.call_return = call_ret;
        if (!(desc->flags & AIPC_FLAG_SKIP_ADDI))
            response.additional_size = additional_size (ipc, &naddi);

        debug ("return value of %s(), %d, additional %d\n", desc->name, call_ret,
            response.additional_size);
    }

    if (desc->flags & AIPC_FLAG_SYNC)
    {
        int written_size;

        written_size = write (client->fd, &response, sizeof (response));
        if (written_size != sizeof (response))
            error ("write(response) failed. %s\n", strerror (errno));
        else
        {
            if (naddi > 0)
            {
                int ret;

                ret = write_additional (ipc, client->fd, naddi, response.additional_size);
                if (ret < 0)
                    error ("write(additional) failed. %d\n", response.additional_size);
            }
        }
    }

    ipc_free_desc (desc);

    return 0;
}

int aipc_handle_pollfd (struct aipc *ipc, struct pollfd *fds)
{
    int i;
    int cur_clients_num = ipc->clients_num;

    for (i = 0; i < 1 + cur_clients_num; i++)
        trace ("fds[%d].fd %d, events 0x%x, revents 0x%x\n", i, fds[i].fd,
            fds[i].events, fds[i].revents);
    if (ipc->controller_fd >= 0)
        trace ("fds[%d].fd %d, events 0x%x, revents 0x%x\n", i, fds[i].fd,
            fds[i].events, fds[i].revents);

    /* handle controller first */
    if (ipc->controller_fd >= 0)
    {
        i = ipc->clients_num;
        if (fds[i + 1].revents & POLLHUP)
        {
            error ("lost controller connection. stop.\n");
            exit (1);
        }
    }

    /* handle listening socket */
    if (fds[0].revents & POLLIN)
    {
        int cfd;

        info ("get listening client. accept from fd%d.\n", ipc->listen_fd);
        cfd = accept (ipc->listen_fd, NULL, NULL);
        if (cfd < 0)
        {
            error ("accept() failed. %s\n", strerror (errno));
        }
        else
        {
            struct client_info *cinfo;

            cinfo = realloc (ipc->clients, sizeof (cinfo[0]) * (ipc->clients_num + 1));
            if (!cinfo)
            {
                error ("no mem for cinfo. %d\n", ipc->clients_num);
                close (cfd);
            }
            else
            {
                cinfo[ipc->clients_num].fd = cfd;
                ipc->clients_num++;
                ipc->clients = cinfo;
                info ("client added. %d, fd %d\n", ipc->clients_num, cfd);
            }
        }
    }

    /* handle clients */
    for (i = 1; i < cur_clients_num + 1; i++)
    {
        if (fds[i].revents & POLLIN)
        {
            trace ("read client %d\n", i - 1);
            ipc_process (ipc, &ipc->clients[i - 1]);
        }
    }

    /* handle client disconnections */
    for (i = cur_clients_num; i > 0; i--)
    {
        if (fds[i].revents & POLLHUP)
        {
            info ("client %d, fd %d disconnected.\n", i - 1, ipc->clients[i - 1].fd);
            if (ipc->cb_client_disconnect)
                ipc->cb_client_disconnect (ipc->cb_priv, ipc->clients[i - 1].fd);

            close (ipc->clients[i - 1].fd);

            if (ipc->clients_num - i > 0)
                memmove (&ipc->clients[i - 1], &ipc->clients[i],
                    sizeof (ipc->clients[0]) * (ipc->clients_num - i));
            ipc->clients_num--;
        }
    }

    return 0;
}

/* "name" pointer used inside aipc. the pointer should be accessible after function call. */
int aipc_register_command (struct aipc *ipc, const char *name,
    int (*func) (void *arg, int cfd, const char *c_name, int nargs,
        struct aipc_ipc_arg * args), void *arg)
{
    struct command_desc *desc;

    desc = calloc (1, sizeof (*desc));
    if (!desc)
    {
        error ("nomem\n");
        return -1;
    }

    desc->command_name = name;
    desc->func = func;
    desc->func_arg = arg;

    link_add_tail (&ipc->command_root, &desc->link);
    return 0;
}
