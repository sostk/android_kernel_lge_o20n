#ifndef _V4L2_VDEC_H
#define _V4L2_VDEC_H

#define MAX_VDEC_NUM 4
#define MAX_VDO_NUM 3

struct str_table {
	int id;
	const char *name;
};

struct vdec_vdo_info {
	unsigned int vdo_port;
	unsigned int vdo_connect;
};

struct vdec_info {
	unsigned int vtp;
	unsigned int vdec;
	unsigned int flag;
	unsigned int rand;
	unsigned int init;
};

struct v4l2_vdec {
	struct v4l2_device v4l2_vdec_dev;
	struct video_device *vdec_vdev;
	struct video_device *vdo_vdev[MAX_VDO_NUM];
	struct vdec_vdo_info vdo_info[MAX_VDEC_NUM];
	struct proc_dir_entry *vdec_proc_entry;
	struct vdec_info vdec_info;
};

struct v4l2_lge_picinfo_fr_res {
	unsigned short framerate_num;
	unsigned short framerate_den;
	unsigned short width;
	unsigned short height;
};
#endif
