FrameBuffer
===========

History
-------

======= ========== ========== ================================== =======
Version Date       Changed by Changed Section                    Comment
======= ========== ========== ================================== =======
1.0.0   2019/07/19 jh0506.lee First Edition
1.1.0   2019/12/02 jihee.moon Add a new function
======= ========== ========== ================================== =======

Overview
--------

This driver is webOS platform extension for standard fbdev and provides to control additional
attributes of graphic display. They is indicated from standard fbdev configuration and the driver
never process reasonable parameters. Also, they are effected only on graphic display
before video muxing.

Requirement
-----------

* Transfer display position
* Control display visibility
* Transfer display Region


Function Implementation
-----------------------

.. code-block:: cpp
  :linenos:

  /* ioctls
    0x46 is 'F'                                                          */
  #define FBEXTIO_PUT_DISPLAYPOSITION 0x46e01
  #define FBEXTIO_PUT_DISPLAYVISIBLE 0x46e02
  #define FBEXTIO_PUT_DISPLAYREGION 0x46e03


  struct fb_ext_displayposition {
      __u32 x;
      __u32 y;
  };

  struct fb_ext_displayvisible {
      __u8 visible;
  };

  struct fb_ext_displayregion {
    __u32 x;
    __u32 y;
    __u32 width;
    __u32 height;
  };

Transfer Display Position
"""""""""""""""""""""""""

This function put display position of opened fb device.

Commands & Parameters
"""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  //************ ioctl command ************//
  FBEXTIO_PUT_DISPLAYPOSITION // Put display position

  //*************** parameter *************//
  position          [IN]      fb_ext_displayposition

Return Value
""""""""""""

* On success 0 is returned.
* On error -1 and the errno variable is set appropriately.
  The generic error codes are described at the `Generic Error Codes`_ chapter.

Example
"""""""

.. code-block:: cpp
  :linenos:

  int fd = open("/dev/fb1");
  struct fb_ext_displayposition position = {100, 100};
  ioctl(fd, FBEXTIO_PUT_DISPLAYPOSITION, &position); // implement

Control display visibility
""""""""""""""""""""""""""

This function put display visible of opened fb device.

Commands & Parameters
"""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  //************ ioctl command ************//
  FBEXTIO_PUT_DISPLAYVISIBLE // Put display visible

  //*************** parameter *************//
  visible          [IN]      fb_ext_displayvisible

Return Value
""""""""""""

* On success 0 is returned.
* On error -1 and the errno variable is set appropriately.
  The generic error codes are described at the `Generic Error Codes`_ chapter.

Example
"""""""

.. code-block:: cpp
  :linenos:

  int fd = open("/dev/fb1");
  struct fb_ext_displayvisible visible = {.visible = 1};
  ioctl(fd, FBEXTIO_PUT_DISPLAYVISIBLE, &visible); // implement

Transfer Display Region
"""""""""""""""""""""""""

This function put display region of opened fb device.

Commands & Parameters
"""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  //************ ioctl command ************//
  FBEXTIO_PUT_DISPLAYREGION // Put display region

  //*************** parameter *************//
  region          [IN]      fb_ext_displayregion

Return Value
""""""""""""

* On success 0 is returned.
* On error -1 and the errno variable is set appropriately.
  The generic error codes are described at the `Generic Error Codes`_ chapter.

Example
"""""""

.. code-block:: cpp
  :linenos:

  int fd = open("/dev/fb1");
  struct fb_ext_displayregion region = {0, 0, 1024, 960};
  ioctl(fd, FBEXTIO_PUT_DISPLAYREGION, &region); // implement

.. _Generic Error Codes: https://linuxtv.org/downloads/v4l-dvb-apis-new/uapi/gen-errors.html#id1
