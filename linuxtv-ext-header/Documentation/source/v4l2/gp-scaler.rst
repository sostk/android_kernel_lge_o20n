GP Scaler
=============

History
-------

.. _jongsang.park: jongsang.park@lge.com
.. _dongheon.kim: dongheon.kim@lge.com
.. _sangho.jo: sangho.jo@lge.com

======= ========== ================= =======
Version Date       Changed by        Comment
======= ========== ================= =======
1.2     2020-05-22 sangho.jo_        Add define for adaptive streaming
1.1     2020-05-07 dongheon.kim_     Add define for active region detection
1.0     2020-04-27 jongsang.park_    First release
0.0.0   ...        ...               ...
======= ========== ================= =======

Overview
--------

System context
^^^^^^^^^^^^^^

Generic AV is designed as a Unified Compositor that integrates hardware video rendering (R / W video rendering) and graphic rendering (Rendering), which was previously divided. General Purpose Scaler can be modeled as a capture (grabbing) device can do. So General Purpose Scaler Driver Must support next 3 things.

.. image:: gpscaler-context.png
  :width: 100%
  :alt: System Context Diagram

[VDEC]-[VDO]-[GP Scaler] Connection Control(Support Multiple Instances)
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

1) Can connect VDEC and VDO by setting VIDIOC_S_CTRL with VDEC instance number and
   VDO for gpscaler.(Please refer to the vdec v4l2 guide doc)
2) Can connect GP Scaler and 1) by setting VIDIOC_S_INPUT with VDEC instance number and GP Scaler.
3) Should support multiple instances of [VDEC]-[VDO]-[GP Scaler] connection like above
   diagram.

.. image:: gpscaler-block-1.png
  :width: 100%
  :alt: Gpscaler block 1 diagram

Size Control
^^^^^^^^^^^^

1) Can control the size for scale down by setting VIDIOC_S_FMT.
2) The image format should be YUV420 to reduce bandwidth.
3) Can get the width and height information which was set by VIDIOC_S_FMT after
   DQBUF by VIDIOC_G_FMT.

.. image:: gpscaler-block-2.png
  :width: 100%
  :alt: Gpscaler block 2 diagram

DMA Buffer Control
^^^^^^^^^^^^^^^^^^

1) The DMA Buffers(VIDIOC_REQBUFFS-VIDIOC_EXPBUF-VIDIOC_QBUF) will Set like below diagram.
   The DMA buffers will be filled after VIDIOC_STREAMON
   If a DMA Bufferer is filled fully, data wil be got by using poll.

.. image:: gpscaler-block-3.png
  :width: 100%
  :alt: Gpscaler block 3 diagram

2) If dmabuf#1 is filled fully like below diagram, the fd of dmabuf#1 which can be got by
   VIDIOC_DQBUF will be passed into LSM by
   wayland protocol.

.. image:: gpscaler-block-4.png
  :width: 100%
  :alt: Gpscaler block 4 diagram

3) LSM will return the fd of dmabuf#1 after LSM uses all of it.

.. image:: gpscaler-block-5.png
  :width: 100%
  :alt: Gpscaler block 5 diagram

4) The fd of dmabuff#1 will be enqueued again by VIDIOC_QBUF.
   2) ~ 4) will be repeated but the number of dmabuff just will be changed.

.. image:: gpscaler-block-6.png
  :width: 100%
  :alt: Gpscaler block 6 diagram

5) This DMA Buffer control can be stopped by VIDIOC_STRAMOFF if the data don't be
   needed any more.

.. image:: gpscaler-block-7.png
  :width: 100%
  :alt: Gpscaler block 7 diagram


GP Scaler device information
^^^^^^^^^^^^^^^^^^^^^^^^^^^^

The following shows the minor number and extension control IDs of the GP Scaler

.. code-block:: cpp
  :linenos:

  #define V4L2_EXT_DEV_NO_VDOGAV      27
  #define V4L2_EXT_DEV_NO_GPSCALER    70
  #define V4L2_EXT_DEV_PATH_VDOGAV "/dev/video27"
  #define V4L2_EXT_DEV_PATH_GPSCALER "/dev/video70"

  /* User-class control Bases */
  #define V4L2_CID_USER_EXT_GPSCALER_BASE (V4L2_CID_USER_BASE + 0xA000)
  /* Gpscaler class control IDs */
  #define V4L2_CID_EXT_GPSCALER_MAX_FRAME_SIZE (V4L2_CID_USER_EXT_GPSCALER_BASE + 1)
  #define V4L2_CID_EXT_GPSCALER_INPUT_FRAME_SIZE (V4L2_CID_USER_EXT_GPSCALER_BASE + 2)
  #define V4L2_CID_EXT_GPSCALER_ACTIVE_REGION_DETECTION_MODE (V4L2_CID_USER_EXT_GPSCALER_BASE + 3)
  #define V4L2_CID_EXT_GPSCALER_ACTIVE_REGION_DETECTION_INFO_H (V4L2_CID_USER_EXT_GPSCALER_BASE + 4)
  #define V4L2_CID_EXT_GPSCALER_ACTIVE_REGION_DETECTION_INFO_V (V4L2_CID_USER_EXT_GPSCALER_BASE + 5)


Function Calls
--------------

* Standard Control Information For Implementation

  * :c:func:`v4l-dvb-apis:VIDIOC_QUERYCAP`

  * :c:func:`v4l-dvb-apis:VIDIOC_ENUMINPUT`

    Reference. In Generic AV, this interface can get index [0 ~ (Max Vdec Instance Num -1)]
    to know the maximum number of Instances (number of VDEC connections) supported by GP Scaler,
    otherwise return EINVAL

  * :c:func:`v4l-dvb-apis:VIDIOC_G_INPUT`

  * :c:func:`v4l-dvb-apis:VIDIOC_S_INPUT`

    Reference. In Generic AV, vdec instance number to be connected with * argp is set by this interface.
    If it is set to greater than max vdec Instance number, EINVAL is returned

  * :c:func:`v4l-dvb-apis:VIDIOC_ENUM_FMT`

  * :c:func:`v4l-dvb-apis:VIDIOC_G_FMT`

    Reference. In Generic AV, this interface returns the default value (or the size of the input frame)
    if VIDIOC_G_FMT is performed before VIDIOC_S_FMT, and returns the actual Scale result of the frame
    passed to DQBUF after VIDIOC_S_FMT is set. The stride value should be inserted in bytesperline variable
    of argument v4l2 _format struct by driver

  * :c:func:`v4l-dvb-apis:VIDIOC_S_FMT`

    Reference. In Generic AV, the stride value should be inserted in bytesperline variable of argument
    v4l2_format struct by driver

  * :c:func:`v4l-dvb-apis:VIDIOC_TRY_FMT`

    Reference. In Generic AV, the stride value should be inserted in bytesperline variable of argument
    v4l2_format struct by driver

  * :c:func:`v4l-dvb-apis:VIDIOC_ENUM_FRAMEINTERVALS`

  * :c:func:`v4l-dvb-apis:VIDIOC_ENUM_FRAMESIZES`

  * :c:func:`v4l-dvb-apis:VIDIOC_REQBUFS`

    Reference. In Generic AV, if the application sets count variable value of v4l2_requestbuffers structure by
    this interface, driver should be worked like below following MIN_BUFFERS which can be returned by
    VIDIOC_G_CTRL/VIDIOC_QUERYMENU/VIDIOC_QUERYCTRL ioctl

    1) count == 0 : buffer free
    2) 0 < count < MIN_BUFFERS : Invalid argument error return
    3) count >= MIN_BUFFERS : set buffer into MIN_BUFFERS value

  * :c:func:`v4l-dvb-apis:VIDIOC_CREATE_BUFS`

  * :c:func:`v4l-dvb-apis:VIDIOC_QUERYBUF`

  * :c:func:`v4l-dvb-apis:VIDIOC_EXPBUF`

  * :c:func:`v4l-dvb-apis:VIDIOC_QBUF`

  * :c:func:`v4l-dvb-apis:VIDIOC_DQBUF`

  * :c:func:`v4l-dvb-apis:VIDIOC_STREAMON`

  * :c:func:`v4l-dvb-apis:VIDIOC_STREAMOFF`

  * :c:func:`v4l-dvb-apis:VIDIOC_QUERYCTRL`

    Reference. In Generic AV, this interface returns the number of buffers
    only if id is V4L2_CID_MIN_BUFFERS_FOR_CAPTURE

  * :c:func:`v4l-dvb-apis:VIDIOC_QUERY_EXT_CTRL`

  * :c:func:`v4l-dvb-apis:VIDIOC_QUERYMENU`

    Reference. In Generic AV, this interface returns the number of buffers
    only if id is V4L2_CID_MIN_BUFFERS_FOR_CAPTURE

  * :c:func:`v4l-dvb-apis:VIDIOC_G_CTRL`

    Reference. In Generic AV, this interface returns the number of buffers
    only if id is V4L2_CID_MIN_BUFFERS_FOR_CAPTURE

  * :c:func:`v4l-dvb-apis:VIDIOC_G_PARM`

  * :c:func:`v4l-dvb-apis:VIDIOC_S_PARM`


* Extended Control Information For Implementation

  * :c:macro:`V4L2_CID_EXT_GPSCALER_MAX_FRAME_SIZE`
  * :c:macro:`V4L2_CID_EXT_GPSCALER_INPUT_FRAME_SIZE`
  * :c:macro:`V4L2_CID_EXT_GPSCALER_ACTIVE_REGION_DETECTION_MODE`
  * :c:macro:`V4L2_CID_EXT_GPSCALER_ACTIVE_REGION_DETECTION_INFO_H`
  * :c:macro:`V4L2_CID_EXT_GPSCALER_ACTIVE_REGION_DETECTION_INFO_V`
