/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2017 by LG Electronics Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/init.h>
#include <linux/poll.h>

#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/errno.h>
#include <linux/err.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include <linux/dma-mapping.h>
#include <asm/cacheflush.h>

#include "ipc/adec_ipc.h"
#include "imc/aimc_internal.h"

#include "audio_imc_func.h"
#include "audio_uimc.h"
#include "module_list.h"

#include "log.h"

logm_define (aud_uimc, log_level_noti);
#define trace(fmt,args...)  logm_trace(aud_uimc,fmt,##args)
#define debug(fmt,args...)  logm_debug(aud_uimc,fmt,##args)
#define info(fmt,args...)   logm_info(aud_uimc,fmt,##args)
#define noti(fmt,args...)   logm_noti(aud_uimc,fmt,##args)
#define error(fmt,args...)  logm_error(aud_uimc,fmt,##args)

struct hma_shmem
{
    struct list_head list;

    unsigned long vaddr;
    unsigned int paddr;
};

struct priv
{
    struct list_head proc_list;

    struct mutex lock;

    char name[32];
    unsigned int number;
    struct list_head messages;
    wait_queue_head_t wq;

    struct aud_proc_info *processor;
    struct aud_mod_owner *mod_owner;

    struct mutex hma_shmem_lock;
    struct list_head hma_shmems;
};

struct imc_message
{
    struct list_head msg_list;

    IpcHeader header;
};

static DEFINE_MUTEX (processor_list_lock);
static LIST_HEAD (processor_list);
static bool uimc_noncached;
module_param (uimc_noncached, bool, 0644);

extern unsigned int AUDIO_GetMemBaseAddr (void);

static int open (struct inode *inode, struct file *filp)
{
    struct priv *priv;

    priv = kzalloc (sizeof (*priv), GFP_KERNEL);
    if (!priv)
        return -ENOMEM;
    mutex_init (&priv->lock);
    init_waitqueue_head (&priv->wq);

    priv->processor = aud_modlist_register_processor (priv, &priv->number);
    priv->mod_owner = aud_modlist_new_owner ("user_%p", priv);

    mutex_lock (&processor_list_lock);
    list_add (&priv->proc_list, &processor_list);
    mutex_unlock (&processor_list_lock);

    INIT_LIST_HEAD (&priv->messages);

    mutex_init (&priv->hma_shmem_lock);
    INIT_LIST_HEAD (&priv->hma_shmems);

    filp->private_data = priv;
    info ("open.. %d\n", priv->number);

    return 0;
}

static int release (struct inode *inode, struct file *filp)
{
    struct priv *priv = filp->private_data;
    struct hma_shmem *shmem;

    info ("release.. %d\n", priv->number);
    aud_modlist_unregister_processor (priv->processor);
    aud_modlist_del_owner (priv->mod_owner);

    mutex_lock (&processor_list_lock);
    list_del (&priv->proc_list);
    mutex_unlock (&processor_list_lock);

    while ((shmem = list_first_entry_or_null (&priv->hma_shmems, struct hma_shmem, list)))
    {
        list_del (&shmem->list);
        kfree (shmem);
    }

    kfree (priv);

    return 0;
}

static unsigned int poll (struct file *filp, struct poll_table_struct *pt)
{
    struct priv *priv = filp->private_data;

    poll_wait (filp, &priv->wq, pt);

    if (!list_empty (&priv->messages))
        return POLLIN | POLLRDNORM;

    return 0;
}

static int mmap (struct file *filp, struct vm_area_struct *vma)
{
    struct priv *priv = filp->private_data;
    unsigned long offset = vma->vm_pgoff << PAGE_SHIFT;
    unsigned long size = vma->vm_end - vma->vm_start;

    info ("priv:%p - pgoff 0x%lx(0x%lx), flags 0x%lx, vm_start 0x%lx, size %ld\n",
        priv, vma->vm_pgoff, offset, vma->vm_flags, vma->vm_start, size);

    if (UIMC_VMALLOC_MMAP_OFFSET <= offset)
    {
        /* vmalloc memory */
        offset = offset - UIMC_VMALLOC_MMAP_OFFSET + VMALLOC_START;
        if (offset >= VMALLOC_END)
        {
            error ("priv:%p, unknown page offset. %lx\n", priv, vma->vm_pgoff);
            return -ENXIO;
        }

        return remap_vmalloc_range (vma, (void *) offset, 0);
    }

    if (UIMC_HMA_MMAP_OFFSET <= offset)
    {
        int ret;

        offset -= UIMC_HMA_MMAP_OFFSET;
        offset += AUDIO_GetMemBaseAddr ();
        vma->vm_flags |= VM_IO | VM_DONTEXPAND | VM_DONTDUMP;
        if (unlikely (uimc_noncached))
            vma->vm_page_prot = pgprot_noncached (vma->vm_page_prot);

        ret = remap_pfn_range (vma, vma->vm_start, offset >> PAGE_SHIFT, size, vma->vm_page_prot);
        if (ret == 0)
        {
            struct hma_shmem *hma_shmem;

            /* This memory will be freed at release() or ioctl(_MUNMAP). */
            hma_shmem = kzalloc (sizeof (*hma_shmem), GFP_KERNEL);
            if (!hma_shmem)
            {
                error ("nomem for shmem %08lx(%08lx)\n", vma->vm_start, offset);
                return ret;
            }

            hma_shmem->vaddr = vma->vm_start;
            hma_shmem->paddr = offset;

            mutex_lock (&priv->hma_shmem_lock);
            list_add_tail (&hma_shmem->list, &priv->hma_shmems);
            mutex_unlock (&priv->hma_shmem_lock);
        }

        return ret;
    }

    error ("unknown offset. %lx\n", offset);
    return -ENXIO;
}

static int auimc_munmap (struct priv *priv, unsigned int offset)
{
    struct hma_shmem *shmem;
    unsigned int paddr;

    if (offset < UIMC_HMA_MMAP_OFFSET || UIMC_VMALLOC_MMAP_OFFSET <= offset)
    {
        error ("unknown offset for hma shmem. %08x\n", offset);
        return -EINVAL;
    }

    paddr = offset - UIMC_HMA_MMAP_OFFSET + AUDIO_GetMemBaseAddr ();

    mutex_lock (&priv->hma_shmem_lock);
    list_for_each_entry (shmem, &priv->hma_shmems, list)
    {
        if (shmem->paddr == paddr)
        {
            info ("remove mapping. paddr %08x, vaddr %lx\n", shmem->paddr, shmem->vaddr);
            list_del (&shmem->list);
            kfree (shmem);

            mutex_unlock (&priv->hma_shmem_lock);
            return 0;
        }
    }

    error ("unknown ptr to unmap. %08x, %08x\n", offset, paddr);
    mutex_unlock (&priv->hma_shmem_lock);

    return -EINVAL;
}

static int auimc_cache_sync (struct priv *priv, struct auimc_cache *cache)
{
    unsigned int size = cache->size;
    enum dma_data_direction dir;
    struct hma_shmem *selected_shmem, *shmem;
    unsigned int paddr;

    if (cache->shbuf_offset < UIMC_HMA_MMAP_OFFSET
        || UIMC_VMALLOC_MMAP_OFFSET <= cache->shbuf_offset)
    {
        error ("unknown offset for hma shmem. %08x\n", cache->shbuf_offset);
        return -EINVAL;
    }

    /* search hma_shmem */
    paddr = cache->shbuf_offset - UIMC_HMA_MMAP_OFFSET + AUDIO_GetMemBaseAddr ();
    selected_shmem = NULL;
    mutex_lock (&priv->hma_shmem_lock);
    list_for_each_entry (shmem, &priv->hma_shmems, list)
    {
        if (shmem->paddr == paddr)
        {
            selected_shmem = shmem;
            break;
        }
    }
    mutex_unlock (&priv->hma_shmem_lock);
    if (!selected_shmem)
    {
        error ("unknown offset. %08x\n", cache->shbuf_offset);
        return -EINVAL;
    }

    if (cache->direction == AUIMC_CACHE_FROMDEV)
        dir = DMA_FROM_DEVICE;
    else
        dir = DMA_TO_DEVICE;

    trace ("priv:%p shbuf_offset=%08x, offset=%08x, size=%u, %p, direction=%d\n",
        priv, cache->shbuf_offset, cache->offset, cache->size,
        (void *) (selected_shmem->vaddr + cache->offset), cache->direction);

    if (unlikely (uimc_noncached))
    {
        trace ("priv:%p, noncached.\n", priv);
        return 0;
    }

    __dma_map_area ((void *) (selected_shmem->vaddr + cache->offset), size, dir);
    return 0;
}

static int ipc_write (struct priv *priv, struct auimc_ipc_header *aipc)
{
    int rc;
    IpcHeader *h;

    h = kmalloc (sizeof (*h) + aipc->param_length, GFP_KERNEL);
    if (!h)
        return -ENOMEM;

    rc = copy_from_user (h, aipc->header, sizeof (*h) + aipc->param_length);
    if (rc)
    {
        error ("%s - copy_from_user failed. aipc->header:%p, paramLength:%d\n",
            priv->name, aipc->header, h->paramLength);
        rc = -EFAULT;
        goto exit;
    }

    if (aipc->param_length != h->paramLength)
    {
        error ("param len is different(%u, %u)\n", aipc->param_length, h->paramLength);
        rc = -EINVAL;
        goto exit;
    }

    trace ("%s - cmd %x, sender %x, target %x, target action %x\n",
        priv->name, h->cmd, h->senderInfo.sender, h->targetInfo.target, h->targetInfo.actionFlag);

    rc = AUDIO_IMC_ProcessUser (h);

  exit:
    kfree (h);

    return rc;

}

static int ipc_read (struct priv *priv, struct auimc_ipc_header *aipc)
{
    int rc;
    struct imc_message *msg;

    if (aipc->timeout == -1)
    {
        rc = wait_event_interruptible (priv->wq, !list_empty (&priv->messages));
        if (rc < 0)
            return rc;
    }
    else if (aipc->timeout > 0)
    {
        rc = wait_event_interruptible_timeout (priv->wq,
            !list_empty (&priv->messages), msecs_to_jiffies (aipc->timeout));
        if (rc == 0)
            return -ETIME;
        else if (rc < 0)
            return rc;
    }

    mutex_lock (&priv->lock);
    msg = list_first_entry_or_null (&priv->messages, struct imc_message, msg_list);
    if (msg)
    {
        IpcHeader *h = &msg->header;

        if (h->paramLength > aipc->param_length)
            rc = 0;
        else
        {
            rc = copy_to_user (aipc->header, h, sizeof (*h) + h->paramLength);
            if (rc)
            {
                error ("%s - copy_to_user failed. aipc->header:%p, paramLength:%d\n",
                    priv->name, aipc->header, h->paramLength);
                rc = -EFAULT;
            }
            else
            {
                list_del (&msg->msg_list);
                rc = sizeof (*h) + h->paramLength;
                kfree (msg);
            }
        }
    }
    else
        rc = -ENODATA;
    mutex_unlock (&priv->lock);

    return rc;
}

static int create_module (struct priv *priv, struct auimc_module *m)
{
    unsigned int uid;

    uid = aud_inst_create (priv->mod_owner, m->name, m->preferred_processor, 1);
    if (!uid)
    {
        error ("can't create module '%s'\n", m->name);
        return -EFAULT;
    }

    m->uid = uid;

    return 0;
}

static int destroy_module (struct priv *priv, unsigned int uid)
{
    aud_inst_destroy (priv->mod_owner, uid);

    return 0;
}

static int create_legacy_module (struct priv *priv, unsigned int uid)
{
    int ruid;

    ruid = aud_lm_create (priv->mod_owner, uid);
    if (ruid == -1)
        error ("can't create legacy module '%d'\n", uid);

    return ruid;
}

static int destroy_legacy_module (struct priv *priv, unsigned int uid)
{
    aud_lm_destroy (priv->mod_owner, uid);

    return 0;
}

static int connect_module (struct priv *priv, struct auimc_connect *c)
{
    return aud_inst_connect (priv->mod_owner, c->out_uid, c->out_port, c->in_uid, c->in_port, 1);
}

static int disconnect_module_output (struct priv *priv, struct auimc_disconnect *d)
{
    return aud_inst_disconnect_output (priv->mod_owner, d->uid, d->port);
}

static int disconnect_module_input (struct priv *priv, struct auimc_disconnect *d)
{
    return aud_inst_disconnect_input (priv->mod_owner, d->uid, d->port);
}

static int add_implement (struct priv *priv, struct auimc_implement *imp)
{
    imp->name[sizeof (imp->name) - 1] = 0;
    aud_modlist_register_impl (priv->processor, imp->name, imp->rank);

    return 0;
}

static int add_implement_port_buf_def (struct priv *priv, struct auimc_implement_port_buf_def *def)
{
    def->name[sizeof (def->name) - 1] = 0;
    aud_modlist_register_impl_port_buf_def (priv->processor, def->name, def->def_num,
        def->max_num_au, def->max_access_size);

    return 0;
}

static long ioctl (struct file *filp, unsigned int cmd, unsigned long arg)
{
    struct priv *priv = filp->private_data;

    union
    {
        struct auimc_info info;
        struct auimc_ipc_header header;
        struct auimc_module module;
        unsigned int uid;
        struct auimc_connect connect;
        struct auimc_disconnect disconnect;
        struct auimc_implement implement;
        struct auimc_implement_port_buf_def implement_port_buf_def;
        struct auimc_role role;
        struct auimc_cache cache;
        unsigned int offset;
    } a;
    long ret = 0;

    if (_IOC_TYPE (cmd) != AUIMC_IOC_MAGIC)
    {
        error ("unknown cmd. %x\n", cmd);
        return -ENOIOCTLCMD;
    }

    /* copy input data from user land */
    if (_IOC_DIR (cmd) & _IOC_WRITE)
    {
        int r;

        r = copy_from_user (&a, (void *) arg, _IOC_SIZE (cmd));
        if (r)
        {
            error ("copy_from_user failed. " "cmd %08x, arg %08lx\n", cmd, arg);
            return -EFAULT;
        }
    }

    switch (cmd)
    {
        case AUIMC_IO_GET_INFO:
            a.info.proc_id = priv->number;
            break;

        case AUIMC_IO_IPC_WRITE:
            ret = ipc_write (priv, &a.header);
            break;

        case AUIMC_IO_IPC_READ:
            ret = ipc_read (priv, &a.header);
            break;

        case AUIMC_IO_CREATE_MODULE:
            ret = create_module (priv, &a.module);
            break;

        case AUIMC_IO_DESTROY_MODULE:
            ret = destroy_module (priv, a.uid);
            break;

        case AUIMC_IO_CONNECT_MODULE:
            ret = connect_module (priv, &a.connect);
            break;

        case AUIMC_IO_DISCONNECT_MODULE_OUTPUT:
            ret = disconnect_module_output (priv, &a.disconnect);
            break;

        case AUIMC_IO_DISCONNECT_MODULE_INPUT:
            ret = disconnect_module_input (priv, &a.disconnect);
            break;

        case AUIMC_IO_ADD_IMPL:
            ret = add_implement (priv, &a.implement);
            break;

        case AUIMC_IO_ADD_IMPL_PORT_BUF_DEF:
            ret = add_implement_port_buf_def (priv, &a.implement_port_buf_def);
            break;

        case AUIMC_IO_CREATE_LEGACY_MODULE:
            a.uid = create_legacy_module (priv, a.uid);
            if (a.uid == -1)
                ret = -EINVAL;
            break;

        case AUIMC_IO_DESTROY_LEGACY_MODULE:
            ret = destroy_legacy_module (priv, a.uid);
            break;

        case AUIMC_IO_SET_ROLE:
            ret = aud_inst_role_set (priv->processor, a.role.uid, a.role.name);
            break;

        case AUIMC_IO_SEARCH_ROLE:
            a.role.uid = aud_inst_role_search (a.role.name);
            if (a.role.uid == 0)
                ret = -EINVAL;
            break;

        case AUIMC_IO_CACHE_SYNC:
            ret = auimc_cache_sync (priv, &a.cache);
            break;

        case AUIMC_IO_MUNMAP:
            ret = auimc_munmap (priv, a.offset);
            break;

        default:
            error ("unknown cmd. %x\n", cmd);
            ret = -ENOIOCTLCMD;
            break;
    }

    /* copy output data to user land */
    if (ret >= 0 && _IOC_DIR (cmd) & _IOC_READ)
    {
        int r;

        r = copy_to_user ((void *) arg, &a, _IOC_SIZE (cmd));
        if (r)
        {
            error ("copy_to_user failed. " "cmd %08x, arg %08lx\n", cmd, arg);
            return -EFAULT;
        }
    }

    trace ("cmd = %08x (cmd_idx=%d) ret %lx\n", cmd, _IOC_NR (cmd), ret);
    return ret;
}

#ifdef CONFIG_COMPAT
static long compat_ioctl (struct file *filp, unsigned int cmd, unsigned long arg)
{
    switch (cmd)
    {
        case AUIMC_IO_IPC_READ:
        case AUIMC_IO_IPC_WRITE:
        {
            struct auimc_ipc_header header;
            int r;

            r = copy_from_user (&header, (void *) arg, sizeof (header));
            if (r)
            {
                error ("cmd 0x%x, %d\n", cmd, r);
                return -EFAULT;
            }
            header.header = compat_ptr (header.compat_data);
            r = copy_to_user ((void *) arg, &header, sizeof (header));
            if (r)
            {
                error ("cmd 0x%x, %d\n", cmd, r);
                return -EFAULT;
            }

            break;
        }

        default:
            break;
    }
    return ioctl (filp, cmd, arg);
}
#endif

struct file_operations aud_uimc_fops = {
    .owner = THIS_MODULE,
    .open = open,
    .release = release,
    .poll = poll,
    .mmap = mmap,
    .unlocked_ioctl = ioctl,
#ifdef CONFIG_COMPAT
    .compat_ioctl = compat_ioctl,
#endif
};

int auimc_post_imc (int processor_number, IpcHeader * header, void *param)
{
    struct priv *priv;
    struct imc_message *message = NULL;

    mutex_lock (&processor_list_lock);
    list_for_each_entry (priv, &processor_list, proc_list)
    {
        mutex_lock (&priv->lock);
        if (priv->number == processor_number)
        {
            message = kzalloc (sizeof (*message) + header->paramLength, GFP_KERNEL);
            if (!message)
            {
                error ("no mem. %d\n", header->paramLength);

                mutex_unlock (&priv->lock);
                mutex_unlock (&processor_list_lock);
                return -ENOMEM;
            }

            memcpy (&message->header, header, sizeof (*header));
            if (header->paramLength)
                memcpy (message->header.param, param, header->paramLength);

            list_add_tail (&message->msg_list, &priv->messages);
            wake_up_all (&priv->wq);

            debug ("message posted on %d\n", processor_number);

            mutex_unlock (&priv->lock);
            mutex_unlock (&processor_list_lock);

            return 0;
        }
        mutex_unlock (&priv->lock);
    }

    error ("no such processor number. %d, cmd %x, sender %x, target %x, length %x\n",
        processor_number, header->cmd, header->senderInfo.sender,
        header->targetInfo.target, header->paramLength);
    mutex_unlock (&processor_list_lock);
    return -EIO;
}

EXPORT_SYMBOL (auimc_post_imc);

int __init aud_uimc_init (void)
{
    extern int aud_modlist_init (void);

    int err = 0;

    err = aud_modlist_init ();
    if (err < 0)
        return err;

    return 0;
}

void __exit aud_uimc_exit (void)
{
    extern void aud_modlist_exit (void);

    aud_modlist_exit ();
}
