#ifndef _LOCAL_PROC_H_
#define _LOCAL_PROC_H_

struct ipc;
struct vdec_priv;

int lproc_init(struct ipc *ipc);
int lproc_vdec_make(struct vdec_priv *p);
int lproc_vdec_rm(struct vdec_priv *p);
int lproc_vout_make(struct vdec_priv *p);
int lproc_vout_rm(struct vdec_priv *p);

#endif
