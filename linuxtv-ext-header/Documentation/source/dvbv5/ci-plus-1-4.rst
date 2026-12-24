CI Plus 1.4
===========

History
--------

.. _seong.lee: seong.lee@lge.com

======= ========== ============ =======
Version Date       Changed by   Comment
======= ========== ============ =======
1.0.1   2019-02-27 `seong.lee`_ Fix error about read/write
0.0.0   ...        ...          ...
======= ========== ============ =======

.. note::

  Version number is managed as follows:

  * First digit: It means the current Platform version. In the case of carry
    over as in webOS4.0 and webOS4.5, it is unified to 4. SEETV is undecided.
  * Second digit: I / G update year (I / G update year, not the development
    model release year)
  * Third digit: Modify if API addition, interface change, or document content
    modification. (Even if the same person revises the same date several times,
    the version will be updated only by 1.)

Overview
--------

In CI_PLUS 1.4, the HOST has to support Multi-Stream & IPD Services.

To Support Multi-Stream, we have to understand below diagram.

.. image:: ci-plus-1-4.png
  :width: 100%
  :alt: CI Plus extended architecture for multi-stream reception

Based in Figure1, we descript HAL functions for multi-stream from 3.45.

.. note::

  Change to cip 0 , cip1 , cip2 → ca1, ca2, ca3, ``/dev/dvb/adapter0/ca1~ca3``

Data Types
----------

The Digital TV CA device controls the conditional access hardware. It can be
accessed through ``/dev/dvb/adapter?/ca?``.
Data types and and ioctl definitions can be accessed by including
``linux/dvb/ca.h`` in your application.

* `Standard Demux Data Types <https://linuxtv.org/downloads/v4l-dvb-apis-new/uapi/dvb/dmx_types.html>`_ -
  It is standard data type item that needs to be supported for SEETV development.

  * N/A

Function Calls
--------------

* `Standard Demux Function Calls <https://linuxtv.org/downloads/v4l-dvb-apis-new/uapi/dvb/dmx_fcalls.html>`_ -
  It is standard function call that needs to be supported for SEETV development.
  Need document renewal by additionally checking data pattern that ca be read and written.

  * HAL_CI_PLUS14_PushUploadBuf => write()
  * HAL_CI_PLUS14_ReturnDownloadBuf => read()

* Extended IOCTL

  * :c:macro:`CA_EXT_S_CTL`
  * :c:macro:`CA_EXT_G_CTL`

* Extended Demux Function Calls - Below is Extended command id that needs to be
  supported for SEETV development. It is value that corresponds to id variable
  of dmx_ext_control.

  * :c:macro:`CA_EXT_CID_PLUS14_INPUTSOURCE`
  * :c:macro:`CA_EXT_CID_PLUS14_NUM_OF_PID_FILTER_PER_CH`
  * :c:macro:`CA_EXT_CID_PLUS14_ADD_PID_FILTER`
  * :c:macro:`CA_EXT_CID_PLUS14_REMOVE_PID_FILTER`
  * :c:macro:`CA_EXT_CID_PLUS14_START_SENDING_DATA`
  * :c:macro:`CA_EXT_CID_PLUS14_STOP_SENDING_DATA`
  * :c:macro:`CA_EXT_CID_PLUS14_DOWNLOAD_MODE`
  * :c:macro:`CA_EXT_CID_PLUS14_START_RECEIVING_DATA`
  * :c:macro:`CA_EXT_CID_PLUS14_STOP_RECEIVING_DATA`
  * :c:macro:`CA_EXT_CID_CTS_IO_BYPASS_MODE`

Reference
---------

* https://linuxtv.org/downloads/v4l-dvb-apis-new/uapi/dvb/ca.html
* `5.7 CI <http://collab.lge.com/main/display/NCDRNTF/5.7+CI>`_
* https://git.kernel.org/pub/scm/linux/kernel/git/sashal/linux-4.1.git/plain/drivers/media/dvb-core/dvb_ca_en50221.c
* `01. [SEETV][Design] CI public interface review <http://collab.lge.com/main/pages/viewpage.action?pageId=864871845>`_