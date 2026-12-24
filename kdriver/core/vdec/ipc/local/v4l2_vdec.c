#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/wait.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/slab.h>
#include <linux/poll.h>
#include <linux/uaccess.h>
#include <linux/io.h>
#include <linux/platform_device.h>
#include <linux/dma-mapping.h>
#include <linux/version.h>
#include <linux/crc32.h>

#include <asm/cacheflush.h>

#include <linux/v4l2-ext/videodev2-ext.h>
#include <linux/v4l2-ext/v4l2-controls-ext.h>

#include <media/v4l2-ctrls.h>
#include <media/v4l2-device.h>
#include <media/v4l2-event.h>
#include <media/v4l2-ioctl.h>
#include <media/videobuf2-v4l2.h>

#include "include/vdec_kapi.h"
#include "include/vo_kapi.h"

#include "fwload.h"

#include "hma_alloc.h"
#include "ipc.h"
#include "ipc_vdec.h"
#include "local/ipc_local_common.h"
#include "local/proc.h"
#include "call.h"

#include "audio_kapi_renderer.h"

#include "log.h"

#include "local/v4l2_vdec.h"

logm_define(v4l2_vdec, log_level_noti);
static DEFINE_MUTEX(current_vdec_fh_lock);

#define DISPLAY_DELAY 150
#define MATCH_RANGE 5000
#define FH_ID 0xDECDEC00
#define MAX_USERDATA_CNT 16
#define VDEC_NOTI_RETRY_CNT 16

enum DECODING_SPEED {
	DECODING_SPEED_PAUSE = 0,
	DECODING_SPEED_SLOW = 500,
	DECODING_SPEED_NORMAL = 1000,
	DECODING_SPEED_X2 = 2000,
};

enum DISPLAY_SPEED {
	DISPLAY_SPEED_PAUSE = 0x00000,
	DISPLAY_SPEED_SLOW = 0x08000,
	DISPLAY_SPEED_NORMAL = 0x10000,
	DISPLAY_SPEED_X2 = 0x20000,
};

enum DECODE_MODE { DECODE_MODE_I = 1, DECODE_MODE_IP, DECODE_MODE_ALL };

enum LIPSYNC_MASTER_MODE {
	LIPSYNC_ADEC_MASTER = 1,
};

extern struct ipc *ipc;

struct vdec_handle {
	int port;
	int input;
	int output;
	int sync_on;
	int match_range;
	int fast_iframe;
	int frame_advanced;
	int speed;
	int decode_mode;
	int freeze;
	int pvr;
	int hfr_type;
	int max_temporal_id;
	int display_offset;
	int display_offset_set;
	LX_VDEC_CODEC_T codec;
	int drip_dec;
	unsigned int fourcc;
	int retry_count;
	int no_stc;
	int adec_master;
	int adec_ch;
	int got_first_displayed_event;
	int direct_mode;
	LX_VDEC_FREEZE_PTS_T freeze_pts;
	unsigned long long freeze_target_pts;
};

struct vdec_fh {
	struct v4l2_fh fh;
	struct vdec_priv *vdec_priv;
	struct vdec_handle vdec_h;
	unsigned int fh_id;
	char proc_status[16];
	struct file *file;
	struct mutex vdec_priv_lock;
};

typedef struct _fourcc {
	unsigned int fourcc;
	LX_VDEC_CODEC_T codec;
} fourcc_t;

/* TOBE removed */
typedef struct v4l2_vdec_ext_DPB_CAPTURE {
	__u32 command;		// control commands for VDEC Decoded Picture Buffer
						// 0: Unfreeze the fronzen VDEC
						// 1: Freeze VDEC based on target PTS
						// 2: Enable  the Hash/CRC generation whenever the
						//    FrameType Event occurs
						// 3: Disable the Hash/CRC generation
	__u64 target_pts;	// 33 bits target PTS
	__u32 bFrozen;		// current VDEC is fronzen or not
	__u32 hashValue;	// unique value which represents the video pattern of
						// the frozen video frame
} vdec_dpb_capture_t;

static int v4l2_vdec_noti_check_cnt;
module_param(v4l2_vdec_noti_check_cnt, int, 0644);

static int vdo_db[16] = { -1, -1, -1, -1, -1, -1, -1, -1,
						  -1, -1, -1, -1, -1, -1, -1, -1 };
extern struct workqueue_struct *v4l2_vdec_wq;

static fourcc_t const __fourcc_db[] = {
	/* clang-format off */
	{V4L2_PIX_FMT_H264,            LX_VDEC_CODEC_H264_HP,},
	{V4L2_PIX_FMT_H264_MVC,        LX_VDEC_CODEC_H264_MVC,},
	{V4L2_PIX_FMT_H263,            LX_VDEC_CODEC_H263_SORENSON,},
	{V4L2_PIX_FMT_MPEG,            LX_VDEC_CODEC_MPEG2_HP,}, //TODO: remove
	{V4L2_PIX_FMT_MPEG2,           LX_VDEC_CODEC_MPEG2_HP,},
	{V4L2_PIX_FMT_MPEG4,           LX_VDEC_CODEC_MPEG4_ASP,},
	{v4l2_fourcc('C','A','V','S'), LX_VDEC_CODEC_AVS,},
	{V4L2_PIX_FMT_VP8,             LX_VDEC_CODEC_VP8,},
	{v4l2_fourcc('H','2','6','5'), LX_VDEC_CODEC_HEVC,},
	{v4l2_fourcc('H','E','V','C'), LX_VDEC_CODEC_HEVC,},
	{v4l2_fourcc('A','V','S','2'), LX_VDEC_CODEC_AVS2,},
	{v4l2_fourcc('V','P','9','0'), LX_VDEC_CODEC_VP9,},
	{v4l2_fourcc('A','V','0','1'), LX_VDEC_CODEC_AV1,},
	{0,                            LX_VDEC_CODEC_INVALID,},
	/* clang-format on */
};

enum v4l2_vdec_stream_state { STREAM_OFF, STREAM_ON };

struct _userdata_list {
	unsigned char *userdata;
	unsigned int size;
	unsigned int id;
	struct list_head node;
};

static int vdec_streamon(struct vdec_fh *fh);
static int vdec_streamoff(struct file *file, struct vdec_fh *fh);
static int vdec_ioctl_ipc(struct vdec_priv *p, unsigned int cmd,
						  unsigned long arg);

static struct vdec_fh *current_vdec_fh;
static void set_current_vdec_fh(struct vdec_fh *fh)
{
	mutex_lock(&current_vdec_fh_lock);
	current_vdec_fh = fh;
	mutex_unlock(&current_vdec_fh_lock);
}

static struct vdec_fh *get_current_vdec_fh(void)
{
	struct vdec_fh *p_fh;

	mutex_lock(&current_vdec_fh_lock);
	p_fh = current_vdec_fh;
	mutex_unlock(&current_vdec_fh_lock);

	return p_fh;
}

int v4l2_vdec_suspend(struct device *dev)
{
	struct vdec_fh *fh = get_current_vdec_fh();

	logm_info(v4l2_vdec, "suspend\n");

	if (fh) {
		if (fh->vdec_priv && (fh->vdec_priv->v4l2_vdec_status != STREAM_OFF)) {
			logm_noti(v4l2_vdec, "streamoff b4 suspend\n");
			vdec_streamoff(fh->file, fh);
		}
	}
	return 0;
}

void v4l2_vdec_set_vdo(int vdec, int vdo)
{
	struct vdec_fh *fh = get_current_vdec_fh();

	if (fh && fh->vdec_priv) {
		struct list_head *now, *q;
		struct vdec_priv *p = fh->vdec_priv;

		list_for_each_safe (now, q, &p->vdec_video_dev->fh_list) {
			struct v4l2_fh *entry = NULL;
			struct vdec_fh *vdec_fh = NULL;

			entry = list_entry(now, struct v4l2_fh, list);
			vdec_fh = (struct vdec_fh *)entry;

			/* find vdec_fh instance by port number */
			if ((vdec == vdec_fh->vdec_h.port) && vdec_fh->fh_id == FH_ID) {
				int ret = 0;
				LX_VDEC_OUTPUT_PORT vdo_port;
				struct vdec_priv *v_priv = vdec_fh->vdec_priv;
				;

				if (v_priv) {
					/* it means disconnection when vdo is -1. */
					vdo_port.wid = (vdo != -1) ? vdo : vdo_db[vdec];
					vdo_port.connect = (vdo != -1) ? 1 : 0;

					logm_info(v4l2_vdec, "fh:%p, vdec %d -> vdo %d\n", fh, vdec,
							  vdo);
					ret = vdec_ioctl_ipc(v_priv, LX_VDEC_SET_VDO_PORT,
										 (unsigned long)&vdo_port);
				}
				break;
			}
		}
	}

	vdo_db[vdec] = vdo;

	logm_info(v4l2_vdec, "vdec %d -> vdo %d\n", vdec, vdo);
}
EXPORT_SYMBOL(v4l2_vdec_set_vdo);

#define V4L2_CID_EXT_VDEC_CTRL(id)                                             \
	{                                                                          \
		V4L2_CID_EXT_VDEC_##id, #id                                            \
	}

static const struct str_table _v4l2_vdec_ctrl[] = {
	{ 0, "UNKNOWN" },
	V4L2_CID_EXT_VDEC_CTRL(CHANNEL),
	V4L2_CID_EXT_VDEC_CTRL(VTP_PORT),
	V4L2_CID_EXT_VDEC_CTRL(RESETTING),
	V4L2_CID_EXT_VDEC_CTRL(VDO_PORT),
	V4L2_CID_EXT_VDEC_CTRL(AV_SYNC),
	V4L2_CID_EXT_VDEC_CTRL(FRAME_ADVANCE),
	V4L2_CID_EXT_VDEC_CTRL(DECODING_SPEED),
	V4L2_CID_EXT_VDEC_CTRL(DECODE_MODE),
	V4L2_CID_EXT_VDEC_CTRL(FREEZE_MODE),
	V4L2_CID_EXT_VDEC_CTRL(DECODER_VERSION),
	V4L2_CID_EXT_VDEC_CTRL(KR_DUAL_3D_MODE),
	V4L2_CID_EXT_VDEC_CTRL(STC_MODE),
	V4L2_CID_EXT_VDEC_CTRL(AUDIO_CHANNEL),
	V4L2_CID_EXT_VDEC_CTRL(DISPLAY_DELAY),
	V4L2_CID_EXT_VDEC_CTRL(LIPSYNC_MASTER),
	V4L2_CID_EXT_VDEC_CTRL(VSYNC_THRESHOLD),
	V4L2_CID_EXT_VDEC_CTRL(PVR_MODE),
	V4L2_CID_EXT_VDEC_CTRL(FAST_IFRAME_MODE),
	V4L2_CID_EXT_VDEC_CTRL(HFR_TYPE),
	V4L2_CID_EXT_VDEC_CTRL(TEMPORAL_ID_MAX),
	V4L2_CID_EXT_VDEC_CTRL(DIRECT_MODE),
	V4L2_CID_EXT_VDEC_CTRL(USER_EVENT_DATA),
	V4L2_CID_EXT_VDEC_CTRL(PICINFO_EVENT_DATA),
	V4L2_CID_EXT_VDEC_CTRL(DECODER_STATUS),
	V4L2_CID_EXT_VDEC_CTRL(STREAM_INFO),
	V4L2_CID_EXT_VDEC_CTRL(DIRECT_ESDATA),
	V4L2_CID_EXT_VDEC_CTRL(VIDEO_INFO),
	V4L2_CID_EXT_VDEC_CTRL(DRIPDEC_MODE),
	V4L2_CID_EXT_VDEC_CTRL(DRIPDEC_PICTURE),
	V4L2_CID_EXT_VDEC_CTRL(PICINFO_EVENT_DATA_EXT),
	V4L2_CID_EXT_VDEC_CTRL(ECP_INFO_NOTI),
	V4L2_CID_EXT_VDEC_CTRL(ECP_OFFSET),
	V4L2_CID_EXT_VDEC_CTRL(ECP_SIZE),
};

static const char *ctrl_id_to_str(int id)
{
	int i;

	for (i = 0; i < sizeof(_v4l2_vdec_ctrl) / sizeof(_v4l2_vdec_ctrl[0]); i++) {
		if (_v4l2_vdec_ctrl[i].id == id)
			return _v4l2_vdec_ctrl[i].name;
	}
	return _v4l2_vdec_ctrl[0].name;
}

static int vdec_ioctl_ipc(struct vdec_priv *p, unsigned int cmd,
						  unsigned long arg)
{
	int ret, call_ret, dir;
	unsigned int *data;

	logm_trace(v4l2_vdec, "vdec:%x, cmd = %08x (nr=%d)\n", p->vdec, cmd,
			   _IOC_NR(cmd));

	if (_IOC_TYPE(cmd) != LX_VDEC_IOC_MAGIC) {
		logm_warning(v4l2_vdec, "invalid type. %x(%x)\n", cmd, _IOC_TYPE(cmd));
		return -ENOIOCTLCMD;
	}

	if (cmd == LX_VDEC_PUT_ES_BUFFER || cmd == LX_VDEC_PUT_ES_BUFFER_NAL_LIST) {
		if (p->cpb.addr && p->cpb_vaddr) {
			union _es_data es_data;

			ret = copy_from_user(&es_data, (void *)arg, _IOC_SIZE(cmd));
			if (ret) {
				logm_warning(v4l2_vdec, "vdec:%x, copy_from_user\n", p->vdec);
				return -EFAULT;
			} else {
				logm_debug(v4l2_vdec, "vdec:%x, cache to device. %lx, %x, %d\n",
						   p->vdec, p->cpb_vaddr, es_data.es_data.buf1_offset,
						   es_data.es_data.buf1_size);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 3)
				__dma_map_area(
						(void *)(p->cpb_vaddr + es_data.es_data.buf1_offset),
						es_data.es_data.buf1_size, DMA_TO_DEVICE);
#else
				dmac_map_area(
						(void *)(p->cpb_vaddr + es_data.es_data.buf1_offset),
						es_data.es_data.buf1_size, DMA_TO_DEVICE);
#endif
#ifndef __aarch64__
				outer_clean_range(
						(phys_addr_t)p->cpb.addr + es_data.es_data.buf1_offset,
						(phys_addr_t)p->cpb.addr + es_data.es_data.buf1_offset +
								es_data.es_data.buf1_size);
#endif
				if (es_data.es_data.buf2_size > 0) {
					logm_debug(v4l2_vdec,
							   "vdec:%x, cache to device. %lx, %x, %d\n",
							   p->vdec, p->cpb_vaddr,
							   es_data.es_data.buf2_offset,
							   es_data.es_data.buf2_size);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 3)
					__dma_map_area((void *)(p->cpb_vaddr +
											es_data.es_data.buf2_offset),
								   es_data.es_data.buf2_size, DMA_TO_DEVICE);
#else
					dmac_map_area((void *)(p->cpb_vaddr +
										   es_data.es_data.buf2_offset),
								  es_data.es_data.buf2_size, DMA_TO_DEVICE);
#endif
#ifndef __aarch64__
					outer_clean_range((phys_addr_t)p->cpb.addr +
											  es_data.es_data.buf2_offset,
									  (phys_addr_t)p->cpb.addr +
											  es_data.es_data.buf2_offset +
											  es_data.es_data.buf2_size);
#endif
				}
			}
		} else
			logm_warning(v4l2_vdec, "vdec:%x, Oops\n", p->vdec);
	}

	/* make IPC command and copy argument to parameter area */
	dir = IPC_CALL_DATA_DIR_WR;
	data = kcalloc(8 + _IOC_SIZE(cmd), 1, GFP_KERNEL);
	if (!data) {
		logm_warning(v4l2_vdec, "kcalloc failed for ipc argument\n");
		return -ENOMEM;
	}

	data[0] = cmd;
	data[1] = (unsigned int)arg;
	if (_IOC_SIZE(cmd) > 0) {
		if (_IOC_DIR(cmd) & _IOC_WRITE)
			memcpy(data + 2, (void *)arg, _IOC_SIZE(cmd));
		else
			memset(data + 2, 0, _IOC_SIZE(cmd));

		if (_IOC_DIR(cmd) & _IOC_READ)
			dir |= IPC_CALL_DATA_DIR_RD;
	}

	/* call IPC */
	ret = 0;
	call_ret = ipc_call(ipc, p->vdec, ipc_vdec_ioctl, (void *)data,
						8 + _IOC_SIZE(cmd), dir, &ret);
	if (call_ret < 0) {
		logm_error(v4l2_vdec, "call failed\n");
		ret = call_ret;
		goto done;
	}

	/* copy the argument */
	if (_IOC_SIZE(cmd) > 0 && _IOC_DIR(cmd) & _IOC_READ)
		memcpy((void *)arg, data + 2, _IOC_SIZE(cmd));

	switch (cmd) {
	case LX_VDEC_GET_NOTI_INFO:
	case LX_VDEC_GET_NOTI_INFO_WAIT: {
		if (!p->noti.addr) {
			phys_addr_t phys;

			logm_info(v4l2_vdec, "vdec:%x, update noti address\n", p->vdec);
			memcpy(&p->noti, data + 2, sizeof(p->noti));
			logm_info(v4l2_vdec, "vdec:%x, head %d, tail %d\n", p->vdec,
					  p->noti.write_offset, p->noti.read_offset);

			phys = ipc_vdec_to_phys(ipc, p->noti.addr);
			logm_info(v4l2_vdec, "vdec:%x, noti 0x%x(%pap), size %d\n", p->vdec,
					  p->noti.addr, &phys, p->noti.size);

			if (!phys) {
				logm_error(v4l2_vdec, "vdec:%x, invalid phys address\n",
						   p->vdec);
				ret = -EFAULT;
				goto done;
			}

			p->noti_vaddr = hma_map(phys, p->noti.size);
			p->noti.addr = phys;
		}
		break;
	}

	case LX_VDEC_GET_CPB_INFO: {
		if (!p->cpb.addr) {
			logm_info(v4l2_vdec, "vdec:%x, update cpb address\n", p->vdec);
			memcpy(&p->cpb, data + 2, sizeof(p->cpb));
			logm_info(v4l2_vdec, "vdec:%x, cpb 0x%x, size %d\n", p->vdec,
					  p->cpb.addr, p->cpb.size);
		}
		break;
	}

	default:
		break;
	}

done:
	kfree(data);

	return ret;
}

static void vdec_cut_basetime(struct vdec_fh *fh)
{
	int ret = 0;
	struct vo_basetime basetime;
	LX_VDEC_STC_T stc;
	struct vdec_priv *p = fh->vdec_priv;

	ret = vdec_ioctl_ipc(p, LX_VDEC_GET_GLOBAL_STC, (unsigned long)&stc);
	basetime.base_stc = stc.stc;
	basetime.base_pts = p->decoded_buf.pts;
	ret = vdec_ioctl_ipc(p, LX_VDEC_SET_BASETIME, (unsigned long)&basetime);
}

static void vdec_set_speed(struct vdec_fh *fh, int speed)
{
	int ret = 0;
	struct vdec_priv *p = fh->vdec_priv;

	switch (speed) {
	case DECODING_SPEED_NORMAL: {
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_DISPLAY_OFFSET,
							 fh->vdec_h.display_offset +
									 fh->vdec_h.display_offset_set);

		if (!fh->vdec_h.no_stc)
			ret = vdec_ioctl_ipc(p, LX_VDEC_SET_CLOCK_SOURCE, fh->vdec_h.input);
		else {
			if (fh->vdec_h.adec_master)
				ret = vdec_ioctl_ipc(p, LX_VDEC_ADD_FLAGS,
									 lx_vdec_flags_adec_master);

			vdec_cut_basetime(fh);
		}
		ret = vdec_ioctl_ipc(p, LX_VDEC_DISPLAY_SYNC, !fh->vdec_h.sync_on);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_SPEED, DISPLAY_SPEED_NORMAL);
		break;
	}

	case DECODING_SPEED_X2: {
		vdec_cut_basetime(fh);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_DISPLAY_OFFSET, 0);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_CLOCK_SOURCE, -1);
		ret = vdec_ioctl_ipc(p, LX_VDEC_DISPLAY_SYNC,
							 LX_VDEC_DISPLAY_SYNC_MATCH);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_SPEED, DISPLAY_SPEED_X2);
		break;
	}

	case DECODING_SPEED_SLOW: {
		if (fh->vdec_h.no_stc) {
			ret = vdec_ioctl_ipc(p, LX_VDEC_DEL_FLAGS,
								 lx_vdec_flags_adec_master);
		}
		vdec_cut_basetime(fh);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_CLOCK_SOURCE, -1);
		ret = vdec_ioctl_ipc(p, LX_VDEC_DISPLAY_SYNC,
							 LX_VDEC_DISPLAY_SYNC_MATCH);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_SPEED, DISPLAY_SPEED_SLOW);
		break;
	}

	case DECODING_SPEED_PAUSE: {
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_SPEED, DISPLAY_SPEED_PAUSE);
		break;
	}

	default:
		break;
	}
}

static int read_buffer(struct vdec_priv *p, unsigned int unit_size, int tail,
					   void *buf)
{
	int count1, count2;

	if (tail + unit_size <= p->noti.size) {
		count1 = unit_size;
		count2 = 0;
	} else {
		count1 = p->noti.size - tail;
		count2 = unit_size - count1;

		if (count2 >= p->noti.size) {
			logm_error(v4l2_vdec, "vdec:%x, wrong noti size %d %d\n", p->vdec,
					   tail, p->noti.size);
			return -1;
		}
	}

	memcpy(buf, p->noti_vaddr + tail, count1);
	if (count2)
		memcpy(buf + count1, p->noti_vaddr, count2);

	return 0;
}

static int parse_noti_buffer(struct vdec_priv *p, unsigned int unit_size,
							 int tail, void *buf)
{
	unsigned int id;
	struct v4l2_event evt;
	unsigned long flag;
	struct vdec_fh *fh = (struct vdec_fh *)(p->priv);

	memcpy(&id, buf, 4);
	logm_debug(v4l2_vdec, "vdec:%x, id %x (%c%c%c%c) size %d\n", p->vdec, id,
			   (id >> 0) & 0xff, (id >> 8) & 0xff, (id >> 16) & 0xff,
			   (id >> 24) & 0xff, unit_size - 4);

	memset(&evt, 0, sizeof(evt));

	/* parse notification and convert to v4l2_event */
	switch (id) {
	case LX_VDEC_READ_MAGIC2('D', 'I', 'S', 'P'): {
		decoded_buffer_t *cur_buf;
		cur_buf = (decoded_buffer_t *)(buf + 4);

		spin_lock_irqsave(&p->displayed_buf_lock, flag);
		memcpy(&p->displayed_buf, buf + 4,
			   offsetof(decoded_buffer_t, __kernel_start));
		spin_unlock_irqrestore(&p->displayed_buf_lock, flag);

		if (unlikely(p->displayed_count == 0) &&
			logm_enabled(v4l2_vdec, log_level_noti)) {
			struct list_head *now, *q;
			struct vdec_fh *vdec_fh;

			list_for_each_safe (now, q, &p->vdec_video_dev->fh_list) {
				struct v4l2_fh *entry = NULL;

				entry = list_entry(now, struct v4l2_fh, list);
				vdec_fh = (struct vdec_fh *)entry;
				if (vdec_fh->vdec_h.port == p->port &&
					vdec_fh->fh_id == FH_ID) {
					vdec_fh->vdec_h.got_first_displayed_event = 1;
					logm_noti(
							v4l2_vdec,
							"fh:%p, vdec:%x display queue event (%dx%d) (%d/%d)\n",
							vdec_fh, p->vdec, cur_buf->width, cur_buf->height,
							cur_buf->framerate_num, cur_buf->framerate_den);
					break;
				}
			}
		} else {
			logm_debug(v4l2_vdec,
					   "vdec:%x display queue event (%dx%d) (%d/%d)\n", p->vdec,
					   cur_buf->width, cur_buf->height, cur_buf->framerate_num,
					   cur_buf->framerate_den);
		}

		p->displayed_count++;
		evt.type = V4L2_EVENT_PRIVATE_EXT_VDEC_EVENT;
		evt.id = V4L2_SUB_EXT_VDEC_PICINFO;
		v4l2_event_queue_fh(&fh->fh, &evt);
		logm_debug(v4l2_vdec, "vdec:%x, V4L2_SUB_EXT_VDEC_PICINFO (count:%d)\n",
				   p->vdec, p->displayed_count);
		break;
	}

	case LX_VDEC_READ_MAGIC2('D', 'E', 'C', 'O'): {
		unsigned long long pts = -1;

		spin_lock_irqsave(&p->decoded_buf_lock, flag);
		memcpy(&p->decoded_buf, buf + 4,
			   offsetof(decoded_buffer_t, __kernel_start));
		spin_unlock_irqrestore(&p->decoded_buf_lock, flag);

		evt.type = V4L2_EVENT_PRIVATE_EXT_VDEC_EVENT;
		evt.id = V4L2_SUB_EXT_VDEC_FRAME;

		p->decoded_count++;
		pts = p->decoded_buf.pts;
		/* copy 5 bytes for 33bit pts */
		memcpy(&evt.u.data[1], &pts, 5);

		switch (p->decoded_buf.picture_type) {
		case decoded_buffer_picture_type_i:
		case decoded_buffer_picture_type_p:
		case decoded_buffer_picture_type_b:
			evt.u.data[0] = p->decoded_buf.picture_type + 1;
			break;
		default:
			evt.u.data[0] = decoded_buffer_picture_type_b + 1;
			break;
		}

		if (p->decoded_count == 1 ||
			p->decoded_buf.picture_type == decoded_buffer_picture_type_i) {
			struct v4l2_event evt_seq = {
				0,
			};

			evt_seq.type = V4L2_EVENT_PRIVATE_EXT_VDEC_EVENT;
			evt_seq.id = V4L2_SUB_EXT_VDEC_FRAME;
			evt_seq.u.data[0] = 0;

			memcpy(&evt_seq.u.data[1], &pts, 5);
			v4l2_event_queue_fh(&fh->fh, &evt_seq);
		} else if (p->decoded_count == 2) {
			struct list_head *now, *q;
			struct vdec_fh *vdec_fh;

			list_for_each_safe (now, q, &p->vdec_video_dev->fh_list) {
				struct v4l2_fh *entry = NULL;
				entry = list_entry(now, struct v4l2_fh, list);
				vdec_fh = (struct vdec_fh *)entry;
				if (vdec_fh->vdec_h.port == p->port &&
					vdec_fh->fh_id == FH_ID) {
					/* set speed after vdisp was opened */
					vdec_set_speed(vdec_fh, vdec_fh->vdec_h.speed);
					logm_info(v4l2_vdec, "port %d, set speed %d\n", p->port,
							  vdec_fh->vdec_h.speed);
					break;
				}
			}
		}

		if (unlikely(p->decoded_count == 1)) {
			logm_noti(v4l2_vdec, "vdec:%x frame event pts %09llx\n", p->vdec,
					  pts);
		}

		v4l2_event_queue_fh(&fh->fh, &evt);

		logm_debug(v4l2_vdec, "vdec:%x, V4L2_SUB_EXT_VDEC_FRAME (count:%d)\n",
				   p->vdec, p->decoded_count);
		break;
	}

	case LX_VDEC_READ_MAGIC2('U', 'S', 'R', 'D'): {
		struct list_head *now, *q;
		unsigned int cnt = 0;
		static unsigned int usrd_id = 0;
		unsigned char pic_type, rpt_ff, top_ff;
		struct _userdata_list *new;

		spin_lock_irqsave(&p->userdata_list_lock, flag);
		list_for_each_safe (now, q, &p->userdata_list) {
			cnt++;
		}
		logm_debug(v4l2_vdec, "vdec:%x, userdata cnt %d\n", p->vdec, cnt);

		// check max userdata list count
		if (cnt >= MAX_USERDATA_CNT) {
			struct _userdata_list *userdata;
			userdata = list_first_entry_or_null(&p->userdata_list,
												struct _userdata_list, node);
			if (userdata) {
				logm_debug(v4l2_vdec, "vdec:%x, userdata del id %d\n", p->vdec,
						   userdata->id);
				list_del(&userdata->node);
				kfree(userdata->userdata);
				kfree(userdata);
			}
		}
		spin_unlock_irqrestore(&p->userdata_list_lock, flag);

		new = kmalloc(sizeof(struct _userdata_list), GFP_KERNEL);
		if (!new) {
			logm_error(v4l2_vdec, "vdec:%x, no mem\n", p->vdec);
			break;
		}

		new->userdata = kmalloc(unit_size - 4, GFP_KERNEL);
		if (!new->userdata) {
			logm_error(v4l2_vdec, "vdec:%x, no mem\n", p->vdec);
			kfree(new);
			break;
		}

		INIT_LIST_HEAD(&new->node);
		memcpy(new->userdata, buf + 4, unit_size - 4);
		new->size = unit_size - 4;
		new->id = usrd_id++;

		spin_lock_irqsave(&p->userdata_list_lock, flag);
		list_add_tail(&new->node, &p->userdata_list);
		spin_unlock_irqrestore(&p->userdata_list_lock, flag);
		logm_debug(v4l2_vdec, "vdec:%x, id %d\n", p->vdec, new->id);

		pic_type = p->decoded_buf.picture_type + 1;
		rpt_ff = (p->decoded_buf.display_period == 3);
		top_ff = (p->decoded_buf.interlace == 0);

		memcpy(&evt.u.data[0], &new->size, sizeof(unsigned int));
		memcpy(&evt.u.data[4], &pic_type, sizeof(unsigned char));
		memcpy(&evt.u.data[5], &rpt_ff, sizeof(unsigned char));
		memcpy(&evt.u.data[6], &top_ff, sizeof(unsigned char));
		logm_trace(v4l2_vdec, "vdec:%x, size %d, %d %d %d\n", p->vdec,
				   new->size, pic_type, rpt_ff, top_ff);

		evt.type = V4L2_EVENT_PRIVATE_EXT_VDEC_EVENT;
		evt.id = V4L2_SUB_EXT_VDEC_USERDATA;
		v4l2_event_queue_fh(&fh->fh, &evt);
		logm_trace(v4l2_vdec, "vdec:%x, V4L2_SUB_EXT_VDEC_USERDATA\n", p->vdec);
		break;
	}

	default:
		logm_debug(v4l2_vdec, "vdec:%x, unkown id %x (%c%c%c%c) size %d\n",
				   p->vdec, id, (id >> 0) & 0xff, (id >> 8) & 0xff,
				   (id >> 16) & 0xff, (id >> 24) & 0xff, unit_size - 4);
		break;
	}
	return 0;
}

static int read_notifications(struct vdec_priv *p)
{
	int head, tail;
	int ret = 0;
	void *read_buf = NULL;
	int check_cnt = 0;

	unsigned int unit_size;
	LX_VDEC_BUFFER_INFO_T info;

check_again:
	if (p->v4l2_vdec_status == STREAM_OFF)
		return 0;

	ret = vdec_ioctl_ipc(p, LX_VDEC_GET_NOTI_INFO, (unsigned long)&info);
	if (ret < 0) {
		logm_error(v4l2_vdec, "vdec:%x, LX_VDEC_GET_NOTI_INFO ret %d\n",
				   p->vdec, ret);
		goto fail;
	}

	tail = info.read_offset;
	head = info.write_offset;

	if (tail == head) {
		logm_trace(v4l2_vdec, "vdec:%x, empty noti (head %d, tail %d)\n",
				   p->vdec, head, tail);

		return 0;
	}

	logm_trace(v4l2_vdec,
			   "vdec:%x, LX_VDEC_GET_NOTI_INFO head %d tail %d\n", p->vdec,
			   head, tail);

	/* process notification received form MCU */
	while (head != tail) {
		unit_size = *((unsigned int *)(p->noti_vaddr + tail));
		logm_trace(v4l2_vdec, "vdec:%x, %p\n", p->vdec, p->noti_vaddr + tail);

		tail += 4;
		tail %= info.size;
		logm_trace(v4l2_vdec, "vdec:%x, read %d bytes, head %d tail %d\n",
				   p->vdec, unit_size, head, tail);

		read_buf = kcalloc(unit_size, 1, GFP_KERNEL);
		if (!read_buf) {
			logm_error(v4l2_vdec, "vdec:%x, kcalloc failed for read_buf\n",
					   p->vdec);
			goto fail;
		}

		ret = read_buffer(p, unit_size, tail, read_buf);
		if (ret < 0) {
			logm_error(v4l2_vdec, "vdec:%x, LX_VDEC_SET_NOTI_TAIL ret %d\n",
					   p->vdec, ret);
			kfree(read_buf);
			goto fail;
		}

		tail += unit_size + 3;
		tail &= ~3;
		tail %= info.size;

		/* update read pointer immediately after copying */
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_NOTI_TAIL, tail);
		if (ret < 0) {
			logm_error(v4l2_vdec, "vdec:%x, LX_VDEC_SET_NOTI_TAIL ret %d\n",
					   p->vdec, ret);
			kfree(read_buf);
			goto fail;
		}

		if (p->v4l2_vdec_status != STREAM_OFF)
			parse_noti_buffer(p, unit_size, tail, read_buf);

		if (read_buf)
			kfree(read_buf);
	}
	logm_trace(v4l2_vdec, "vdec:%x, LX_VDEC_SET_NOTI_TAIL head %d tail %d\n",
			   p->vdec, head, tail);

fail:
	if (check_cnt < v4l2_vdec_noti_check_cnt) {
		check_cnt++;
		logm_trace(
				v4l2_vdec,
				"vdec:%x, LX_VDEC_GET_NOTI_INFO_WAIT head %d tail %d check_cnt %d\n",
				p->vdec, head, tail, check_cnt);
		goto check_again;
	}

	if (ret == -EIO) {
		return -1;
	}

	return 0;
}

static void read_noti_ws(struct work_struct *work)
{
	struct vdec_priv *p;
	int ret = 0;

	p = container_of(work, struct vdec_priv, vdec_read_noti_work);
	ret = read_notifications(p);

	// try recover
	if (ret != 0) {
		struct list_head *now, *q;
		struct vdec_fh *vdec_fh;
		unsigned long flag;

		list_for_each_safe (now, q, &p->vdec_video_dev->fh_list) {
			struct v4l2_fh *entry = NULL;

			entry = list_entry(now, struct v4l2_fh, list);
			vdec_fh = (struct vdec_fh *)entry;
			if (vdec_fh->vdec_h.port == p->port && vdec_fh->fh_id == FH_ID) {
				logm_warning(v4l2_vdec, "fh:%p, try recover...(count %d)\n",
							 vdec_fh, vdec_fh->vdec_h.retry_count);

				if (vdec_fh->vdec_h.retry_count < VDEC_NOTI_RETRY_CNT) {
					lproc_vdec_rm(p);

					spin_lock_irqsave(&p->userdata_list_lock, flag);
					list_for_each_safe (now, q, &p->userdata_list) {
						struct _userdata_list *entry = NULL;

						entry = list_entry(now, struct _userdata_list, node);
						logm_debug(v4l2_vdec, "free userdata list id %d\n",
								   entry->id);

						list_del(&entry->node);
						kfree(entry->userdata);
						kfree(entry);
					}
					spin_unlock_irqrestore(&p->userdata_list_lock, flag);

					ipc_call(ipc, p->vdec, ipc_vdec_close, NULL, 0, 0, &ret);
					del_priv_list(p);
					del_priv(p);
					vdec_fh->vdec_priv = NULL;

					ret = vdec_streamon(vdec_fh);
					if (ret != 0) {
						vdec_fh->vdec_h.retry_count++;
					}
				}
				break;
			}
		}
	}
}

static void process_poll(struct vdec_priv *p)
{
	if (p->v4l2_vdec_status != STREAM_OFF) {
		queue_work(v4l2_vdec_wq, &p->vdec_read_noti_work);
		logm_debug(v4l2_vdec, "vdec:%x, p->vdec_poll %d\n", p->vdec,
				   p->vdec_poll);
	}
}

static int calc_sar(int w, int h, int par_w, int par_h)
{
	/*
	 *  par_w     w     dar_w
	 * ------- X --- = -------
	 *  par_h     h     dar_h
	 */
	int t;
	int ret;

	if (h == 1088)
		h = 1080;

	if (par_h == 0 || h == 0)
		return 0;

	t = par_w * w * 256 / par_h / h;

	if (t >= 16 * 256 / 9)
		ret = 3;
	else if (t >= 4 * 256 / 3)
		ret = 2;
	else
		ret = 0;

	return ret;
}

static int video_aspect_ratio(struct vdec_priv *p, struct decoded_buffer *buf)
{
	unsigned int sar;

	sar = calc_sar(buf->width, buf->height, buf->par_w, buf->par_h);

	// just as GP wanted.: just return VIDEO_INPUT_AR_4_3, VIDEO_INPUT_AR_16_9 only.
	if (sar == 2)
		sar = 1; // 4:3 : returns VIDEO_INPUT_AR_4_3;
	else if (sar == 3)
		sar = 3; // 16:9: returns VIDEO_INPUT_AR_16_9;
	else {
		unsigned int ratio;

		if (buf->height) {
			ratio = (((unsigned int)buf->width) * 100 /
					 (unsigned int)buf->height);

			if (ratio >= 160)
				sar = 3; //   16:9
			else if (buf->height == 1080)
				sar = 3; //   16:9, workaround
			else
				sar = 1; //    4:3

			logm_debug(v4l2_vdec, "vdec:%x, %dx%d, ratio %d, sar %d\n", p->vdec,
					   buf->width, buf->height, ratio, sar);
		} else
			sar = 1; // which is error fallback ? 4:3? or 16:9?
	}

	logm_debug(v4l2_vdec, "sar %d\n", sar);
	return sar;
}

static void set_decoder_status(struct vdec_fh *fh,
							   struct v4l2_ext_decoder_status *status)
{
	int ret = 0;
	unsigned long flag;
	LX_VDEC_IO_BUFFER_STATUS_T buf_status;
	struct vdec_priv *p = fh->vdec_priv;
	struct vdec_handle *vdec_h = &fh->vdec_h;
	struct decoded_buffer *buf = &p->displayed_buf;

#if 1
	status->vdec_state = 0;
	status->codec_type = 0;
	status->av_libsync = vdec_h->sync_on;
	status->still_picture = 0;
	status->drip_decoding = 0;
	status->es_data_size = 0;
#else //사업부 수정 이후에 반영 가능함.
	status->vdec_state = p->v4l2_vdec_status;
	status->codec_type = vdec_h->fourcc;
	status->av_libsync = vdec_h->sync_on;
	status->still_picture = vdec_h->freeze;
	status->drip_decoding = vdec_h->drip_dec;
	status->es_data_size = 0;
#endif
	if (p) {
		ret = vdec_ioctl_ipc(p, LX_VDEC_IO_GET_BUFFER_STATUS,
							 (unsigned long)&buf_status);
		status->es_data_size = buf_status.cpb_depth;
	}
	status->decoded_pic_num = p->decoded_count - p->displayed_count;
	status->decoded_pic_num =
			(status->decoded_pic_num < 0) ? 0 : status->decoded_pic_num;

	spin_lock_irqsave(&p->displayed_buf_lock, flag);
	status->mb_dec_error_count = buf->error_blocks;
	status->pts_matched =
			!(buf->report & (DISPLAY_REPORT_DROPPED | DISPLAY_REPORT_FREERUN));
	spin_unlock_irqrestore(&p->displayed_buf_lock, flag);

	logm_debug(v4l2_vdec, "fh:%p, %d %d %d %d\n", fh, status->decoded_pic_num,
			   status->es_data_size, status->mb_dec_error_count,
			   status->pts_matched);
}

#define comp_ratio(a, b, A, B) ((a) == (A) && (b) == (B))
static unsigned int get_aspect_ratio_idc(int par_w, int par_h)
{
	int a;
	struct {
		int w;
		int h;
	} ar_h264[] = {
		/* H264 aspect_ratio_idc in vdu_parameters() */
		{ 1, 1 },	{ 12, 11 }, { 10, 11 }, { 16, 11 }, { 40, 33 }, { 24, 11 },
		{ 20, 11 },  { 32, 11 }, { 80, 33 }, { 18, 11 }, { 15, 11 }, { 64, 33 },
		{ 160, 99 }, { 4, 3 },   { 3, 2 },   { 2, 1 },
	};

	for (a = 0; a < (sizeof(ar_h264) / sizeof(ar_h264[0])); a++)
		if (comp_ratio(par_w, par_h, ar_h264[a].w, ar_h264[a].h))
			break;

	if (a < (sizeof(ar_h264) / sizeof(ar_h264[0])))
		return (a + 1);

	/* Extended_SAR */
	return 0xff;
}

// will be removed
static void set_picture_info(struct vdec_fh *fh,
							 struct v4l2_ext_picinfo_msg *msg)
{
	struct vdec_priv *p = fh->vdec_priv;
	struct decoded_buffer *buf = &p->displayed_buf;

	msg->version = 0;
	msg->channel = p->port;
	if (buf->framerate_den)
		msg->frame_rate = buf->framerate_num * 1000 / buf->framerate_den;
	else
		msg->frame_rate = 0;
	msg->aspect_ratio = video_aspect_ratio(p, buf);
	msg->h_size = buf->width - buf->crop_left - buf->crop_right;
	msg->v_size = buf->height - buf->crop_top - buf->crop_bottom;
	msg->bitrate = 0;
	msg->afd = buf->active_format;
	msg->progressive_seq = (buf->interlace == decoded_buffer_interlace_none);
	msg->progressive_frame = (buf->interlace == decoded_buffer_interlace_none);
	msg->active_x = 0;
	msg->active_y = 0;
	msg->active_w = msg->h_size;
	msg->active_h = msg->v_size;
	msg->display_h_size = buf->display_width;
	msg->display_v_size = buf->display_height;
	msg->aspect_ratio_idc = get_aspect_ratio_idc(buf->par_w, buf->par_h);
	msg->sar_width = buf->par_w;
	msg->sar_height = buf->par_h;
	msg->three_d_info = 0;

	buf = &p->decoded_buf;
	msg->colour_primaries = buf->hdr.colour_primaries;
	msg->transfer_chareristics = buf->hdr.transfer_characteristics;
	msg->matrix_coeffs = buf->hdr.matrix_coeffs;
	msg->display_primaries_x0 = buf->hdr.display_primaries_x[0];
	msg->display_primaries_y0 = buf->hdr.display_primaries_y[0];
	msg->display_primaries_x1 = buf->hdr.display_primaries_x[1];
	msg->display_primaries_y1 = buf->hdr.display_primaries_y[1];
	msg->display_primaries_x2 = buf->hdr.display_primaries_x[2];
	msg->display_primaries_y2 = buf->hdr.display_primaries_y[2];
	msg->white_point_x = buf->hdr.white_point_x;
	msg->white_point_y = buf->hdr.white_point_y;
	msg->max_display_mastering_luminance =
			buf->hdr.max_display_mastering_luminance;
	msg->min_display_mastering_luminance =
			buf->hdr.min_display_mastering_luminance;
	msg->overscan_appropriate = buf->overscan_appropriate;
	msg->video_full_range_flag = buf->hdr.video_full_range_flag;
	msg->hdr_transfer_characteristic_idc =
			buf->hdr.hdr_transfer_characteristic_idc;
}

static void set_picture_info_ext(struct vdec_fh *fh,
								 struct v4l2_ext_picinfo_msg_ext *msg)
{
	struct vdec_priv *p = fh->vdec_priv;
	struct decoded_buffer *buf = &p->displayed_buf;

	msg->channel = p->port;

	msg->frame_rate.numerator = buf->framerate_num;
	msg->frame_rate.denominator = buf->framerate_den;

	msg->aspect_ratio = video_aspect_ratio(p, buf);
	msg->h_size = buf->width - buf->crop_left - buf->crop_right;
	msg->v_size = buf->height - buf->crop_top - buf->crop_bottom;
	msg->bitrate = 0;
	msg->afd = buf->active_format;
	msg->progressive_seq = (buf->interlace == decoded_buffer_interlace_none);
	msg->progressive_frame = (buf->interlace == decoded_buffer_interlace_none);
	msg->active_x = 0;
	msg->active_y = 0;
	msg->active_w = msg->h_size;
	msg->active_h = msg->v_size;
	msg->display_h_size = buf->display_width;
	msg->display_v_size = buf->display_height;
	msg->aspect_ratio_idc = get_aspect_ratio_idc(buf->par_w, buf->par_h);
	msg->sar_width = buf->par_w;
	msg->sar_height = buf->par_h;
	msg->three_d_info = 0;

	buf = &p->decoded_buf;
	msg->colour_primaries = buf->hdr.colour_primaries;
	msg->transfer_chareristics = buf->hdr.transfer_characteristics;
	msg->matrix_coeffs = buf->hdr.matrix_coeffs;
	msg->display_primaries_x0 = buf->hdr.display_primaries_x[0];
	msg->display_primaries_y0 = buf->hdr.display_primaries_y[0];
	msg->display_primaries_x1 = buf->hdr.display_primaries_x[1];
	msg->display_primaries_y1 = buf->hdr.display_primaries_y[1];
	msg->display_primaries_x2 = buf->hdr.display_primaries_x[2];
	msg->display_primaries_y2 = buf->hdr.display_primaries_y[2];
	msg->white_point_x = buf->hdr.white_point_x;
	msg->white_point_y = buf->hdr.white_point_y;
	msg->max_display_mastering_luminance =
			buf->hdr.max_display_mastering_luminance;
	msg->min_display_mastering_luminance =
			buf->hdr.min_display_mastering_luminance;
	msg->overscan_appropriate = buf->overscan_appropriate;
	msg->video_full_range_flag = buf->hdr.video_full_range_flag;
	msg->hdr_transfer_characteristic_idc =
			buf->hdr.hdr_transfer_characteristic_idc;
}

static int get_vdec_ext_ctrls(struct v4l2_ext_control *ctrl, struct vdec_fh *fh)
{
	int ret = 0;
	unsigned long flag;

	struct vdec_priv *p = fh->vdec_priv;

	if (!p || (p->v4l2_vdec_status != STREAM_ON))
		return -ENODEV;

	switch (ctrl->id) {
	case V4L2_CID_EXT_VDEC_USER_EVENT_DATA: {
		struct _userdata_list *userdata;

		spin_lock_irqsave(&p->userdata_list_lock, flag);
		userdata = list_first_entry_or_null(&p->userdata_list,
											struct _userdata_list, node);
		if (!userdata) {
			ret = -EINVAL;
			logm_error(v4l2_vdec, "vdec:%x, but no userdata in list\n",
					   p->vdec);
			spin_unlock_irqrestore(&p->userdata_list_lock, flag);
			break;
		}
		list_del(&userdata->node);
		spin_unlock_irqrestore(&p->userdata_list_lock, flag);

		if (copy_to_user((void __user *)ctrl->ptr, userdata->userdata,
						 userdata->size)) {
			logm_error(v4l2_vdec, "copy_to_user USER_EVENT_DATA fail\n");
			ret = -EINVAL;
		}
		logm_debug(v4l2_vdec, "vdec:%x, id %d\n", p->vdec, userdata->id);

		kfree(userdata->userdata);
		kfree(userdata);
		break;
	}

	case V4L2_CID_EXT_VDEC_PICINFO_EVENT_DATA: {
		struct v4l2_ext_picinfo_msg param = {
			0,
		};

		spin_lock_irqsave(&p->displayed_buf_lock, flag);
		set_picture_info(fh, &param);
		spin_unlock_irqrestore(&p->displayed_buf_lock, flag);

		logm_debug(v4l2_vdec, "vdec:%x, %dx%d (%d) %d,%d,%d\n", p->vdec,
				   param.h_size, param.v_size, param.frame_rate,
				   param.transfer_chareristics,
				   param.hdr_transfer_characteristic_idc,
				   param.progressive_seq);

		if (copy_to_user((void __user *)ctrl->ptr, &param,
						 sizeof(struct v4l2_ext_picinfo_msg))) {
			logm_error(v4l2_vdec, "copy_to_user PICINFO_EVENT_DATA fail\n");
			ret = -EINVAL;
		}
		break;
	}

	case V4L2_CID_EXT_VDEC_PICINFO_EVENT_DATA_EXT: {
		struct v4l2_ext_picinfo_msg_ext param = {
			0,
		};

		spin_lock_irqsave(&p->displayed_buf_lock, flag);
		set_picture_info_ext(fh, &param);
		spin_unlock_irqrestore(&p->displayed_buf_lock, flag);

		if (unlikely(fh->vdec_h.got_first_displayed_event == 1) &&
			logm_enabled(v4l2_vdec, log_level_noti)) {
			fh->vdec_h.got_first_displayed_event = 0;
			logm_noti(v4l2_vdec,
					  "fh:%p, vdec:%x display %dx%d (%d/%d) %d,%d,%d\n", fh,
					  p->vdec, param.h_size, param.v_size,
					  param.frame_rate.numerator, param.frame_rate.denominator,
					  param.transfer_chareristics,
					  param.hdr_transfer_characteristic_idc,
					  param.progressive_seq);
		} else {
			logm_debug(v4l2_vdec, "fh:%p, vdec:%x, %dx%d (%d/%d) %d,%d,%d\n",
					   fh, p->vdec, param.h_size, param.v_size,
					   param.frame_rate.numerator, param.frame_rate.denominator,
					   param.transfer_chareristics,
					   param.hdr_transfer_characteristic_idc,
					   param.progressive_seq);
		}

		if (copy_to_user((void __user *)ctrl->ptr, &param,
						 sizeof(struct v4l2_ext_picinfo_msg_ext))) {
			logm_error(v4l2_vdec, "copy_to_user PICINFO_EVENT_DATA_EXT fail\n");
			ret = -EINVAL;
		}
		break;
	}

	case V4L2_CID_EXT_VDEC_DECODER_STATUS: {
		struct v4l2_ext_decoder_status status;

		set_decoder_status(fh, &status);

		if (copy_to_user((void __user *)ctrl->ptr, &status,
						 sizeof(struct v4l2_ext_decoder_status))) {
			logm_error(v4l2_vdec,
					   "copy_to_user V4L2_CID_EXT_VDEC_DECODER_STATUS fail\n");
			ret = -EINVAL;
		}

		break;
	}

	case V4L2_CID_EXT_VDEC_VIDEO_INFO: {
		struct v4l2_control ctrl_arg;
		if (copy_from_user(&ctrl_arg, (void __user *)ctrl->ptr,
						   sizeof(struct v4l2_control))) {
			logm_error(v4l2_vdec,
					   "copy_from_user V4L2_CID_EXT_VDEC_VIDEO_INFO fail\n");
			ret = -EINVAL;
			break;
		}

		spin_lock_irqsave(&p->decoded_buf_lock, flag);
		switch (ctrl_arg.id) {
		case VDEC_V_SIZE:
			ctrl_arg.value = p->decoded_buf.height;
			break;

		case VDEC_H_SIZE:
			ctrl_arg.value = p->decoded_buf.width;
			break;

		case VDEC_VIDEO_FORMAT:
			break;

		case VDEC_FRAME_RATE:
			if (p->decoded_buf.framerate_den)
				ctrl_arg.value = p->decoded_buf.framerate_num * 10 /
								 p->decoded_buf.framerate_den;
			else
				ctrl_arg.value = 0;
			break;

		case VDEC_ASPECT_RATIO:
			ctrl_arg.value = video_aspect_ratio(p, &p->decoded_buf);
			break;

		case VDEC_BIT_RATE:
			ctrl_arg.value = 0;
			break;

		case VDEC_PROGRESSIVE_SEQUENCE:
			ctrl_arg.value = (p->decoded_buf.interlace & 0xff) == 0;
			break;
		default:
			ret = -EINVAL;
			break;
		}
		spin_unlock_irqrestore(&p->decoded_buf_lock, flag);

		logm_debug(v4l2_vdec, "vdec:%x, id:%d, value:%d\n", p->vdec,
				   ctrl_arg.id, ctrl_arg.value);

		if (copy_to_user((void __user *)ctrl->ptr, &ctrl_arg,
						 sizeof(struct v4l2_control))) {
			logm_error(v4l2_vdec,
					   "copy_to_user V4L2_CID_EXT_VDEC_VIDEO_INFO fail\n");
			ret = -EINVAL;
		}
		break;
	}
	case V4L2_CID_EXT_VDEC_DECODED_PICTURE_BUFFER: {
		vdec_dpb_capture_t buf;

		unsigned int target_pts = 0;
		unsigned int disp_pts = 0;
		int diff = 0;

		/* Since VDISP uses 32bit pts, change the pts from 33bit to 32bit. */
		target_pts = fh->vdec_h.freeze_target_pts;
		disp_pts = p->displayed_buf.pts;

		diff = target_pts - disp_pts;
		if (fh->vdec_h.freeze_pts.freeze == 1 && diff <= 0) {
			buf.bFrozen = 1;
		} else {
			buf.bFrozen = 0;
		}

		logm_info(v4l2_vdec, "freezed %d\n", buf.bFrozen);
		logm_trace (v4l2_vdec, "target pts:0x%08x, display pts:0x%08x, diff:%d\n",
				target_pts, disp_pts, diff);

		if (copy_to_user((void __user *)ctrl->ptr, &buf,
					sizeof(vdec_dpb_capture_t))) {
			logm_error(v4l2_vdec,
					"copy_to_user V4L2_CID_EXT_VDEC_DECODED_PICTURE_BUFFER fail\n");
			ret = -EINVAL;
		}

		break;
	}

	default:
		ret = -EINVAL;
		break;
	}

	return ret;
}

static int v4l2_vdec_vidioc_s_ctrl(struct file *file, void *__fh,
								   struct v4l2_control *a)
{
	int ret = 0;
	struct vdec_fh *fh = __fh;
	struct vdec_priv *p = fh->vdec_priv;
	struct vdec_handle *vdec_h = &fh->vdec_h;
	struct video_device *vdev = video_devdata(file);

	logm_info(v4l2_vdec, "fh:%p, id 0x%x (%s), value %d\n", fh, a->id,
			  ctrl_id_to_str(a->id), a->value);

	switch (a->id) {
	case V4L2_CID_EXT_VDEC_VTP_PORT:
		break;

	case V4L2_CID_EXT_VDEC_RESETTING: {
		if (p) {
			ret = vdec_ioctl_ipc(p, LX_VDEC_RESET, 0);
			p->decoded_count = 0;
			p->displayed_count = 0;
			vdec_h->got_first_displayed_event = 0;
		}
		break;
	}

	case V4L2_CID_EXT_VDEC_AV_SYNC: {
		vdec_h->sync_on = a->value;
		if (p)
			ret = vdec_ioctl_ipc(p, LX_VDEC_DISPLAY_SYNC, !a->value);
		break;
	}

	case V4L2_CID_EXT_VDEC_FRAME_ADVANCE: {
		vdec_h->frame_advanced = a->value;
		if (p) {
			if (vdec_h->frame_advanced)
				ret = vdec_ioctl_ipc(p, LX_VDEC_SET_STEP, 0);
			else {
				if (!vdec_h->no_stc) {
					ret = vdec_ioctl_ipc(p, LX_VDEC_DISPLAY_SYNC,
										 LX_VDEC_DISPLAY_SYNC_FREERUN);
					ret = vdec_ioctl_ipc(p, LX_VDEC_SET_CLOCK_SOURCE,
										 vdec_h->input);
				} else {
					if (vdec_h->adec_master)
						ret = vdec_ioctl_ipc(p, LX_VDEC_ADD_FLAGS,
											 lx_vdec_flags_adec_master);

					vdec_cut_basetime(fh);
				}
			}
			ret = vdec_ioctl_ipc(p, LX_VDEC_SET_SPEED, DISPLAY_SPEED_NORMAL);
		}
		break;
	}

	case V4L2_CID_EXT_VDEC_DECODING_SPEED: {
		vdec_h->speed = a->value;
		if (p)
			vdec_set_speed(fh, vdec_h->speed);
		break;
	}

	case V4L2_CID_EXT_VDEC_DECODE_MODE: {
		int mode;

		vdec_h->decode_mode = a->value;
		switch (vdec_h->decode_mode) {
		default:
			logm_error(v4l2_vdec, "fh:%p, unkown decode mode: %d\n", fh,
					   a->value);
		case DECODE_MODE_ALL:
			mode = LX_VDEC_PIC_SCAN_ALL;
			break;

		case DECODE_MODE_I:
			mode = LX_VDEC_PIC_SCAN_I;
			break;

		case DECODE_MODE_IP:
			mode = LX_VDEC_PIC_SCAN_IP;
			break;
		}

		if (p)
			ret = vdec_ioctl_ipc(p, LX_VDEC_SET_SCAN_PICTURE, mode);
		break;
	}

	case V4L2_CID_EXT_VDEC_FREEZE_MODE: {
		vdec_h->freeze = a->value;
		if (p)
			ret = vdec_ioctl_ipc(p, LX_VDEC_DISPLAY_FREEZE, vdec_h->freeze);
		break;
	}

	case V4L2_CID_EXT_VDEC_PVR_MODE: {
		vdec_h->pvr = a->value;
		break;
	}

	case V4L2_CID_EXT_VDEC_VDO_PORT:
		break;

	case V4L2_CID_EXT_VDEC_CHANNEL: {
		struct vdec_fh *vdec_fh;
		struct list_head *now, *q;

		if (logm_enabled(v4l2_vdec, log_level_info)) {
			list_for_each_safe (now, q, &vdev->fh_list) {
				struct v4l2_fh *entry = NULL;
				entry = list_entry(now, struct v4l2_fh, list);

				vdec_fh = (struct vdec_fh *)entry;
				logm_info(v4l2_vdec, "fh:%p, list fh:%p, port %d, fh_id %x\n",
						  fh, vdec_fh, vdec_fh->vdec_h.port, vdec_fh->fh_id);
			}
		}

		list_for_each_safe (now, q, &vdev->fh_list) {
			struct v4l2_fh *entry = NULL;
			entry = list_entry(now, struct v4l2_fh, list);

			vdec_fh = (struct vdec_fh *)entry;
			if (vdec_fh->vdec_h.port == a->value && vdec_fh->fh_id == FH_ID) {
				logm_info(v4l2_vdec, "fh:%p, port %d exist aleady\n", fh,
						  a->value);
				ret = -EINVAL;
				break;
			}
		}
		vdec_h->port = a->value;
		break;
	}

	case V4L2_CID_EXT_VDEC_VSYNC_THRESHOLD: {
		vdec_h->match_range = a->value;
		if (p)
			ret = vdec_ioctl_ipc(p, LX_VDEC_SET_MATCH_RANGE, a->value);
		break;
	}

	case V4L2_CID_EXT_VDEC_FAST_IFRAME_MODE: {
		vdec_h->fast_iframe = a->value;

		if (p) {
			if (vdec_h->fast_iframe)
				ret = vdec_ioctl_ipc(p, LX_VDEC_ADD_FLAGS,
									 lx_vdec_flags_live_preroll);
			else
				ret = vdec_ioctl_ipc(p, LX_VDEC_DEL_FLAGS,
									 lx_vdec_flags_live_preroll);
		}
		break;
	}

	case V4L2_CID_EXT_VDEC_HFR_TYPE: {
		vdec_h->hfr_type = a->value;
		break;
	}

	case V4L2_CID_EXT_VDEC_TEMPORAL_ID_MAX: {
		vdec_h->max_temporal_id = a->value;
		break;
	}

	case V4L2_CID_EXT_VDEC_DISPLAY_DELAY: {
		vdec_h->display_offset_set = a->value;
		if (p) {
			ret = vdec_ioctl_ipc(p, LX_VDEC_SET_DISPLAY_OFFSET,
								 a->value + vdec_h->display_offset);
		}
		break;
	}

	case V4L2_CID_EXT_VDEC_STC_MODE: {
		vdec_h->no_stc = a->value;
		break;
	}

	case V4L2_CID_EXT_VDEC_AUDIO_CHANNEL: {
		vdec_h->adec_ch = a->value;
		break;
	}

	case V4L2_CID_EXT_VDEC_LIPSYNC_MASTER: {
		vdec_h->adec_master = 0;
		vdec_h->adec_master = 0;
		if (a->value == LIPSYNC_ADEC_MASTER) {
			vdec_h->adec_master = 1;
		}
		break;
	}

	case V4L2_CID_EXT_VDEC_DIRECT_MODE: {
		vdec_h->direct_mode = 1;
		break;
	}

	case V4L2_CID_EXT_VDEC_DRIPDEC_MODE: {
		vdec_h->drip_dec = a->value;
		break;
	}

	case V4L2_CID_EXT_VDEC_ECP_INFO_NOTI: {
		/* not use */
		break;
	}

	default:
		ret = -EINVAL;
		break;
	}
	return ret;
}

static int v4l2_vdec_vidioc_g_ctrl(struct file *file, void *__fh,
								   struct v4l2_control *a)
{
	int ret = 0;
	struct vdec_fh *fh = __fh;
	struct vdec_priv *p = fh->vdec_priv;
	struct vdec_handle *vdec_h = &fh->vdec_h;

	logm_info(v4l2_vdec, "fh:%p, id 0x%x (%s)\n", fh, a->id,
			  ctrl_id_to_str(a->id));

	switch (a->id) {
	case V4L2_CID_EXT_VDEC_VTP_PORT:
	case V4L2_CID_EXT_VDEC_RESETTING:
		break;

	case V4L2_CID_EXT_VDEC_AV_SYNC: {
		a->value = vdec_h->sync_on;
		break;
	}

	case V4L2_CID_EXT_VDEC_FRAME_ADVANCE:
		a->value = vdec_h->frame_advanced;
		break;

	case V4L2_CID_EXT_VDEC_DECODING_SPEED:
	case V4L2_CID_EXT_VDEC_DECODE_MODE:
	case V4L2_CID_EXT_VDEC_FREEZE_MODE:
	case V4L2_CID_EXT_VDEC_VDO_PORT:
		break;

	case V4L2_CID_EXT_VDEC_CHANNEL: {
		a->value = fh->vdec_h.port;
		break;
	}

	case V4L2_CID_EXT_VDEC_VSYNC_THRESHOLD: {
		a->value = vdec_h->match_range;
		break;
	}

	case V4L2_CID_EXT_VDEC_FAST_IFRAME_MODE: {
		a->value = vdec_h->fast_iframe;
		break;
	}

	case V4L2_CID_EXT_VDEC_HFR_TYPE: {
		a->value = vdec_h->hfr_type;
		break;
	}

	case V4L2_CID_EXT_VDEC_TEMPORAL_ID_MAX: {
		a->value = vdec_h->max_temporal_id;
		break;
	}

	case V4L2_CID_EXT_VDEC_DISPLAY_DELAY: {
		a->value = vdec_h->display_offset_set;
		break;
	}

	/* deprecaed */
	case V4L2_CID_EXT_VDEC_VIDEO_INFO:
		break;

	case V4L2_CID_EXT_VDEC_ECP_OFFSET:
	case V4L2_CID_EXT_VDEC_ECP_SIZE: {
		/* not use */
		a->value = 0;
		if (!p) {
			ret = -ENODEV;
			break;
		}
		break;
	}

	case V4L2_CID_EXT_VDEC_LIPSYNC_MASTER: {
		if (vdec_h->adec_master)
			a->value = LIPSYNC_ADEC_MASTER;
		else
			a->value = 0;
		break;
	}

	case V4L2_CID_EXT_VDEC_AUDIO_CHANNEL: {
		a->value = vdec_h->adec_ch;
		break;
	}

	case V4L2_CID_EXT_VDEC_STC_MODE: {
		a->value = vdec_h->no_stc;
		break;
	}

	default:
		ret = -EINVAL;
		break;
	}

	logm_info(v4l2_vdec, "fh:%p, id 0x%x (%s), value %d, ret %d\n", fh, a->id,
			  ctrl_id_to_str(a->id), a->value, ret);
	return ret;
}

static int write_es_data(struct vdec_priv *p, struct v4l2_ext_control *ctrl)
{
	int ret = 0;
	LX_VDEC_ES_DATA_T es_data = {
		0,
	};
	LX_VDEC_BUFFER_INFO_T buffer_info;
	unsigned char *cpb_vaddr = NULL, *chunk = NULL;
	struct vdec_fh *fh = (struct vdec_fh *)(p->priv);

	logm_info(v4l2_vdec, "write_es_data (size: %d)\n", ctrl->size);
	ret = vdec_ioctl_ipc(p, LX_VDEC_GET_CPB_INFO, (unsigned long)&buffer_info);
	if (ret < 0) {
		logm_error(v4l2_vdec, "vdec:%x, LX_VDEC_GET_CPB_INFO ret %d\n", p->vdec,
				   ret);
		return ret;
	}

	cpb_vaddr = hma_map(buffer_info.addr, buffer_info.size);
	if (!cpb_vaddr) {
		logm_error(v4l2_vdec, "vdec:%x, hma_map failed\n", p->vdec);
		return ret;
	}
	p->cpb_vaddr = (unsigned long)cpb_vaddr;

	es_data.size = ctrl->size;
	ret = vdec_ioctl_ipc(p, LX_VDEC_GET_ES_BUFFER, (unsigned long)&es_data);
	if (ret < 0) {
		logm_error(v4l2_vdec, "vdec:%x, LX_VDEC_GET_ES_BUFFER ret %d\n",
				   p->vdec, ret);
		hma_unmap(cpb_vaddr);
		return ret;
	}

	es_data.au_type = LX_VAU_DATA;
	chunk = cpb_vaddr + es_data.buf1_offset;
	if (copy_from_user(chunk, (void __user *)ctrl->ptr, ctrl->size)) {
		logm_error(v4l2_vdec, "copy_from_user fail\n");
		ret = -EINVAL;
		hma_unmap(cpb_vaddr);
		return ret;
	}

	ret = vdec_ioctl_ipc(p, LX_VDEC_PUT_ES_BUFFER, (unsigned long)&es_data);
	if (ret < 0) {
		logm_error(v4l2_vdec, "vdec:%x, LX_VDEC_PUT_ES_BUFFER ret %d\n",
				   p->vdec, ret);
		hma_unmap(cpb_vaddr);
		return ret;
	}

	if (!fh->vdec_h.direct_mode) {
		ret = vdec_ioctl_ipc(p, LX_VDEC_EOS, 0);
		if (ret == 1)
			ret = 0; //eos event : no error(1)
		else {
			logm_error(v4l2_vdec, "vdec:%x, LX_VDEC_EOS ret %d\n", p->vdec,
					   ret);
			ret = -EFAULT; //eos event : error(0, negative)
		}
	}

	hma_unmap(cpb_vaddr);
	return ret;
}

#define VDEC_INFO_SIZE 20
#define VDEC_INFO_ARG_SIZE (4 + 2 * (VDEC_INFO_SIZE - 4))
static int update_vdec_info(struct file *file, struct vdec_fh *fh,
							unsigned char *buf)
{
	int ret, valid_connect = 0;
	unsigned int *data = NULL;
	struct v4l2_vdec *vdec =
			(struct v4l2_vdec *)video_get_drvdata(video_devdata(file));
	struct vdec_info *vdec_info = &vdec->vdec_info;
	struct vdec_priv *p = fh->vdec_priv;
	struct vdec_handle *vdec_h = &fh->vdec_h;
	unsigned int rand;

	data = kcalloc(VDEC_INFO_ARG_SIZE, 1, GFP_KERNEL);
	if (!data) {
		logm_error(v4l2_vdec, "alloc faill\n");
		return -EINVAL;
	}

	*data = 0;
	memcpy(data + 1, buf, VDEC_INFO_SIZE - 4);

	ipc_call(ipc, 0, ipc_get_vdec_info, (void *)data, VDEC_INFO_ARG_SIZE,
			 IPC_CALL_DATA_DIR_WR | IPC_CALL_DATA_DIR_RD, &ret);

	vdec_info->vtp = *(data + 5);
	vdec_info->vdec = *(data + 6);
	vdec_info->flag = *(data + 7);
	rand = *(data + 8);

	if (!vdec_info->init) {
		vdec_info->rand = rand;
		logm_info(v4l2_vdec, "fh:%p, %x\n", fh, rand);
	}

	if (vdec_info->init && (rand != vdec_info->rand)) {
		logm_noti(v4l2_vdec, "fh:%p, 0x%08x%08x\n", fh, rand, vdec_info->rand);
		return -EINVAL;
	}

	if (!vdec_info->init)
		vdec_info->init = 1;

	logm_info(v4l2_vdec, "fh:%p, vtp %x, vdec %x flag %x\n", fh, vdec_info->vtp,
			  vdec_info->vdec, vdec_info->flag);

	if ((vdec_info->flag == 1) && (vdec_info->vtp != 0xff) &&
		(vdec_info->vdec != 0xff)) {
		if ((vdec_info->vtp == vdec_h->input) &&
			(vdec_info->vdec == vdec_h->port)) {
			if (p)
				ret = vdec_ioctl_ipc(p, LX_VDEC_ADD_FLAGS, lx_vdec_flags_svp);

			valid_connect = 1;
		} else {
			if (p) {
				logm_error(v4l2_vdec, "fh:%p, streamoff!!!\n", fh);
				vdec_streamoff(file, fh);
			}
		}
	} else if (!vdec_info->flag) {
		if (p)
			ret = vdec_ioctl_ipc(p, LX_VDEC_DEL_FLAGS, lx_vdec_flags_svp);
	}

	*data = 1;
	*(data + 1) = vdec_info->vtp;
	*(data + 2) = vdec_info->vdec;
	*(data + 3) = valid_connect;
	*(data + 4) = ++vdec_info->rand;
	vdec_info->rand++;
	ipc_call(ipc, 0, ipc_get_vdec_info, (void *)data, VDEC_INFO_ARG_SIZE,
			 IPC_CALL_DATA_DIR_WR | IPC_CALL_DATA_DIR_RD, &ret);

	memcpy(buf, data + 5, VDEC_INFO_SIZE - 4);
	kfree(data);

	return 0;
}

static int set_ext_ctrls(struct v4l2_ext_control *ctrl, struct vdec_fh *fh,
						 struct file *file)
{
	int ret = 0;

	struct vdec_priv *p = fh->vdec_priv;

	if (!p) {
		logm_info(v4l2_vdec, "fh->vdec_priv : ENODEV\n");
		return -ENODEV;
	}

	switch (ctrl->id) {
	case V4L2_CID_EXT_VDEC_DIRECT_ESDATA: {
		if (fh->vdec_h.direct_mode) {
			if (p)
				ret = write_es_data(p, ctrl);
		}
		break;
	}

	case V4L2_CID_EXT_VDEC_DRIPDEC_PICTURE: {
		if (fh->vdec_h.drip_dec) {
			if (p)
				ret = write_es_data(p, ctrl);
		}
		break;
	}

	case V4L2_CID_EXT_VDEC_DECODED_PICTURE_BUFFER: {
		vdec_dpb_capture_t buf;
		LX_VDEC_FREEZE_PTS_T freeze;

		if (ctrl->size != sizeof(vdec_dpb_capture_t)) {
			logm_error(v4l2_vdec, "size check faill\n");
			ret = -EINVAL;
			break;
		}

		memset(&buf, 0, sizeof(vdec_dpb_capture_t));
		if (copy_from_user(&buf, (void __user *)ctrl->ptr, ctrl->size)) {
			logm_error(v4l2_vdec, "copy_from_user fail\n");
			ret = -EINVAL;
			break;
		}

		logm_info(v4l2_vdec, "pts: 0x%09llx, command: %d\n", buf.target_pts,
				  buf.command);

		fh->vdec_h.freeze_target_pts = buf.target_pts;

		memset(&freeze, 0, sizeof(freeze));
		freeze.freeze = buf.command;
		freeze.pts = buf.target_pts;
		memcpy(&fh->vdec_h.freeze_pts, &freeze, sizeof(freeze));

		if (p)
			ret = vdec_ioctl_ipc(p, LX_VDEC_FREEZE_PTS, (unsigned long)&freeze);

		break;
	}

	case V4L2_CID_EXT_VDEC_DECODER_VERSION: {
		unsigned int *crc32 = NULL;
		unsigned int crc32_calc = ~0;
		unsigned char buf[VDEC_INFO_SIZE] = {
			0,
		};

		if (ctrl->size != VDEC_INFO_SIZE) {
			logm_error(v4l2_vdec, "size check faill\n");
			ret = -EINVAL;
			break;
		}

		if (copy_from_user(&buf, (void __user *)ctrl->ptr, ctrl->size)) {
			logm_error(v4l2_vdec, "copy_from_user fail\n");
			ret = -EINVAL;
			break;
		}

		crc32 = (unsigned int *)(buf + VDEC_INFO_SIZE - 4);
		crc32_calc = crc32_be(crc32_calc, buf, VDEC_INFO_SIZE - 4);
		if (crc32_calc != *crc32) {
			logm_error(v4l2_vdec, "invalid data (%x, %x)\n", *crc32,
					   crc32_calc);
			ret = -EINVAL;
			break;
		}

		ret = update_vdec_info(file, fh, buf);
		if (ret != 0)
			return ret;

		crc32_calc = ~0;
		crc32_calc = crc32_be(crc32_calc, buf, VDEC_INFO_SIZE - 4);
		*(unsigned int *)(buf + VDEC_INFO_SIZE - 4) = crc32_calc;

		if (copy_to_user((void __user *)ctrl->ptr, buf, ctrl->size)) {
			logm_error(v4l2_vdec, "copy_to_user fail\n");
			ret = -EINVAL;
			break;
		}
		break;
	}

	default:
		break;
	}

	return ret;
}

static int v4l2_vdec_vidioc_s_ext_ctrls(struct file *file, void *__fh,
										struct v4l2_ext_controls *a)
{
	int ret = 0, i;
	struct vdec_fh *fh = __fh;

	logm_debug(v4l2_vdec, "fh:%p, count:%d\n", fh, a->count);

	for (i = 0; i < a->count; i++) {
		struct v4l2_ext_control *ctrl = a->controls + i;

		logm_debug(v4l2_vdec, "fh:%p, id 0x%x (%s)\n", fh, ctrl->id,
				   ctrl_id_to_str(ctrl->id));

		ret = set_ext_ctrls(ctrl, fh, file);
		if (ret) {
			a->error_idx = i;
			logm_error(v4l2_vdec, "fh:%p, error_idx:%d (%s)\n", fh,
					   a->error_idx, ctrl_id_to_str(ctrl->id));
			break;
		}
	}
	return ret;
}

static int v4l2_vdec_vidioc_g_ext_ctrls(struct file *file, void *__fh,
										struct v4l2_ext_controls *a)
{
	int i, ret;
	struct vdec_fh *fh = __fh;

	logm_debug(v4l2_vdec, "fh:%p, count:%d\n", fh, a->count);

	for (i = 0; i < a->count; i++) {
		struct v4l2_ext_control *ctrl = a->controls + i;

		logm_debug(v4l2_vdec, "fh:%p, id 0x%x (%s)\n", fh, ctrl->id,
				   ctrl_id_to_str(ctrl->id));

		ret = get_vdec_ext_ctrls(ctrl, fh);
		if (ret) {
			a->error_idx = i;
			logm_error(v4l2_vdec, "fh:%p, error_idx:%d (%s)\n", fh,
					   a->error_idx, ctrl_id_to_str(ctrl->id));
			break;
		}
	}
	return ret;
}

static int v4l2_vdec_status_show(struct seq_file *m, void *data)
{
	struct vdec_fh *fh = m->private;
	struct vdec_handle *vdec_h = &fh->vdec_h;
	struct vdec_priv *vdec_priv = fh->vdec_priv;

	seq_printf(m, "version=linuxtv-ext-header ver.%d.%d.%d (submissions/%d)\n",
			   LINUXTV_EXT_VER_MAJOR, LINUXTV_EXT_VER_MINOR,
			   LINUXTV_EXT_VER_PATCH, LINUXTV_EXT_VER_SUBMISSION);
	seq_printf(m, "VTP port = %d\n", vdec_h->input);
	seq_printf(m, "VDO Port = %d\n", vdo_db[vdec_h->port]);
	seq_printf(m, "VDO Connected = %d\n", vdo_db[vdec_h->port] == -1 ? 0 : 1);
	seq_printf(m, "Active = [%d, %d]\n", vdec_priv->decoded_buf.width,
			   vdec_priv->decoded_buf.height);
	seq_printf(m, "Crop = [%d, %d, %d, %d]\n", vdec_priv->decoded_buf.crop_left,
			   vdec_priv->decoded_buf.crop_right,
			   vdec_priv->decoded_buf.crop_top,
			   vdec_priv->decoded_buf.crop_bottom);
	seq_printf(m, "Framerate = [%d / %d]\n",
			   vdec_priv->decoded_buf.framerate_num,
			   vdec_priv->decoded_buf.framerate_den);
	seq_printf(m, "Progressive = %d\n",
			   (vdec_priv->decoded_buf.interlace & 0xff) ==
					   decoded_buffer_interlace_none);
	seq_printf(m, "Codec type = [%c %c %c %c]\n", vdec_h->fourcc & 0xFF,
			   (vdec_h->fourcc >> 8) & 0xFF, (vdec_h->fourcc >> 16) & 0xFF,
			   (vdec_h->fourcc >> 24) & 0xFF);
	seq_printf(m, "FRAME Count = %d\n", vdec_priv->decoded_count);
	seq_printf(m, "PICINFO Count = %d\n", vdec_priv->displayed_count);

	return 0;
}

static int v4l2_vdec_status_open(struct inode *inode, struct file *file)
{
	int ret;
	struct vdec_fh *vdec_fh;

	vdec_fh = PDE_DATA(inode);
	ret = single_open(file, v4l2_vdec_status_show, vdec_fh);
	return ret;
}

static int v4l2_vdec_status_release(struct inode *inode, struct file *file)
{
	int ret;
	struct vdec_fh *vdec_fh;

	vdec_fh = PDE_DATA(inode);
	ret = single_release(inode, file);
	return ret;
}

static struct file_operations v4l2_vdec_proc_status_fops = {
	.open = v4l2_vdec_status_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = v4l2_vdec_status_release,
};

static int vdec_streamon(struct vdec_fh *fh)
{
	int ret = 0, call_ret = 0;
	struct v4l2_vdec *vdec =
			(struct v4l2_vdec *)video_get_drvdata(video_devdata(fh->file));
	struct vdec_info *vdec_info = &vdec->vdec_info;
	LX_VDEC_OUTPUT_PORT vdo_port;
	struct vdec_priv *p = fh->vdec_priv;
	struct vdec_handle *h = &fh->vdec_h;

	if ((vdec_info->flag == 1) && (vdec_info->vtp != 0xff) &&
		(vdec_info->vdec != 0xff)) {
		if ((vdec_info->vtp != h->input) || (vdec_info->vdec != h->port)) {
			logm_error(v4l2_vdec, "fh:%p, not allowed operation\n", fh);
			return -EPERM;
		}
	}

	if (h->codec == LX_VDEC_CODEC_INVALID || h->output == -1 || h->port == -1) {
		logm_error(v4l2_vdec, "fh:%p, not set (c %d, o %d, p %d)\n", fh,
				   h->codec, h->output, h->port);
		return -EINVAL;
	}

	if (p && p->v4l2_vdec_status == STREAM_ON) {
		/*
		if STREAM_ON is called when streaming is already started,
		then -EPERM is returned.
		*/
		logm_error(v4l2_vdec, "fh:%p, vdec:%x, stream on(%d) aleady\n", fh,
				   p->vdec, p->v4l2_vdec_status);
		return 0;
	}

	p = new_priv();
	if (!p) {
		logm_error(v4l2_vdec, "fh:%p, allocation of vdec priv falied\n", fh);
		ret = -ENOMEM;
		goto fail;
	}

	p->process_poll = process_poll;
	p->priv = fh;
	p->vdec_video_dev = fh->fh.vdev;
	fh->vdec_priv = p;

	/* open vdec */
	call_ret = ipc_call(ipc, 0, ipc_vdec_open, NULL, 0, 0, &ret);
	if (call_ret < 0) {
		logm_error(v4l2_vdec, "ipc_vdec_open call failed\n");
		ret = call_ret;
		goto fail_priv;
	}

	p->vdec = ret;
	p->vdec_poll = POLLOUT;
	p->port = fh->vdec_h.port;

	logm_info(v4l2_vdec, "vdec:%x, open.\n", p->vdec);
	if (!p->vdec) {
		logm_error(v4l2_vdec, "fh:%p, open failed\n", fh);
		ret = -EIO;
		goto fail_priv;
	}

	add_priv_list(p);

	INIT_LIST_HEAD(&p->userdata_list);
	spin_lock_init(&p->userdata_list_lock);
	spin_lock_init(&p->decoded_buf_lock);
	spin_lock_init(&p->displayed_buf_lock);
	INIT_WORK(&p->vdec_read_noti_work, read_noti_ws);

	lproc_vdec_make(p);

	if (vdo_db[p->port] != -1) {
		vdo_port.wid = vdo_db[p->port];
		vdo_port.connect = 1;

		logm_noti(v4l2_vdec, "fh:%p, vdec:%x vdo connect (%d -> %d)\n", fh,
				  p->vdec, p->port, vdo_port.wid);

		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_VDO_PORT, (unsigned long)&vdo_port);
	}

	p->decoded_count = 0;
	p->v4l2_vdec_status = STREAM_ON;

	logm_noti(v4l2_vdec,
			  "fh:%p, vdec:%x ch:%d f[%c%c%c%c] i:%d o:%d pvr:%d t:%d \
m:%d h:%d d:%d dm:%d fi:%d\n",
			  fh, p->vdec, p->port, h->fourcc & 0xFF, (h->fourcc >> 8) & 0xFF,
			  (h->fourcc >> 16) & 0xFF, (h->fourcc >> 24) & 0xFF, h->input,
			  h->output, h->pvr, h->max_temporal_id, h->match_range,
			  h->hfr_type, h->drip_dec, h->direct_mode, h->fast_iframe);

	if (!h->drip_dec && !h->direct_mode) {
		int hfr_mode = 0;

		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_CHANNEL_NUMBER, h->port);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_INPUT_DEVICE, h->input);
		if (!h->no_stc) {
			ret = vdec_ioctl_ipc(p, LX_VDEC_SET_CLOCK_SOURCE, h->input);
		} else {
			ret = vdec_ioctl_ipc(p, LX_VDEC_SET_CLOCK_SOURCE, -1);
			if (h->adec_master) {
				logm_info(v4l2_vdec, "fh:%p, set adec mastern", fh);
				ret = vdec_ioctl_ipc(p, LX_VDEC_ADD_FLAGS,
									 lx_vdec_flags_adec_master);
			}
		}

		ret = vdec_ioctl_ipc(p, LX_VDEC_ADD_FLAGS, lx_vdec_flags_live);
		if (h->pvr)
			ret = vdec_ioctl_ipc(p, LX_VDEC_ADD_FLAGS, lx_vdec_flags_pvr);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_OUTPUT_DEVICE, h->output);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_CODEC, h->codec);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_DISPLAY_OFFSET,
							 h->display_offset + h->display_offset_set);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_MATCH_RANGE,
							 (unsigned long)&h->match_range);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_MAX_TEMPORAL_ID,
							 (unsigned long)&h->max_temporal_id);

		switch (h->hfr_type) {
		case 0x1: // hfr candidate
			hfr_mode = 1;
			ret = vdec_ioctl_ipc(p, LX_VDEC_SET_HFR_MODE,
								 (unsigned long)&hfr_mode);
			break;

		case 0x2: // 2pid hfr
		case 0x3:
			hfr_mode = 2;
			ret = vdec_ioctl_ipc(p, LX_VDEC_SET_HFR_MODE,
								 (unsigned long)&hfr_mode);
			break;

		case 0x4:
			ret = vdec_ioctl_ipc(p, LX_VDEC_ADD_FLAGS, lx_vdec_flags_hfr);
			break;

		default:
			break;
		}
	} else {
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_CHANNEL_NUMBER, h->port);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_CLOCK_SOURCE, -1);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_OUTPUT_DEVICE, h->output);
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_CODEC, h->codec);
		ret = vdec_ioctl_ipc(p, LX_VDEC_DISPLAY_SYNC,
							 LX_VDEC_DISPLAY_SYNC_FREERUN);
	}

	if (h->freeze_pts.freeze == 1)
		ret = vdec_ioctl_ipc(p, LX_VDEC_FREEZE_PTS,
							 (unsigned long)&h->freeze_pts);

	if (h->fast_iframe)
		ret = vdec_ioctl_ipc(p, LX_VDEC_ADD_FLAGS, lx_vdec_flags_live_preroll);

	if (h->drip_dec)
		ret = vdec_ioctl_ipc(p, LX_VDEC_SET_SCAN_PICTURE, LX_VDEC_PIC_SCAN_I);

	if (h->direct_mode) {
		ret = vdec_ioctl_ipc(p, LX_VDEC_ADD_FLAGS, lx_vdec_flags_low_latency);
		if (h->codec == LX_VDEC_CODEC_H264_HP)
			ret = vdec_ioctl_ipc(p, LX_VDEC_DEL_FLAGS,
								 lx_vdec_flags_non_bytestream);
	}

	if (vdec_info->flag == 1)
		ret = vdec_ioctl_ipc(p, LX_VDEC_ADD_FLAGS, lx_vdec_flags_svp);
	else
		ret = vdec_ioctl_ipc(p, LX_VDEC_DEL_FLAGS, lx_vdec_flags_svp);

	ret = vdec_ioctl_ipc(p, LX_VDEC_INIT, 0);
	return ret;

fail_priv:
	del_priv(p);
	fh->vdec_priv = NULL;

fail:
	return ret;
}

static int v4l2_vdec_vidioc_streamon(struct file *file, void *__fh,
									 enum v4l2_buf_type i)
{
	int ret = 0;

	struct vdec_fh *fh = (struct vdec_fh *)__fh;
	struct v4l2_vdec *vdec =
			(struct v4l2_vdec *)video_get_drvdata(video_devdata(file));

	logm_info(v4l2_vdec, "fh:%p, type %d\n", fh, i);

	set_current_vdec_fh(fh);
	fh->file = file;
	ret = vdec_streamon(fh);

	// success
	if (ret == 0) {
		snprintf(fh->proc_status, sizeof(fh->proc_status), "status.p%d",
				 fh->vdec_h.port);
		proc_create_data(fh->proc_status, 0440, vdec->vdec_proc_entry,
						 &v4l2_vdec_proc_status_fops, fh);
	} else
		set_current_vdec_fh(NULL);

	return ret;
}

static int vdec_streamoff(struct file *file, struct vdec_fh *fh)
{
	int ret = 0, call_ret = 0;

	struct vdec_priv *p = fh->vdec_priv;
	struct v4l2_vdec *vdec =
			(struct v4l2_vdec *)video_get_drvdata(video_devdata(file));

	struct list_head *now, *q;
	unsigned long flag;

	logm_noti(v4l2_vdec, "fh:%p, vdec %x\n", fh, p ? p->vdec : 0);

	if (!fh->vdec_priv) {
		/*
		if VIDIOC_STREAMOFF is called when streaming is already stopped,
		then 0 is returned.
		*/
		logm_info(v4l2_vdec, "fh:%p done\n", fh);
		return 0;
	}

	p->v4l2_vdec_status = STREAM_OFF;
	p->decoded_count = 0;

	if (fh->vdec_h.direct_mode) {
		ret = vdec_ioctl_ipc(p, LX_VDEC_EOS, 0);

		if (ret != 1) //eos event : no error(1)
			logm_error(v4l2_vdec, "vdec:%x, LX_VDEC_EOS ret %d\n", p->vdec,
					   ret);
	}

	ret = vdec_ioctl_ipc(p, LX_VDEC_IO_FLUSH, 0);
	flush_workqueue(v4l2_vdec_wq);

	if (p->noti_vaddr) {
		hma_unmap(p->noti_vaddr);
		p->noti_vaddr = NULL;
	}

	ret = vdec_ioctl_ipc(p, LX_VDEC_DESTROY, 0);

	lproc_vdec_rm(p);

	spin_lock_irqsave(&p->userdata_list_lock, flag);
	list_for_each_safe (now, q, &p->userdata_list) {
		struct _userdata_list *entry = NULL;

		entry = list_entry(now, struct _userdata_list, node);
		logm_debug(v4l2_vdec, "free userdata list id %d\n", entry->id);

		list_del(&entry->node);
		kfree(entry->userdata);
		kfree(entry);
	}
	spin_unlock_irqrestore(&p->userdata_list_lock, flag);

	set_current_vdec_fh(NULL);

	call_ret = ipc_call(ipc, p->vdec, ipc_vdec_close, NULL, 0, 0, &ret);
	if (call_ret < 0) {
		logm_error(v4l2_vdec, "ipc_vdec_close: call failed\n");
		mutex_lock(&fh->vdec_priv_lock);
		del_priv_list(p);
		del_priv(p);
		fh->vdec_priv = NULL;
		mutex_unlock(&fh->vdec_priv_lock);
		return call_ret;
	}

	mutex_lock(&fh->vdec_priv_lock);
	del_priv_list(p);
	del_priv(p);
	fh->vdec_priv = NULL;
	mutex_unlock(&fh->vdec_priv_lock);
	fh->vdec_h.got_first_displayed_event = 0;

	remove_proc_entry(fh->proc_status, vdec->vdec_proc_entry);

	logm_info(v4l2_vdec, "fh:%p, ret %d done\n", fh, ret);
	return ret;
}

static int v4l2_vdec_vidioc_streamoff(struct file *file, void *__fh,
									  enum v4l2_buf_type i)
{
	int ret = 0;

	struct vdec_fh *fh = (struct vdec_fh *)__fh;

	ret = vdec_streamoff(file, fh);
	if (ret < 0)
		logm_error(v4l2_vdec, "vdec_streamoff: call failed\n");

	logm_info(v4l2_vdec, "fh:%p, type %d done\n", fh, i);
	return ret;
}

static int v4l2_vdec_vidioc_querycap(struct file *file, void *__fh,
									 struct v4l2_capability *cap)
{
	struct vdec_fh *fh = (struct vdec_fh *)__fh;

	strncpy(cap->card, "v4l2_vdec", sizeof(cap->card) - 1);
	strncpy(cap->driver, "v4l2_vdec", sizeof(cap->driver) - 1);

	cap->bus_info[0] = 0;
	cap->device_caps = V4L2_CAP_VIDEO_OUTPUT;
	cap->capabilities = cap->device_caps | V4L2_CAP_DEVICE_CAPS;

	logm_info(v4l2_vdec, "fh:%p, caps:%x\n", fh, cap->capabilities);
	return 0;
}

static int v4l2_vdec_vidioc_s_fmt_vid_out(struct file *file, void *__fh,
										  struct v4l2_format *f)
{
	int i, ret = 0;

	struct vdec_fh *fh = (struct vdec_fh *)__fh;

	logm_info(v4l2_vdec, "fh:%p, type %d\n", fh, f->type);
	logm_info(v4l2_vdec, "fh:%p, pixelformat %c%c%c%c, (%d x %d)\n", fh,
			  f->fmt.pix.pixelformat & 0xFF,
			  (f->fmt.pix.pixelformat >> 8) & 0xFF,
			  (f->fmt.pix.pixelformat >> 16) & 0xFF,
			  (f->fmt.pix.pixelformat >> 24) & 0xFF, f->fmt.pix.width,
			  f->fmt.pix.height);

	for (i = 0; i < ARRAY_SIZE(__fourcc_db); i++) {
		if (__fourcc_db[i].fourcc == f->fmt.pix.pixelformat)
			break;
	}

	if (i == ARRAY_SIZE(__fourcc_db)) {
		fh->vdec_h.codec = LX_VDEC_CODEC_INVALID;
		fh->vdec_h.fourcc = 0;

		logm_error(v4l2_vdec, "fh:%p, not supported fourcc (%c%c%c%c)\n", fh,
				   f->fmt.pix.pixelformat & 0xFF,
				   (f->fmt.pix.pixelformat >> 8) & 0xFF,
				   (f->fmt.pix.pixelformat >> 16) & 0xFF,
				   (f->fmt.pix.pixelformat >> 24) & 0xFF);
		return -EINVAL;
	}

	fh->vdec_h.codec = __fourcc_db[i].codec;
	fh->vdec_h.fourcc = __fourcc_db[i].fourcc;
	logm_info(v4l2_vdec, "fh:%p, codec %d, fourcc %x\n", fh, fh->vdec_h.codec,
			  fh->vdec_h.fourcc);

	return ret;
}

static int v4l2_vdec_vidioc_g_fmt_vid_out(struct file *file, void *__fh,
										  struct v4l2_format *f)
{
	struct vdec_fh *fh = (struct vdec_fh *)__fh;

	logm_info(v4l2_vdec, "fh:%p, type %d\n", fh, f->type);

	return 0;
}

static int v4l2_vdec_vidioc_s_input(struct file *file, void *__fh,
									unsigned int i)
{
	struct vdec_fh *fh = (struct vdec_fh *)__fh;

	fh->vdec_h.input = i;

	logm_info(v4l2_vdec, "fh:%p, input %d\n", fh, i);
	return 0;
}

static int v4l2_vdec_vidioc_s_output(struct file *file, void *__fh,
									 unsigned int i)
{
	struct vdec_fh *fh = __fh;

	fh->vdec_h.output = i;

	logm_info(v4l2_vdec, "fh:%p, output %d\n", fh, i);
	return 0;
}

static int
v4l2_vdec_vidioc_subscribe_event(struct v4l2_fh *__fh,
								 const struct v4l2_event_subscription *sub)
{
	struct vdec_fh *fh = (struct vdec_fh *)__fh;

	logm_info(v4l2_vdec, "fh:%p, type 0x%x, id 0x%x\n", fh, sub->type, sub->id);

	if (sub->type != V4L2_EVENT_PRIVATE_EXT_VDEC_EVENT) {
		logm_error(v4l2_vdec,
				   "not V4L2_EVENT_PRIVATE_EXT_VDEC_EVENT type 0x%x, id 0x%x\n",
				   sub->type, sub->id);
		return -EINVAL;
	}

	switch (sub->id) {
	case V4L2_SUB_EXT_VDEC_FRAME:
	case V4L2_SUB_EXT_VDEC_PICINFO:
	case V4L2_SUB_EXT_VDEC_USERDATA:
		return v4l2_event_subscribe(__fh, sub, 16, NULL);

	default:
		return -EINVAL;
	}
}

static unsigned int v4l2_vdec_poll(struct file *file, poll_table *wait)
{
	int rc = 0;

	struct vdec_fh *fh = (struct vdec_fh *)file->private_data;
	unsigned long req_events = poll_requested_events(wait);

	logm_trace(v4l2_vdec, "fh:%p, req_events 0x%lx\n", fh, req_events);

	if (v4l2_event_pending(&fh->fh)) {
		rc |= POLLPRI;
	} else {
		poll_wait(file, &fh->fh.wait, wait);
	}

	logm_trace(v4l2_vdec, "fh:%p, rc 0x%x\n", fh, rc);
	return rc;
}

static void reset_vdec_handle(struct vdec_handle *vdec_h)
{
	vdec_h->port = -1;
	vdec_h->input = -1;
	vdec_h->output = -1;
	vdec_h->sync_on = 1;
	vdec_h->match_range = MATCH_RANGE;
	vdec_h->frame_advanced = 0;
	vdec_h->speed = -1;
	vdec_h->decode_mode = DECODE_MODE_ALL;
	vdec_h->freeze = 0;
	vdec_h->pvr = 0;
	vdec_h->hfr_type = 0;
	vdec_h->max_temporal_id = -1;
	vdec_h->display_offset = DISPLAY_DELAY;
	vdec_h->display_offset_set = 0;
	vdec_h->codec = LX_VDEC_CODEC_INVALID;
	vdec_h->drip_dec = 0;
	vdec_h->fourcc = 0;
	vdec_h->retry_count = 0;
	vdec_h->no_stc = 0;
	vdec_h->adec_master = 0;
	vdec_h->adec_ch = -1;
	vdec_h->got_first_displayed_event = 0;
	vdec_h->direct_mode = 0;

	return;
}

static int v4l2_vdec_fh_open(struct file *file)
{
	struct vdec_fh *fh;

	logm_noti(v4l2_vdec, "(%s, pid=%d, tgid=%d)\n", current->comm,
			  task_pid_nr(current), task_tgid_nr(current));

	fh = kzalloc(sizeof(struct vdec_fh), GFP_KERNEL);
	if (!fh) {
		logm_error(v4l2_vdec, "vdec: allocation of file handle failed \n");
		return (-ENOMEM);
	}

	v4l2_fh_init(&fh->fh, video_devdata(file));

	file->private_data = fh;
	fh->fh_id = FH_ID;
	fh->file = file;

	mutex_init(&fh->vdec_priv_lock);
	v4l2_fh_add(&fh->fh);

	reset_vdec_handle(&fh->vdec_h);

	logm_noti(v4l2_vdec, "fh:%p, fh:%p, id: %x\n", fh, fh->file, fh->fh_id);
	return 0;
}

static int v4l2_vdec_fh_release(struct file *file)
{
	struct vdec_fh *fh = (struct vdec_fh *)file->private_data;

	logm_noti(v4l2_vdec, "fh:%p, (%s, pid=%d, tgid=%d)\n", fh, current->comm,
			  task_pid_nr(current), task_tgid_nr(current));

	logm_info(v4l2_vdec, "fh:%p, close\n", fh);
	if (fh->vdec_priv) {
		logm_noti(v4l2_vdec, "fh:%p, vdec:%x close\n", fh, fh->vdec_priv->vdec);
		vdec_streamoff(file, fh);
	}

	v4l2_fh_release(file);

	return 0;
}

struct v4l2_file_operations v4l2_vdec_fops = {
	.owner = THIS_MODULE,
	.open = v4l2_vdec_fh_open,
	.release = v4l2_vdec_fh_release,
	.unlocked_ioctl = video_ioctl2,
	.poll = v4l2_vdec_poll,
};

struct v4l2_ioctl_ops v4l2_vdec_ioctl_ops = {
	.vidioc_querycap = v4l2_vdec_vidioc_querycap,
	.vidioc_streamon = v4l2_vdec_vidioc_streamon,
	.vidioc_streamoff = v4l2_vdec_vidioc_streamoff,
	.vidioc_s_ctrl = v4l2_vdec_vidioc_s_ctrl,
	.vidioc_g_ctrl = v4l2_vdec_vidioc_g_ctrl,
	.vidioc_s_ext_ctrls = v4l2_vdec_vidioc_s_ext_ctrls,
	.vidioc_g_ext_ctrls = v4l2_vdec_vidioc_g_ext_ctrls,
	.vidioc_s_fmt_vid_out = v4l2_vdec_vidioc_s_fmt_vid_out,
	.vidioc_g_fmt_vid_out = v4l2_vdec_vidioc_g_fmt_vid_out,
	.vidioc_s_input = v4l2_vdec_vidioc_s_input,
	.vidioc_s_output = v4l2_vdec_vidioc_s_output,

	.vidioc_log_status = v4l2_ctrl_log_status,
	.vidioc_subscribe_event = v4l2_vdec_vidioc_subscribe_event,
	.vidioc_unsubscribe_event = v4l2_event_unsubscribe,
};
