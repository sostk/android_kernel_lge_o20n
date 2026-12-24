#ifndef _V4L2_VSC_EVENT_H
#define _V4L2_VSC_EVENT_H
#include "linux/v4l2-ext/videodev2-ext.h"
#include "vp_kwrap.h"

#ifndef V4L2_EXT_VSC_INPUT_SRC_FB
#define V4L2_EXT_VSC_INPUT_SRC_FB (V4L2_EXT_VSC_INPUT_SRC_JPEG+1)
#endif

enum vsc_feedback_position {
	FB_NONE,        // fb disable (ATV Rec.)
	FB_WITHOUT_OSD,
	FB_WITH_OSD,
	FB_OSD_ONLY
};

#if 0//ndef V4L2_CID_EXT_VSC_ORBIT_WINDOW
#define V4L2_CID_EXT_VSC_ORBIT_WINDOW (V4L2_CID_USER_EXT_VSC_BASE + 17)
#define V4L2_CID_EXT_VSC_ORBIT_MOVE   (V4L2_CID_USER_EXT_VSC_BASE + 18)
#define V4L2_CID_EXT_VSC_SUBSCRIBE_BSP_ERROR   (V4L2_CID_USER_EXT_VSC_BASE + 36)
#define V4L2_CID_EXT_VSC_SUBSCRIBE_VIDEO_DELAY   (V4L2_CID_USER_EXT_VSC_BASE + 37)

struct v4l2_ext_vsc_orbit_window {
	struct v4l2_ext_video_rect 		osd_input;
	struct v4l2_ext_video_rect 		video_input;
	struct v4l2_ext_video_rect 		osd_output;
	struct v4l2_ext_video_rect 		video_output;
};
struct v4l2_ext_vsc_orbit_move {
	struct v4l2_ext_video_rect 		osd_input;
	struct v4l2_ext_video_rect 		video_input;
	struct v4l2_ext_video_rect 		osd_output;
	struct v4l2_ext_video_rect 		video_output;
};
#endif // #ifndef V4L2_CID_EXT_VSC_ORBIT_WINDOW

// start VIDIOC_S_EXT_CTRLS
int vsc_open(BOOLEAN flag, UINT8 win);
int vsc_set_input(BOOLEAN flag, UINT8 win, struct v4l2_ext_vsc_connect_info *p);
int vsc_set_win_info(BOOLEAN flag, UINT8 win, UINT8 ani, struct v4l2_ext_vsc_win_region *p);
int vsc_set_sub_mode(BOOLEAN flag, UINT8 win, struct v4l2_ext_vsc_win_prop *p);
int vsc_set_zorder(BOOLEAN flag, UINT8 win, struct v4l2_ext_vsc_zorder *p);
int vsc_set_latency_pattern(BOOLEAN flag, UINT8 win, struct v4l2_ext_vsc_latency_pattern_info *p);
int vsc_set_vdo_mode(BOOLEAN flag, UINT8 win, struct v4l2_ext_vsc_vdo_mode *p);
int vsc_set_read_frame_buffer(BOOLEAN flag, UINT8 win, struct v4l2_ext_vsc_pixel_color_info *p);
int vsc_set_quad_mode(BOOLEAN flag, UINT8 win, unsigned int *p);

// start VIDIOC_S_CTRL
int vsc_set_mute(BOOLEAN flag, UINT8 win, SINT32 *p);
int vsc_set_freeze(BOOLEAN flag, UINT8 win, SINT32 *p);
int vsc_set_pattern(BOOLEAN flag, UINT8 win, SINT32 *p);
int vsc_set_frame_delay(BOOLEAN flag, UINT8 win, SINT32 *p);
int vsc_set_adaptives_stream(BOOLEAN flag, UINT8 win, SINT32 *p);
int vsc_set_rgb444(BOOLEAN flag, UINT8 win, SINT32 *p);
int vsc_set_hdr_ipc_type(UINT8 wid, UINT32 ipc_mode, UINT32 from);
int vsc_set_hdr_type(BOOLEAN flag, UINT8 win, SINT32 *p);
int vsc_set_cvi_frz(BOOLEAN flag, UINT8 win, SINT32 *p);
int vsc_set_sub_occupy(BOOLEAN flag, UINT8 win, SINT32 *p);
int vsc_set_local_mute(BOOLEAN flag, UINT8 win, SINT32 *p);
int vsc_set_ipc_mode(BOOLEAN flag, UINT8 win, UINT32 *p);
void vsc_setactivevideowindbg(BOOLEAN flag, SINT32 *p);
int vsc_registeractivevideowindowcallback(BOOLEAN flag, UINT8 win);
int vsc_set_read_cvi_pixel(BOOLEAN flag, UINT8 win, struct v4l2_ext_vsc_pixel_color_info *p);
int v4l2_vsc_switchmcu(int id);
int v4l2_vsc_keep_submode(int flag);
void vsc_v4l2_vp_thread(void);
void vsc_v4l2_vp_init(void);
struct v4l2_ext_vsc_input_src_info  vsc_v4l2_get_input(UINT8 win);
int vsc_get_timinginfo(UINT8 win, kwrap_vp_timing_info_t *ti);
int vsc_set_fbpos(enum vsc_feedback_position pos);
int vsc_set_orbit_window(BOOLEAN flag, UINT8 win, struct v4l2_ext_vsc_orbit_window *p);
int vsc_set_orbit_move(BOOLEAN flag, UINT8 win, struct v4l2_ext_vsc_orbit_move *p);
int vsc_check_csc_err(char *str);
int vsc_check_fw_err(char *str);
int vsc_check_cvi_err(char *str);
#endif //_V4L2_VSC_EVENT_H
