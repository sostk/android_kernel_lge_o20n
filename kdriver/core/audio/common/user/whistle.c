
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include "aipc.h"

int verbose;

#define debug(fmt,arg...)       do {if (verbose >= 2) fprintf(stderr, fmt, ##arg); } while (0)
#define info(fmt,arg...)        do {if (verbose >= 1) fprintf(stderr, fmt, ##arg); } while (0)
#define fatal(fmt,arg...)       _fatal(__func__, __LINE__, fmt, ##arg)

void _fatal (const char *func, int line, const char *fmt, ...)
{
    va_list ap;

    fprintf (stderr, "fetal at %s(), line#%d\n", func, line);

    va_start (ap, fmt);
    vfprintf (stderr, fmt, ap);
    va_end (ap);

    fprintf (stderr, "errno : %s(%d)\n", strerror (errno), errno);
    exit (1);
}

static void usage (void)
{
    fprintf (stderr, "command line audio ipc send\n"
        " $ whistle [<option>] ... <command-name> [<argument-type> <argument-value> | <string-argument>] ...\n"
        "\n"
        " option:\n"
        "  -t <pid>           : target processor id. default 0\n"
        "  -v                 : verbose. can be multiple for more message\n"
        "\n"
        " argument:\n"
        "  -i <integer>       : integer argument\n"
        "  -s <string>        : string argument\n" "  <string-argument>> : string argument\n");
}

int main (int argc, char **argv)
{
    const char *command_name;
    int args_num;
    struct aipc_ipc_arg *args;
    int target;

    target = 0;
    command_name = NULL;
    args_num = 0;
    args = NULL;
    while (1)
    {
        int opt;

        opt = getopt (argc, argv, "-vt:i:s:");
        if (opt == -1)
            break;

        switch (opt)
        {
            default:
            case '?':
                usage ();
                return 1;

            case 'v':
                verbose++;
                break;

            case 't':
                target = strtoul (optarg, NULL, 0);
                break;

            case 'i':
                args = realloc (args, sizeof (*args) * (args_num + 1));
                args[args_num].type = ipc_argtype_int;
                args[args_num].i = strtoul (optarg, NULL, 0);

                args_num++;
                break;

            case 1:
                if (!command_name)
                {
                    command_name = optarg;
                }
                else
                {
            case 's':
                    args = realloc (args, sizeof (*args) * (args_num + 1));
                    args[args_num].type = ipc_argtype_str;
                    args[args_num].s = optarg;

                    args_num++;
                }
                break;
        }
    }

    if (command_name)
    {
        struct aipc *ipc;
        int ret, call_ret;

        void *addi;
        int addi_size;

        ipc = aipc_create ();
        if (!ipc)
            fatal ("no ipc.\n");

        call_ret = 0;
        info ("call %s()@%d, argc %d\n", command_name, target, args_num);
        ret = aipc_call_to (ipc, target, &call_ret, command_name, args_num, args);
        if (ret < 0)
            fatal ("call %s() failed. %d\n", ret);
        info ("return value %d\n", call_ret);

        addi_size = aipc_get_last_additional_data (ipc, &addi);

        if (addi_size > 0 && addi)
        {
            info ("additional size %d\n", addi_size);
            write (1, addi, addi_size);
        }

        return call_ret;
    }
    else
    {
        usage ();
        return 1;
    }
}
