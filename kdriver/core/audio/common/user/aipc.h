#ifndef _AUDIO_AIPC_H_
#define _AUDIO_AIPC_H_

#include <stdbool.h>
#include <poll.h>

struct aipc_ipc_arg
{
    enum ipc_argtype
    {
        /* start from "1". "0" for end of argument at ipc_send() */
        ipc_argtype_bool = 1,
        ipc_argtype_int,
        ipc_argtype_longlong,
        ipc_argtype_double,
        ipc_argtype_str,
        ipc_argtype_mem,
    } type;

    /* value */
    union
    {
        int b;  // use int for bool data type
        int i;
        long long ll;
        double d;
        char *s;
        void *m;
    };

    /* for actural data, string/data buffer */
    unsigned int size;
};

struct aipc;

struct aipc *aipc_create0 (void);
struct aipc *aipc_create (void);
void aipc_destroy (struct aipc *ipc);

int aipc_connect (struct aipc *ipc, int target);
int aipc_disconnect (struct aipc *ipc, int target);

int aipc_call_to (struct aipc *ipc, int target, int *call_ret, const char *name, int argc, struct aipc_ipc_arg *args);
int aipc_calla (struct aipc *ipc, int target, int *call_ret, const char *name, struct aipc_ipc_arg *args);
int aipc_callv (struct aipc *ipc, int target, int *call_ret, const char *name, va_list _ap);
int aipc_call (struct aipc *ipc, int target, int *call_ret, const char *name, ...);
int aipc_get_last_additional_data (struct aipc *ipc, void **data);

int aipc_register_cb (struct aipc *ipc, int (*cb_client_disconnect)(void *priv, int cfd), void *priv);
int aipc_get_proc_id (struct aipc *ipc);

int aipc_get_pollfd (struct aipc *ipc, struct pollfd *fds);
int aipc_handle_pollfd (struct aipc *ipc, struct pollfd *fds);

int aipc_register_command (struct aipc *ipc, const char *name,
        int (*func) (void *arg, int cfd, const char *c_name, int nargs, struct aipc_ipc_arg *args),
        void *arg);

int aipc_append_additional (struct aipc *ipc, void *data, unsigned int size);

#endif
