VDEC
====

.. note::

  문서화. 크게 VDEC과 VDO 두 가지로 나뉘어 있음

History
--------

.. _seong.lee: seong.lee@lge.com

======= ========== ============ =======
Version Date       Changed by   Comment
======= ========== ============ =======
1.0.18  2019-06-13 `seong.lee`_ 2.32 ~ 2.34
0.0.0   ...        ...          ...
======= ========== ============ =======

Version number is managed as follows:

* First digit: means SEETV version at present.
* Second digit: SEETV version update I / G update year (I / G update year, not
  development model release year)
* Third digit: Modify in case of API addition, interface change, or document
  content modification. (Even if the same person revises the same date several
  times, the version will be by only 1.)

Overview
--------

The VDEC module receives Video PES data received from the Demux, and is
responsible for delivering the picture created by video decoding to the SCALER
according to the display time.

Overview
^^^^^^^^

.. image:: vdec-overview.png
  :width: 100%
  :alt: VDEC Overview

VTP ( Video Transport Processor )
  VTP is a module that receives Video PES data from Demux and stores it in CPB.
  It can be operated simply as a path that receives Video PES from Demux to CPB,
  or it can receive video PES data and extract header information separately.
  This may vary depending on the VDEC driver architecture.

CPB ( Coded Picture Buffer )
  CPB is a buffer that temporarily stores coded frames received from VTP. When
  decoding, the coded frame is taken from the VDEC Decoder.

DPB ( Decoded Picture Buffer )
  DPB is a buffer that temporarily stores a picture decoded by a VDEC decoder.
  VDO transfers Picture to VSC according to AV sync logic.

VDO
  The VDO refers to the STC (System Time Clock) and PTS (Presentation Time
  Stamp) taken from the Demux and delivers the Picture and Picture Info
  information to the VSC according to the AV sync logic.

VSC ( Video Scaler )
  The VSC do Scale Up / Scale Down / window position setting to be displayed on
  the screen by adjusts the in / out area of the decoded picture.

Scope
^^^^^

The main function of the VDEC module is to receive video PES input from the
demux and perform decoding according to the set codec, and transmit the picture
decoded in the scaler according to the PTS (Presentation Time Stamp) according
to the AV sync logic. The main features are as follows.

#. Video PES data Decoding
#. AV sync control
#. Decoded Picture & Picture info transfer
#. Userdata parsing & transfer

Data Types
----------

* Standard V4L2 Data Types - V4L2 Standard Data Type to be supported for SEETV
  development

  * :c:type:`v4l-dvb-apis:v4l2_control`
  * :c:type:`v4l2_pix_format`
  * :c:type:`v4l2_format`
  * :cpp:any:`v4l2_ext_control`
  * :cpp:any:`v4l2_ext_controls`
  * :c:type:`v4l2_event_subscription`
  * :c:type:`v4l-dvb-apis:v4l2_event`

* Extended V4L2 Data Types

  * :cpp:any:`v4l2_ext_vdec_video_info`
  * :cpp:any:`v4l2_ext_decoder_status`
  * :cpp:any:`v4l2_ext_stream_info`
  * :cpp:any:`v4l2_ext_picinfo_msg_ext`

* Extened V4L2 subscription Type

  * :c:macro:`V4L2_EVENT_PRIVATE_EXT_VDEC_EVENT`

* Extened VDEC subscription id

  * :c:macro:`V4L2_SUB_EXT_VDEC_FRAME`
  * :c:macro:`V4L2_SUB_EXT_VDEC_PICINFO`
  * :c:macro:`V4L2_SUB_EXT_VDEC_USERDATA`

* VDO - Extended V4L2 Data Types

  * :cpp:any:`v4l2_ext_vdec_vdo_connection`

Data Types
----------

* Standard V4L2 Function Calls & Commands - V4L2 Standard Function Calls to be
  supported for SEETV development

  * :ref:`v4l2-open`
  * :ref:`v4l2-close`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_CTRL`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_CTRL`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_FMT`
  * :c:func:`v4l-dvb-apis:VIDIOC_STREAMON`
  * :c:func:`v4l-dvb-apis:VIDIOC_STREAMOFF`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_EXT_CTRLS`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_EXT_CTRLS`
  * :c:func:`v4l-dvb-apis:VIDIOC_DQEVENT`
  * :c:func:`v4l-dvb-apis:VIDIOC_SUBSCRIBE_EVENT`
  * :c:func:`v4l-dvb-apis:VIDIOC_UNSUBSCRIBE_EVENT`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_INPUT`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_OUTPUT`

* Extended V4L2 Function Calls & Commands

  * :c:macro:`V4L2_CID_EXT_VDEC_CHANNEL`
  * :c:macro:`V4L2_CID_EXT_VDEC_RESETTING`
  * :c:macro:`V4L2_CID_EXT_VDEC_AV_SYNC`
  * :c:macro:`V4L2_CID_EXT_VDEC_FRAME_ADVANCE`
  * :c:macro:`V4L2_CID_EXT_VDEC_DECODING_SPEED`
  * :c:macro:`V4L2_CID_EXT_VDEC_DECODE_MODE`
  * :c:macro:`V4L2_CID_EXT_VDEC_FREEZE_MODE`
  * :c:macro:`V4L2_CID_EXT_VDEC_STC_MODE`
  * :c:macro:`V4L2_CID_EXT_VDEC_AUDIO_CHANNEL`
  * :c:macro:`V4L2_CID_EXT_VDEC_DISPLAY_DELAY`
  * :c:macro:`V4L2_CID_EXT_VDEC_LIPSYNC_MASTER`
  * :c:macro:`V4L2_CID_EXT_VDEC_VSYNC_THRESHOLD`
  * :c:macro:`V4L2_CID_EXT_VDEC_PVR_MODE`
  * :c:macro:`V4L2_CID_EXT_VDEC_HFR_TYPE`
  * :c:macro:`V4L2_CID_EXT_VDEC_TEMPORAL_ID_MAX`
  * :c:macro:`V4L2_CID_EXT_VDEC_DIRECT_MODE`
  * :c:macro:`V4L2_CID_EXT_VDEC_DRIPDEC_MODE`
  * :c:macro:`V4L2_CID_EXT_VDEC_ECP_INFO_NOTI`
  * :c:macro:`V4L2_CID_EXT_VDEC_ECP_OFFSET`
  * :c:macro:`V4L2_CID_EXT_VDEC_ECP_SIZE`
  * :c:macro:`V4L2_CID_EXT_VDEC_USER_EVENT_DATA`
  * :c:macro:`V4L2_CID_EXT_VDEC_PICINFO_EVENT_DATA`
  * :c:macro:`V4L2_CID_EXT_VDEC_DECODER_STATUS`
  * :c:macro:`V4L2_CID_EXT_VDEC_STREAM_INFO`
  * :c:macro:`V4L2_CID_EXT_VDEC_DIRECT_ESDATA`
  * :c:macro:`V4L2_CID_EXT_VDEC_VIDEO_INFO`
  * :c:macro:`V4L2_CID_EXT_VDEC_PICINFO_EVENT_DATA_EXT`
  * :c:macro:`V4L2_CID_EXT_VDEC_DRIPDEC_PICTURE`
  * :c:macro:`V4L2_CID_EXT_VDEC_DECODED_PICTURE_BUFFER`

* VDO - Extended V4L2 Function Calls & Commands

  * :c:macro:`V4L2_CID_EXT_VDO_VDEC_PORT`
  * :c:macro:`V4L2_CID_EXT_VDO_VDEC_CONNECTING`
  * :c:macro:`V4L2_CID_EXT_VDO_VDEC_DISCONNECTING`

Exception case
--------------

* If there are resources that are not cleaned up while the system is shutting
  down, it should be cleaned up.
* If all fd of the decoder are closed, the decoder should stop even if
  vidioc_streamoff is not called.
* If all the fds of the decoder are closed, the connection with the VDO should
  be cleaned up from VDEC.  But The connection information with VDO should be
  maintained for recovery.
* If the decoder is open again after close, vidioc_streamon, if the VDO is
  connected, the connection should be restored.
* If the VDEC connection / disconnection occurs after VDEC is all cleaned up,
  the connection information should be updated.

Reference
---------

* [VDEC][V4L2] Video Decoder(VDEC) Driver Interface architecture document - http://collab.lge.com/main/pages/viewpage.action?pageId=811961508
* :ref:`v4l-dvb-apis:v4l2spec`
* [V4L2] VDEC DIRECT interface - http://collab.lge.com/main/display/~dongsun.kim/%5BV4L2%5D+VDEC+DIRECT+interface
