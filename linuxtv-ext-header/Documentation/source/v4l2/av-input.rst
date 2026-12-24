AV input
===============

.. seealso::

  :doc:`/status-files/external-input-status`

History
-------

======= ========== =================== =======
Version Date       Changed by          Comment
======= ========== =================== =======
1.0     2018-12-07 yusun85.lee@lge.com First release
======= ========== =================== =======

Overview
--------

CVBS signal has a special signal form which save the required bandwitdh for
transmitting moving-video, audio data, auxilary data. Analog Video Decoder is
the HW block that interprets the composite signal into video-digital-data. These
video-digital data can be used further video processing. Normally, Analog TV, AV input
receives CVBS siganl in TV.

Overview
^^^^^^^^

.. image:: av-input-overview.jpg
  :width: 100%
  :alt: AV Input Overview

Data Types
----------

* Standard V4L2 Data Types

  * :ref:`v4l2_std_id <v4l-dvb-apis:v4l2-std-id>`
  * :c:type:`v4l-dvb-apis:v4l2_control`
  * :c:type:`v4l-dvb-apis:v4l2_ext_control`
  * :c:type:`v4l-dvb-apis:v4l2_ext_controls`

* Extended V4L2 Data Types

  * :cpp:any:`v4l2_ext_avd_input_src`
  * :cpp:any:`v4l2_ext_video_rect`
  * :cpp:any:`v4l2_ext_avd_timing_info`


Function Calls
--------------

* Standard V4L2 Function Calls & Commands

  * :ref:`v4l2-open`
  * :ref:`v4l2-close`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_INPUT`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_INPUT`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_STD`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_STD`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_CTRL`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_CTRL`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_EXT_CTRLS`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_EXT_CTRLS`
  * :c:func:`v4l-dvb-apis:VIDIOC_QUERYCAP`

* Extended V4L2 Control ids

  * :c:macro:`V4L2_CID_EXT_AVD_PORT`
  * :c:macro:`V4L2_CID_EXT_AVD_TIMING_INFO`
  * :c:macro:`V4L2_CID_EXT_AVD_AUTO_TUNING_MODE`
  * :c:macro:`V4L2_CID_EXT_AVD_VIDEO_SYNC`
  * :c:macro:`V4L2_CID_EXT_AVD_CHANNEL_CHANGE`
