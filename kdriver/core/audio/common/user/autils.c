
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>

#if 0
#define debug(fmt,args...)      printf(fmt,##args)
#else
#define debug(fmt,args...)      do{}while(0)
#endif

char *autil_option_str_from_file (const char *basename)
{
    int fd;
    int size;
    char *buf = NULL;
    char *ret = NULL;
    int a;
    char filename[strlen (basename) + 16];

    sprintf (filename, "/tmp/%s", basename);
    fd = open (filename, O_RDONLY);
    if (fd < 0)
    {
        sprintf (filename, "/var/%s", basename);
        fd = open (filename, O_RDONLY);
        if (fd < 0)
        {
            debug ("failed to open, %s\n", strerror (errno));
            return NULL;
        }
    }

    size = lseek (fd, 0, SEEK_END);
    lseek (fd, 0, SEEK_SET);
    if (size < 0)
    {
        debug ("failed to lseek, %s\n", strerror (errno));
        goto error;
    }

    buf = malloc (size + 1);
    if (buf == NULL)
    {
        debug ("failed to malloc, %s\n", strerror (errno));
        goto error;
    }

    size = read (fd, buf, size);
    if (size < 0)
    {
        debug ("failed to read, %s\n", strerror (errno));
        goto error;
    }

    for (a = 0; a < size; a++)
        if (buf[a] == 0 || buf[a] == '\n')
            break;
    buf[a] = 0;

    ret = buf;
    debug ("got string from %s, %s\n", filename, ret);

  error:
    close (fd);
    if (ret == NULL && buf != NULL)
        free (buf);

    return ret;
}

char *autil_option_str_from_env (const char *basename)
{
    char *env;
    char envname[strlen (basename) + 16];

    sprintf (envname, "DEBUG_%s", basename);
    env = getenv (envname);
    if (env)
        return strdup (env);

    return NULL;
}

/* returns NULL if no option.
 * free() after use */
char *autil_option_str (const char *basename)
{
    char *ret;

    ret = autil_option_str_from_file (basename);
    if (!ret)
        ret = autil_option_str_from_env (basename);

    return ret;
}

int autil_option_int (const char *basename, int def)
{
    char *buf;
    int ret;

    buf = autil_option_str (basename);
    if (buf == NULL)
        return def;

    ret = atoi (buf);

    free (buf);

    debug ("got number from %s, %d\n", basename, ret);

    return ret;
}
