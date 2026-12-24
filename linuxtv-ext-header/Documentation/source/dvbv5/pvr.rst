PVR
===

.. seealso::

  :doc:`/status-files/pvr-status`

History
-------

.. _hwachin.lee: hwachin.lee@lge.com

======= ========== ============== =======
Version Date       Changed by     Comment
======= ========== ============== =======
1.2.8   2018-09-27 `hwachin.lee`_ | Fix numbering error.
                                  | Remove mislocating for error cod description of PVR_EXT_CID_RESET.
                                  | Change description of write function.
                                  | Fix wrong description O_NONBLOCK.
1.0.0   ...        `hwachin.lee`_ Initial update
======= ========== ============== =======

Overview
--------

About This Document
^^^^^^^^^^^^^^^^^^^

* This document describes PVR Linux standard device driver interface which is
  based on Linux DVB.
* This document does not include encryption functions because CRYPTO driver
  includes it.
* This document does not include PVR domain background.

Overview
^^^^^^^^

A brief digram of PVR driver interface for SEETV is like below:

.. image:: pvr-overview.png
  :alt: Basic concept for SEETV PVR Driver

Describes brief role for each interface:

========== =====
Interface  Description
========== =====
Open/Close | Open / Close interface is a part of open/close for download/upload device.
           | Open includes device initialize,open,connect and start functions.
           | Close includes device stop,disconnect,close and finalize functions.
Read       | Read interface is a part of DVR recording.
           | Passing parameter is address for TS stream and max number of bytes.
========== =====

Data Types
----------

* :type:`pvr_ext_control`
* :c:macro:`PVR_EXT_CID_SETRATE`
* :c:macro:`PVR_EXT_CID_RESET`
* :c:macro:`PVR_EXT_S_CTL`
* :c:macro:`PVR_EXT_G_CTL`

Function Calls
--------------

Open
  *TODO*

Close
  *TODO*

Read
  *TODO*

Write
  *TODO*

IOCTL :c:macro:`PVR_EXT_CID_RESET`
  *TODO*

IOCTL :c:macro:`PVR_EXT_CID_SETRATE`
  *TODO*

Crypto Family functions
  *TODO*

Example
-------

.. code-block:: cpp
  :linenos:

  function readThread()
  {
      set recording pid;
      int fd = open("/dev/adaptor0/dvr0" , O_RDONLY);


      while(!stopFlag)
      {
          size_t sz_read = read(fd , buf , 384K);
          take read data to other space
          sleep(100ms);
      }
      close(fd);
  }

.. code-block:: cpp
  :linenos:

  function writeFunc(bufferPtr , size)
  {
      int fd = open("/dev/adaptor0/dvr0" , O_WRONLY);
      size_t result = write(fd, bufferPtr , size);


      struct pvr_ext_control param;

      param.id = PVR_EXT_CID_RESET;
      param.size = 0;
      param.value64 = 0;
      int ret = ioctl(fd , PVR_EXT_S_CTL , &param); // reset upload



      param.id = PVR_EXT_CID_SETRATE;
      param.value64 = 50;
      int ret = ioctl(fd , PVR_EXT_S_CTL , &param); // to slow play

      param.value64 = 100;
      int ret = ioctl(fd , PVR_EXT_S_CTL , &param); // to normal play
      close(fd);
  }