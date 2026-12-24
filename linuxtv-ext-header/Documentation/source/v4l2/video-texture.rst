Video Texture
=============

History
-------

.. _seonghoon1128.do: seonghoon1128.do@lge.com

======= ========== ================= =======
Version Date       Changed by        Comment
======= ========== ================= =======
1.9     2019-06-19 seonghoon1128.do_ VIDIOC_DQBUF, Open
0.0.0   ...        ...               ...
======= ========== ================= =======

Overview
--------

System context
^^^^^^^^^^^^^^

In a multiprocessing environment, the VT driver can receive requests to perform
capture operations from multiple clients. The VT V4L2 video device driver can be
opened from multiple clients. However, the VT Driver is managed as a single
resource so that capture does not work simultaneously in the User Layer. For
example, if Client A and Client B try to capture at the same time, the VT Driver
is occupied only by one Client in User Layer.

.. image:: video-texture-system-context.png
  :width: 100%
  :alt: System Context Diagram

Hardware Block
^^^^^^^^^^^^^^

VT (Video Texture) captures the video frame received from the video front end
and transmits it to the client.

.. image:: video-texture-hardware-block.png
  :width: 100%
  :alt: Hardware Block Diagram

User Client Sequence
^^^^^^^^^^^^^^^^^^^^

The following shows the entire flow for Capture using VT Driver in User Client. V4L2_CID_EXT_CAPTURE_VIDEO_WIN_INFO and V4L2_CID_EXT_CAPTURE_PLANE_INFO are excluded from below because VT Video Device is open and can be used at any time in the User Client without any command or dependency.

.. image:: video-texture-user-client-seq.png
  :width: 100%
  :alt: ACAS related module Interface and data flows

VT video device information
^^^^^^^^^^^^^^^^^^^^^^^^^^^

The following shows the minor number and extension control IDs of the VT Video device.

.. code-block:: cpp
  :linenos:

  // The number of capture video device is 60.
  #define V4L2_EXT_DEV_NO_CAPTURE     60
  #define V4L2_EXT_DEV_PATH_CAPTURE   "/dev/video60"

  /* User-class control Bases */
  #define V4L2_CID_USER_EXT_CAPTURE_BASE (V4L2_CID_USER_BASE + 0x2100)

  /* Capture class control IDs */
  #define V4L2_CID_EXT_CAPTURE_CAPABILITY_INFO       (V4L2_CID_USER_EXT_CAPTURE_BASE + 0)
  #define V4L2_CID_EXT_CAPTURE_PLANE_INFO            (V4L2_CID_USER_EXT_CAPTURE_BASE + 1)
  #define V4L2_CID_EXT_CAPTURE_VIDEO_WIN_INFO        (V4L2_CID_USER_EXT_CAPTURE_BASE + 2)
  #define V4L2_CID_EXT_CAPTURE_PLANE_PROP            (V4L2_CID_USER_EXT_CAPTURE_BASE + 3)
  #define V4L2_CID_EXT_CAPTURE_FREEZE_MODE           (V4L2_CID_USER_EXT_CAPTURE_BASE + 4)
  #define V4L2_CID_EXT_CAPTURE_DONE_USER_PROCESSING  (V4L2_CID_USER_EXT_CAPTURE_BASE + 5)
  #define V4L2_CID_EXT_CAPTURE_PHYSICAL_MEMORY_INFO  (V4L2_CID_USER_EXT_CAPTURE_BASE + 6)
  #define V4L2_CID_EXT_CAPTURE_OUTPUT_FRAMERATE      (V4L2_CID_USER_EXT_CAPTURE_BASE + 7)
  #define V4L2_CID_EXT_CAPTURE_DIVIDE_FRAMERATE      (V4L2_CID_USER_EXT_CAPTURE_BASE + 8)

  /* Capture class subscription IDs */
  #define V4L2_CID_EXT_CAPTURE_SUBSCRIBE_FRAME_READY (V4L2_CID_USER_EXT_CAPTURE_BASE + 30)

  /* Capture class subscription types */
  #define V4L2_EVENT_PRIVATE_EXT_CAPTURE_BASE  (V4L2_EVENT_PRIVATE_START + 0x2100)
  #define V4L2_EVENT_PRIVATE_EXT_CAPTURE_EVENT (V4L2_EVENT_PRIVATE_EXT_CAPTURE_BASE + 1)

Data Types
----------

* :c:type:`v4l-dvb-apis:v4l2_control`

  * :c:func:`v4l-dvb-apis:VIDIOC_S_CTRL`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_CTRL`

* :c:type:`v4l-dvb-apis:v4l2_ext_controls`

  * :c:func:`v4l-dvb-apis:VIDIOC_S_EXT_CTRLS`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_EXT_CTRLS`

* :c:type:`v4l-dvb-apis:v4l2_requestbuffers`

  * :c:func:`v4l-dvb-apis:VIDIOC_REQBUFS`

* :c:type:`v4l-dvb-apis:v4l2_capability`

  * :c:func:`v4l-dvb-apis:VIDIOC_QUERYCAP`

* :c:type:`v4l-dvb-apis:v4l2_buffer`

  * :c:func:`v4l-dvb-apis:VIDIOC_QUERYBUF`
  * :c:func:`v4l-dvb-apis:VIDIOC_QBUF`
  * :c:func:`v4l-dvb-apis:VIDIOC_DQBUF`

* :c:type:`v4l-dvb-apis:v4l2_plane`

  * :c:func:`v4l-dvb-apis:VIDIOC_QUERYBUF`
  * :c:func:`v4l-dvb-apis:VIDIOC_QBUF`
  * :c:func:`v4l-dvb-apis:VIDIOC_DQBUF`

* :c:type:`v4l-dvb-apis:v4l2_buf_type`

  * :c:func:`v4l-dvb-apis:VIDIOC_STREAMON`
  * :c:func:`v4l-dvb-apis:VIDIOC_STREAMOFF`

* :c:type:`v4l-dvb-apis:v4l2_format`

  * :c:func:`v4l-dvb-apis:VIDIOC_S_FMT`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_FMT`

Function Calls
--------------

* Standard Control Information For Implementation

  * :c:func:`v4l-dvb-apis:VIDIOC_QUERYCAP`

    * Need to support the following Capabilities Type for LG requirement.

      __u8 driver[16];
        ex) m16p3, o20, k6lp, k6hp, lm14a,lm14a_lite - Among the same chip
        series, there are some chips that need to be separated for operation
        such as the low or high groups. If separation is required, you must set
        it to a distinguishable name.

      __u8 card[32];
        ex) /dev/video60 is "vt"

      __u32 capabilities;
        ex) V4L2_CAP_VIDEO_CAPTURE_MPLANE, V4L2_CAP_STREAMING

      .. code-block:: cpp

        struct v4l2_capability
        {
            __u8    driver[16];    /* SoC chip Name */
            __u8    card[32];      /* driver name */
            __u8    bus_info[32];  /* NA */
            __u32   version;       /* should use KERNEL_VERSION() */
            __u32   capabilities;  /* Device capabilities */
            __u32   reserved[4];
        };

  * :c:func:`v4l-dvb-apis:VIDIOC_REQBUFS`

    Allocate and initialize buffers in the following scenarios:

      a. Buffer allocation

        - When the count value of the v4l2_buffer structure is greater than 0.

      b. Buffer initialization (resource cleanup)

        - Release buffers by setting the count value of VIDIOC_REQBUFS to 0
          after VIDIOC_STREAMOFF and after munmap in user client for buffer
          initialization.

      .. image:: /v4l2/video-texture-VIDIOC_REQBUFS.png


  * :c:func:`v4l-dvb-apis:VIDIOC_QUERYBUF`

    One buffer has two structs v4l2_plane. One Plane has Y information, and the
    other one has UV information. Each Plane MUST return mem_offset and length
    information in struct v4l2_buffer for mmap, when calling VIDIOC_QUERYBUF by
    user. The driver should return the length of memory allocated from the
    kernel. The below is an example.

      Condition-1. User client set width to 1280 and height to 720,

      Condition-2. If the stride value is 1920 when user client reads the value
      of stride from driver.

          - If pixel format is YUV420, user calls mmap(size: stride*height
            (1920*720)) for Y and mmap(size:stride*height/2 ((1920*720)/2))
            for UV.

          - If pixel format is YUV422, user calls mmap(size: stride*height
            (1920*720)) for Y and mmap(size:stride*height(1920*720)) for UV.

          - Maybe kernel memory size is also same with the above example.

  * :c:func:`v4l-dvb-apis:VIDIOC_DQBUF`

    * User is waiting the response from kernel driver after calling
      VIDIOC_DQBUF.
    * When video frame capture is completed in buffer 'X', driver just returns
      buffer index 'X' in index field in struct v4l2_buffer.
    * When the user client calls open(), at this time, SoC driver should return
      the EACCES(permission denied) to user client, if the SoC driver uses the
      SVP(secure video path) for security. Also buffer index should be 0xFF.

      .. image:: /v4l2/video-texture-VIDIOC_DQBUF.png

  * :c:func:`v4l-dvb-apis:VIDIOC_S_FMT`

    The user can set the property of capture as follows through the corresponding command.

      a. Capture image width
      b. Capture image height

    User uses the standard structure, Struct v4l2_format, in the following way.
    The driver should look at the type of format to determine what information
    to read.

    .. code-block:: cpp

      // We use that format.type is V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE,
      // user set data in format.fmt.pix_mp.
      struct v4l2_format format;
      memset(&format, 0, sizeof(struct v4l2_format));

      format.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
      format.fmt.pix_mp.width = 640;
      format.fmt.pix_mp.height = 480;

      ret = ioctl(fd, VIDIOC_S_FMT, &format);

  * :c:func:`v4l-dvb-apis:VIDIOC_G_FMT`

    Driver just returns current information for width, height and flags.

  * :c:func:`v4l-dvb-apis:VIDIOC_STREAMON`
  * :c:func:`v4l-dvb-apis:VIDIOC_STREAMOFF`
  * :c:func:`v4l-dvb-apis:VIDIOC_QBUF`
  * :c:func:`v4l-dvb-apis:v4l2-open`

    * When the user client calls open(), at this time, SoC driver should return
      the EACCES(permission denied) to user client, if the SoC driver uses the
      SVP(secure video path) for security.

  * :c:func:`v4l-dvb-apis:v4l2-close`
  * :c:func:`v4l-dvb-apis:v4l2-mmap`

* Extended Control Information For Implementation

  * :c:macro:`V4L2_CID_EXT_CAPTURE_CAPABILITY_INFO`
  * :c:macro:`V4L2_CID_EXT_CAPTURE_PLANE_INFO`
  * :c:macro:`V4L2_CID_EXT_CAPTURE_VIDEO_WIN_INFO`
  * :c:macro:`V4L2_CID_EXT_CAPTURE_FREEZE_MODE`
  * :c:macro:`V4L2_CID_EXT_CAPTURE_DONE_USER_PROCESSING`
  * :c:macro:`V4L2_CID_EXT_CAPTURE_PHYSICAL_MEMORY_INFO`
  * :c:macro:`V4L2_CID_EXT_CAPTURE_PLANE_PROP`
  * :c:macro:`V4L2_CID_EXT_CAPTURE_OUTPUT_FRAMERATE`
  * :c:macro:`V4L2_CID_EXT_CAPTURE_DIVIDE_FRAMERATE`
