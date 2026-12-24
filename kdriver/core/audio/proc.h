#ifndef _AUDIO_PROC_H_
#define _AUDIO_PROC_H_

#include <linux/fs.h>

int aproc_init (void);

extern struct proc_dir_entry *aproc_root;
extern struct file_operations aaudio_args_fops;
extern struct file_operations aaudio_seq_show_fops;

struct aaudio_args_arg
{
    void *arg;

    /* write to proc file */
    int (*callback) (void *arg, int, char **);

    /* read from proc file */
    int (*show) (void *arg, struct seq_file *m);
    const struct file_operations *read_fops;
};
extern struct file_operations aaudio_args_arg_fops;

int aproc_lc_trigger (int proc_num, const char *func_name, ...);
ssize_t aproc_lc_read (struct file *file, char __user * data, size_t size, loff_t * pos);
int aproc_lc_release (struct inode *inode, struct file *file);

int aud_call_funcsv (int dspnum, const char *fmt, va_list vargs);
int aud_call_funcs (int dspnum, const char *fmt, ...);

int aud_send_irq_cmd (int dsp, int cmd);

#endif
