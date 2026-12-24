Delivery
========

History
-------

.. _kyoungwon.seo: kyoungwon.seo@lge.com

======= ========== ================ ===============
Version Date       Changed by       Comment
======= ========== ================ ===============
1.20.0  2020-03-27 `kyoungwon.seo`_ Initial release
0.0.0   ...        ...              ...
======= ========== ================ ===============

.. note::

 Version number is managed as follows:

* First digit: It refers to the current Platform version. In case of carry over
  like webOS4.0 and webOS4.5, it is unifed to 4.
  SEETV will be designated as 1 from the 2019 guide (2014.12.04)
* Second digit: I / G update year (I / G update year instead of development
  model release year)
* Third digit: Modify in case of API addition, interface change, or document
  content modification. (Even if the same person revises on the same date
  several times, the version will be updated only by 1.)

Overview
--------

The Delivery module is a module that performs data delivery to support ATSC3.0
/ JP4K. In addition, it supports clock management & service.

#. ATSC3.0 Baseband Frame data delivery
#. Japan 4K TLV packet Delivery
#. Clock management & service

Data Types
----------


* Extended Demux Data Types

  * :cpp:any:`delivery_ext_mode`
  * :cpp:any:`delivery_ext_src_type`
  * :cpp:any:`delivery_ext_port_type`
  * :cpp:any:`delivery_ext_event`
  * :cpp:any:`delivery_ext_control`
  * :cpp:any:`delivery_ext_source`
  * :cpp:any:`delivery_ext_system_time_info`
  * :cpp:any:`delivery_ext_time`

Function Calls
--------------
* :ref:`v4l-dvb-apis:dmx_fcalls`

  * :ref:`v4l-dvb-apis:dmx_fopen`

    Delivery channel should be possible to open multiple times for using file
    descriptor as multi-instance.

      Seealso
       - :c:macro:`DVBV5_EXT_DEV_PATH_DELIVERY_CH_A`
       - :c:macro:`DVBV5_EXT_DEV_PATH_DELIVERY_CH_B`
       - :c:macro:`DVBV5_EXT_DEV_PATH_DELIVERY_CH_C`

  * :ref:`v4l-dvb-apis:dmx_fclose`
  * `Linux epoll_create1() <http://man7.org/linux/man-pages/man2/epoll_create.2.html>`_
  * `Linux epoll_ctl() <http://man7.org/linux/man-pages/man2/epoll_ctl.2.html>`_
  * `Linux epoll_wait() <http://man7.org/linux/man-pages/man2/epoll_wait.2.html>`_
  * :ref:`v4l-dvb-apis:dmx_fread`

    In ATSC 3.0 mode, data should be transmitted in baseband frame units.
    In Japan 4K mode, data should be transmitted in TLV packet units.

    * ATSC 3.0 Baseband Frame

      .. code-block::text

        |  PLP  ID | Countinuity Count | Data Length |       Data         |
        |  (8 bit) |      (8 bit)      |   (16 bit)  | (Data Length byte) |

    * Japen 4K TLV packet (Descripbed in ARIB 6-STD-B32v3 spec)

      .. code-block::text

        |  '01'   | '111111' | Packet type | Data Length |       Data         |
        | (2 bit) |  (6 bit) |   (8 bit)   |   (16 bit)  | (Data Length byte) |

* Extended IOCTL

  * :c:macro:`DELIVERY_EXT_S_CTRL`
  * :c:macro:`DELIVERY_EXT_G_CTRL`

* Extended Demux Function Calls

  * :c:macro:`DELIVERY_EXT_CID_MODE`
  * :c:macro:`DELIVERY_EXT_CID_INPUT_SOURCE`
  * :c:macro:`DELIVERY_EXT_CID_SYSTEM_TIME_INFO`
  * :c:macro:`DELIVERY_EXT_CID_CURRENT_TIME`
  * :c:macro:`DELIVERY_EXT_CID_CLOCK_RECOVERY_ONOFF`
  * :c:macro:`DELIVERY_EXT_CID_DEMOD_VERSION`
  * :c:macro:`DELIVERY_EXT_CID_START`
  * :c:macro:`DELIVERY_EXT_CID_STOP`

Reference
---------

* http://collab.lge.com/main/display/NCDRNTF/5.9+DELIVERY
* https://linuxtv.org/downloads/v4l-dvb-apis-new/uapi/dvb/demux.html


