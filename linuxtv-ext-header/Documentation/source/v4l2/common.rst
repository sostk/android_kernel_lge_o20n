Common
======

.. _v4l2-open:

V4L2 open()
-----------

.. seealso::

  :ref:`v4l-dvb-apis:func-open`

This function makes V4L2 H/W resource enabled for each Video Device(v4l2).
Other functions of V4L2 device operate normally only when the device is enabled
by this function.
Some V4L2 device driver can be opened to the user client several times. That is,
it can operate in a multiple open state. The V4L2 Device control should be
possible with all file descriptions.

V4L2 devices can be opened more than once. When this is supported by the driver,
users can for example start a “panel” application to change controls like brightness
or audio volume, while another application captures video and audio. In other words,
panel applications are comparable to an ALSA audio mixer application. Just opening
a V4L2 device should not change the state of the device.
Once an application has allocated the memory buffers needed for streaming data
(by calling the ioctl VIDIOC_REQBUFS or ioctl VIDIOC_CREATE_BUFS ioctls,
or implicitly by calling the read() or write() functions) that application (filehandle)
becomes the owner of the device.
It is no longer allowed to make changes that would affect the buffer sizes
(e.g. by calling the VIDIOC_S_FMT ioctl) and other applications are no longer
allowed to allocate buffers or start or stop streaming. The EBUSY error code will
be returned instead.
Merely opening a V4L2 device does not grant exclusive access. Initiating data
exchange however assigns the right to read or write the requested type of data,
and to change related properties, to this file descriptor. Applications can request
additional access privileges using the priority mechanism described in Application Priority.

V4L2 drivers should not support multiple applications reading or writing
the same data stream on a device by copying buffers, time multiplexing or similar means.
This is better handled by a proxy application in user space. When the driver
supports stream sharing anyway it must be implemented transparently.
The V4L2 API does not specify how conflicts are solved.

Commands & Parameters
  .. code-block:: cpp

    int open( const char *device_name, int flags )

Return Value
  On success 0 is returned.

  On error -1 and the errno variable is set appropriately. The generic error
  codes are described at the :ref:`gen_errors` chapter.

Example
  .. code-block:: cpp

    // linuxtv-ext-header
    /* Common */
    #define V4L2_EXT_DEV_NO_ATV      2
    #define V4L2_EXT_DEV_NO_AV      10
    #define V4L2_EXT_DEV_NO_ADC     11
    #define V4L2_EXT_DEV_NO_HDMI    12
    #define V4L2_EXT_DEV_NO_VDEC    20
    #define V4L2_EXT_DEV_NO_VDO0    28
    #define V4L2_EXT_DEV_NO_VDO1    29
    #define V4L2_EXT_DEV_NO_SCALER0 30
    #define V4L2_EXT_DEV_NO_SCALER1 31
    #define V4L2_EXT_DEV_NO_SCALER2 32
    #define V4L2_EXT_DEV_NO_SCALER3 33
    #define V4L2_EXT_DEV_NO_BACKEND 40
    #define V4L2_EXT_DEV_NO_PQ      50
    #define V4L2_EXT_DEV_NO_CAPTURE 60

    /* VBI */
    #define V4L2_EXT_DEV_NO_VBI     1

    #define V4L2_EXT_DEV_PATH_ATV      "/dev/video2"
    #define V4L2_EXT_DEV_PATH_AV       "/dev/video10"
    #define V4L2_EXT_DEV_PATH_ADC      "/dev/video11"
    #define V4L2_EXT_DEV_PATH_HDMI     "/dev/video12"
    #define V4L2_EXT_DEV_PATH_VDEC     "/dev/video20"
    #define V4L2_EXT_DEV_PATH_VDO0     "/dev/video28"
    #define V4L2_EXT_DEV_PATH_VDO1     "/dev/video29"
    #define V4L2_EXT_DEV_PATH_SCALER0  "/dev/video30"
    #define V4L2_EXT_DEV_PATH_SCALER1  "/dev/video31"
    #define V4L2_EXT_DEV_PATH_SCALER2  "/dev/video32"
    #define V4L2_EXT_DEV_PATH_SCALER3  "/dev/video33"
    #define V4L2_EXT_DEV_PATH_BACKEND  "/dev/video40"
    #define V4L2_EXT_DEV_PATH_PQ       "/dev/video50"
    #define V4L2_EXT_DEV_PATH_CAPTURE  "/dev/video60"
    #define V4L2_EXT_DEV_PATH_VBI     "/dev/vbi1"




    // User Code
    int fd;
    if (wId == VIDEO_WID_0)
        fd = open(V4L2_EXT_DEV_PATH_SCALER0, O_RDWR);
    else if (wId == VIDEO_WID_1)
        fd = open(V4L2_EXT_DEV_PATH_SCALER1, O_RDWR);

.. _v4l2-close:

V4L2 close()
------------

.. seealso::

  :ref:`v4l-dvb-apis:func-close`

Close the video device driver. Even if all file descriptions are closed, the
existing state must be maintained.

The video device driver can be opened to the user client several times. That is,
it can operate in a multiple open state.


Commands & Parameters
  .. code-block:: cpp

    int close(int fd)

Return Value
  On success 0 is returned.

  On error -1 and the errno variable is set appropriately. The generic error
  codes are described at the :ref:`gen_errors` chapter.

Example
  .. code-block:: cpp

    int ret;

    ret = close(fd);
