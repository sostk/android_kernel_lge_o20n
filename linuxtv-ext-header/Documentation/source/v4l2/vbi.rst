VBI
===

History
-------

======= ========== ======================= =======
Version Date       Changed by              Comment
======= ========== ======================= =======
1.2     2019-02-26 sangchul87.park@lge.com Add extension command V4L2_CID_EXT_VBI_FLUSH
0.0.0   ...        ...                     ...
======= ========== ======================= =======

Overview
--------

VBI is an abbreviation of Vertical Blanking Interval, a gap in the sequence of
lines of an analog video signal.

Data can be transmitted in VBI such as CC, TTX, VPS, WSS.

https://linuxtv.org/downloads/v4l-dvb-apis/uapi/v4l/dev-sliced-vbi.html#c.v4l2_sliced_vbi_format

Overview
^^^^^^^^

.. image:: vbi-overview.jpg
  :width: 100%
  :alt: VBI Overview

Data Types
----------

* :c:type:`v4l-dvb-apis:v4l2_control`

  * :c:func:`v4l-dvb-apis:VIDIOC_S_CTRL`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_CTRL`

* :c:type:`v4l-dvb-apis:v4l2_ext_control`

  * :c:func:`v4l-dvb-apis:VIDIOC_S_EXT_CTRLS`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_EXT_CTRLS`

* :c:type:`v4l2_ext_controls`

Function Calls
--------------

* :ref:`v4l2-open`
* :ref:`v4l2-close`
* :ref:`v4l-dvb-apis:VIDIOC_STREAMON`
* :ref:`v4l-dvb-apis:VIDIOC_G_FMT`
* :ref:`v4l-dvb-apis:func-read`
* :c:macro:`V4L2_CID_EXT_VBI_COPY_PROTECTION_INFO`
* :c:macro:`V4L2_CID_EXT_VBI_FLUSH`
