Scaler
======

.. seealso::

  :doc:`/status-files/scaler-status`

.. _seonghoon1128.do: seonghoon1128.do@lge.com

History
-------

======= ========== ================= =======
Version Date       Changed by        Comment
======= ========== ================= =======
1.9     2020-06-10 sangchul87.park   add new CID : V4L2_CID_EXT_VSC_ORBIT_WINDOW, V4L2_CID_EXT_VSC_ORBIT_MOVE
1.8     2019-07-18 seonghoon1128.do_ add new air play mode : V4L2_CID_EXT_VSC_ADAPTIVE_STREAM
0.0.0   ...        ...               ...
======= ========== ================= =======

Overview
--------

Scaler module is a module that receives video selected in Video Front End and
deals with video signal processing / scaling / capture.

Overview
^^^^^^^^

.. image:: scaler-overview.bmp
  :width: 100%
  :alt: Scaler Overview

Scope
^^^^^

The main function of the Scaler module is to receive the video input selected
from FE(FrontEnd), display the video to Main/Sub window and transmit the video
output to PQ/FRC. The main features provided are as follows.

* Video signal processing
* Input video connection
* Set video size.
* Set video mode(main/pip/2ndtv/capture)
* Get video memory data
* Control video mute
* Control video freeze

Data Types
----------

* :c:type:`v4l-dvb-apis:v4l2_control`

  * :c:func:`v4l-dvb-apis:VIDIOC_S_CTRL`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_CTRL`

* :c:type:`v4l-dvb-apis:v4l2_ext_controls`

  * :c:func:`v4l-dvb-apis:VIDIOC_S_EXT_CTRLS`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_EXT_CTRLS`

* :c:type:`v4l-dvb-apis:v4l2_event`

  * :c:func:`v4l-dvb-apis:VIDIOC_DQEVENT`

Function Calls
--------------

* :ref:`v4l2-open`
* :ref:`v4l2-close`
* :c:macro:`V4L2_CID_EXT_VSC_CONNECT_INFO`
* :c:macro:`V4L2_CID_EXT_VSC_VDO_MODE` (Not Use)
* :c:macro:`V4L2_CID_BG_COLOR` (Not in header)
* :c:macro:`V4L2_CID_EXT_VSC_HDR_TYPE`
* :c:macro:`V4L2_CID_EXT_VSC_WIN_REGION`
* :c:macro:`V4L2_CID_EXT_VSC_FREEZE`
* :c:macro:`V4L2_CID_EXT_VSC_RGB444`
* :c:macro:`V4L2_CID_EXT_VSC_ADAPTIVE_STREAM`
* :c:macro:`V4L2_CID_EXT_VSC_FRAME_DELAY`
* :c:macro:`V4L2_CID_EXT_VSC_WIN_PROP`
* :c:macro:`V4L2_CID_EXT_VSC_ZORDER`
* :c:macro:`V4L2_CID_EXT_VSC_PATTERN`
* :c:macro:`V4L2_CID_EXT_VSC_LIMITED_WIN_RATIO`
* :c:macro:`V4L2_CID_EXT_VSC_LATENCY_PATTERN`
* :c:macro:`V4L2_CID_EXT_VSC_SUBSCRIBE_MUTE_OFF`
* :c:macro:`V4L2_CID_EXT_VSC_SUBSCRIBE_ACTIVE_WIN`
* :c:macro:`V4L2_CID_EXT_VSC_ACTIVE_WIN_INFO`
* :c:macro:`V4L2_CID_EXT_VSC_FREEZE_FRAME_BUFFER`
* :c:macro:`V4L2_CID_EXT_VSC_READ_FRAME_BUFFER_INFO`
* :c:macro:`V4L2_CID_EXT_VSC_OCCUPATION_SUB_SCALER`
* :c:macro:`V4L2_CID_EXT_VSC_ORBIT_WINDOW`
* :c:macro:`V4L2_CID_EXT_VSC_ORBIT_MOVE`
* :c:func:`v4l-dvb-apis:VIDIOC_QUERYCAP`
* :c:macro:`V4L2_CID_EXT_VSC_SUBSCRIBE_APPLYING_DONE_WINDOW_REGION`
* :c:macro:`V4L2_CID_EXT_VSC_SUBSCRIBE_ADAPTIVE_STREAM_AR_INFORMATION` (Not Use, We will request this feature on webOS5.5)
