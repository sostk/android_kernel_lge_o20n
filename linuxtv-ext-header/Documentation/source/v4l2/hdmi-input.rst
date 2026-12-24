HDMI input
==========

.. seealso::

  :doc:`/status-files/external-input-status`

History
-------

.. _donghoon.keum: donghoon.keum@lge.com

======= ========== ============== =======
Version Date       Changed by     Comment
======= ========== ============== =======
1.5     2018-07-30 donghoon.keum_ 2.30 삭제
0.0.0   ...        ...            ...
======= ========== ============== =======

Overview
--------

The HDMI Block receives the HDMI TMDS signal, separates it into video, audio,
and additional information and delivers the information to the corresponding
module.

HDMI Block은 HDMI TMDS 신호를 받아 Video와 Audio 그리고 추가적인 정보로 분리하여
각각 해당하는 모듈로 정보를 전달 한다.

Overview
^^^^^^^^

.. image:: hdmi-input-overview.jpg
  :width: 100%
  :alt: HDMI Block Diagram

HDMI is composed of Source and Sink. The HDMI signal carries four differential
pairs consisting of TMDS data and clock channels. Channels carry video, audio
and auxiliary data. DDC is used to exchange information between source and sink,
and has EDID and HDCP. In addition, CEC and HEAC are supported, and CEC is used
as a one-line portocal to control equipment, while HEAC supports Ethernet
networking.

HDMI는 Source와 Sink로 구성된다. HDMI 신호는 TMDS data와 clock channel들로
구성된 네개의 differential pairs를 전달 한다. Channel들은 video, audio 그리고
auxiliary data들을 전달한다. DDC는 Source와 Sink의 정보 교환을 위해 이용 되며
EDID와 HDCP가 있다. 그리고 부가적으로 CEC와 HEAC를 지원하는데 CEC는 One line
Portocal로 장비의 제어를 위해 사용되며 HEAC는 Ethernet networking을 지원한다.

Packet Info.
  There are AVI, SPD and VSI information as Packet Information which is loaded
  on HDMI input signal. In addition to Video and Audio, HDMI has control
  information and can provide it. The HDMI DIL provides this information in MW.

  HDMI 입력 신호에 실려 오는 Packet Information으로 AVI, SPD, VSI 정보가 있다.
  HDMI는 Video, Audio외에 control 정보가 있어 이를 제공할 수 있다. HDMI
  DIL에서는 MW로 이러한 정보를 제공한다.

Timing Info.
  It means format information for HDMI signals and provides format information
  in MW.

  HDMI 신호에 대한 Format 정보를 의미 하며 MW로 Format 정보를 제공한다.

HPD
  (Hot Plug Detect.) Name of Pin No. 19 of HDMI port. When this signal is
  enabled, it is used for synchronization of source and sink (EDID, HDCP). The
  HDMI DIL provides a DIL that can control the HPD according to the application.

  (Hot Plug Detect.)  HDMI 단자의 19번 핀의 명칭. 이 신호 enable되면 Source와
  Sink의 동기화(EDID,HDCP)에 사용한다. HDMI DIL에서는 용도에 따라 HPD를 Control
  할 수 있는 DIL을 제공한다.

5V
  Name of Pin No. 18 of the HDMI port. Shows whether the source is connected or
  not, and MW determines whether or not the equipment is connected based on this
  information.

  HDMI 단자의 18번 핀의 명칭. Source의 연결 유무를 나타내며 MW에서 이러한 정보를
  바탕으로 장비의 연결 유,무를 파악한다.

MHL(RCP, Write Burst)
  MHL is a standard that can support HDMI with 4 pins. All processing for MHL is
  done in the chip driver. HDMI DIL provides DIL that transmits the remote
  control key value to control MHL equipment using MHL RCP and Write Burst
  Protocol.

  MHL은 4 Pin으로 HDMI을 지원할 수 있는 규격으로 MHL 대한 모든 처리는 Chip
  Driver에서 한다. HDMI DIL에서는 MHL의 RCP, Write Burst Protocal을 이용하여 MHL
  장비를 제어할 수 있도록 리모컨 Key 값을 전달하는 DIL을 제공한다.

EDID
  (Extended Display Identification Data.) Information about the signals that can
  be supported by the TV is provided to the Source through the EDID. The HDMI
  DIL provides the DIL to read and write the EDID, which is requested from the
  Sumdsvc menu.

  (Extended Display Identification Data.) TV에서 지원 가능한 신호에 대한 정보를
  EDID를 통해 Source에 제공한다. HDMI DIL에서는 EDID를 Read, Write 할 수 있도록
  DIL을 제공하며 이는 Sumdsvc 메뉴에서 요청한다.

Module Diagram
^^^^^^^^^^^^^^

.. image:: hdmi-input-module-diagram.jpg
  :width: 100%
  :alt: HDMI input module diagram

Data Types
----------

* Standard V4L2 Data Types

  * :c:type:`v4l-dvb-apis:v4l2_control`
  * :c:type:`v4l-dvb-apis:v4l2_ext_control`
  * :c:type:`v4l2_ext_controls`

* Extended V4L2 Data Types

  * :cpp:any:`v4l2_ext_hdmi_input_port`
  * :cpp:any:`v4l2_ext_hdmi_mode`
  * :cpp:any:`v4l2_ext_hdmi_color_depth`
  * :cpp:any:`v4l2_ext_hdmi_drm_eotf`
  * :cpp:any:`v4l2_ext_hdmi_drm_meta_desc`
  * :cpp:any:`v4l2_ext_hdmi_vsi_video_format`
  * :cpp:any:`v4l2_ext_hdmi_vsi_3d_structure`
  * :cpp:any:`v4l2_ext_hdmi_vsi_3d_ext_data`
  * :cpp:any:`v4l2_ext_hdmi_vsi_vic`
  * :cpp:any:`v4l2_ext_hdmi_packet_status`
  * :cpp:any:`v4l2_ext_hdmi_avi_csc`
  * :cpp:any:`v4l2_ext_hdmi_avi_active_info`
  * :cpp:any:`v4l2_ext_hdmi_avi_bar_info`
  * :cpp:any:`v4l2_ext_hdmi_avi_scan_info`
  * :cpp:any:`v4l2_ext_hdmi_avi_colorimetry`
  * :cpp:any:`v4l2_ext_hdmi_avi_picture_arc`
  * :cpp:any:`v4l2_ext_hdmi_avi_active_format_arc`
  * :cpp:any:`v4l2_ext_hdmi_avi_scaling`
  * :cpp:any:`v4l2_ext_hdmi_avi_it_content`
  * :cpp:any:`v4l2_ext_hdmi_avi_ext_colorimetry`
  * :cpp:any:`v4l2_ext_hdmi_avi_rgb_quantization_range`
  * :cpp:any:`v4l2_ext_hdmi_avi_ycc_quantization_range`
  * :cpp:any:`v4l2_ext_hdmi_avi_content_type`
  * :cpp:any:`v4l2_ext_hdmi_avi_additional_colorimetry`
  * :cpp:any:`v4l2_ext_hdmi_edid_size`
  * :cpp:any:`v4l2_ext_hdmi_hpd_state`
  * :cpp:any:`v4l2_ext_hdmi_dolby_hdr_type`
  * :cpp:any:`v4l2_ext_hdmi_hdcp_version`
  * :cpp:any:`v4l2_ext_hdmi_emp_type`
  * :cpp:any:`v4l2_ext_hdmi_link_type`
  * :cpp:any:`v4l2_ext_hdmi_link_lane_number`
  * :cpp:any:`v4l2_ext_hdmi_link_rate`
  * :cpp:any:`v4l2_ext_hdmi_audio_format`
  * :cpp:any:`v4l2_ext_hdmi_hdcp_auth_status`
  * :cpp:any:`v4l2_ext_hdmi_error_type`
  * :cpp:any:`v4l2_ext_hdmi_expert_setting_type`
  * :cpp:any:`v4l2_ext_hdmi_override_eotf`
  * :cpp:any:`v4l2_ext_video_rect`
  * :cpp:any:`v4l2_ext_hdmi_timing_info`
  * :cpp:any:`v4l2_ext_hdmi_drm_info`
  * :cpp:any:`v4l2_ext_hdmi_in_packet`
  * :cpp:any:`v4l2_ext_hdmi_vsi_info`
  * :cpp:any:`v4l2_ext_hdmi_spd_info`
  * :cpp:any:`v4l2_ext_hdmi_avi_info`
  * :cpp:any:`v4l2_ext_hdmi_packet_info`
  * :cpp:any:`v4l2_ext_hdmi_edid`
  * :cpp:any:`v4l2_ext_hdmi_connection_state`
  * :cpp:any:`v4l2_ext_hdmi_hpd`
  * :cpp:any:`v4l2_ext_hdmi_dolby_hdr`
  * :cpp:any:`v4l2_ext_hdmi_hdcp_key`
  * :cpp:any:`v4l2_ext_hdmi_vrr_frequency`
  * :cpp:any:`v4l2_ext_hdmi_emp_info`
  * :cpp:any:`v4l2_ext_hdmi_hdcp_repeater`
  * :cpp:any:`v4l2_ext_hdmi_phy_status`
  * :cpp:any:`v4l2_ext_hdmi_link_status`
  * :cpp:any:`v4l2_ext_hdmi_video_status`
  * :cpp:any:`v4l2_ext_hdmi_audio_status`
  * :cpp:any:`v4l2_ext_hdmi_hdcp14_status`
  * :cpp:any:`v4l2_ext_hdmi_hdcp22_status`
  * :cpp:any:`v4l2_ext_hdmi_hdcp_status`
  * :cpp:any:`v4l2_ext_hdmi_scdc_status`
  * :cpp:any:`v4l2_ext_hdmi_diagnostics_status`
  * :cpp:any:`v4l2_ext_hdmi_error_status`
  * :cpp:any:`v4l2_ext_hdmi_expert_setting`
  * :cpp:any:`v4l2_ext_hdmi_override_drm_info`
  * :cpp:any:`v4l2_ext_hdmi_hpd_low_duration_dc_on`

Function Calls
--------------

* Standard V4L2 Function Calls & Commands

  * :ref:`v4l2-open`
  * :ref:`v4l2-close`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_INPUT`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_INPUT`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_CTRL`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_CTRL`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_EXT_CTRLS`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_EXT_CTRLS`
  * :c:func:`v4l-dvb-apis:VIDIOC_QUERYCAP`

* Extended V4L2 Control ids

  * :c:macro:`V4L2_CID_EXT_HDMI_TIMING_INFO`
  * :c:macro:`V4L2_CID_EXT_HDMI_DRM_INFO`
  * :c:macro:`V4L2_CID_EXT_HDMI_VSI_INFO`
  * :c:macro:`V4L2_CID_EXT_HDMI_SPD_INFO`
  * :c:macro:`V4L2_CID_EXT_HDMI_AVI_INFO`
  * :c:macro:`V4L2_CID_EXT_HDMI_PACKET_INFO`
  * :c:macro:`V4L2_CID_EXT_HDMI_EDID`
  * :c:macro:`V4L2_CID_EXT_HDMI_CONNECTION_STATE`
  * :c:macro:`V4L2_CID_EXT_HDMI_HPD`
  * :c:macro:`V4L2_CID_EXT_HDMI_POWER_OFF`
  * :c:macro:`V4L2_CID_EXT_HDMI_DOLBY_HDR`
  * :c:macro:`V4L2_CID_EXT_HDMI_HDCP_KEY`
  * :c:macro:`V4L2_CID_EXT_HDMI_DISCONNECT`
  * :c:macro:`V4L2_CID_EXT_HDMI_VRR_FREQUENCY`
  * :c:macro:`V4L2_CID_EXT_HDMI_EMP_INFO`
  * :c:macro:`V4L2_CID_EXT_HDMI_HDCP_REPEATER`
  * :c:macro:`V4L2_CID_EXT_HDMI_PHY_STATUS`
  * :c:macro:`V4L2_CID_EXT_HDMI_LINK_STATUS`
  * :c:macro:`V4L2_CID_EXT_HDMI_VIDEO_STATUS`
  * :c:macro:`V4L2_CID_EXT_HDMI_AUDIO_STATUS`
  * :c:macro:`V4L2_CID_EXT_HDMI_HDCP_STATUS`
  * :c:macro:`V4L2_CID_EXT_HDMI_SCDC_STATUS`
  * :c:macro:`V4L2_CID_EXT_HDMI_DIAGNOSTICS_STATUS`
  * :c:macro:`V4L2_CID_EXT_HDMI_ERROR_STATUS`
  * :c:macro:`V4L2_CID_EXT_HDMI_EXPERT_SETTING`
  * :c:macro:`V4L2_CID_EXT_HDMI_OVERRIDE_EOTF`
  * :c:macro:`V4L2_CID_EXT_HDMI_QUERYCAP`
  * :c:macro:`V4L2_CID_EXT_HDMI_HPD_LOW_DURATION_DC_ON`

