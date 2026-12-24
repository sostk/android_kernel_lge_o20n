CA
==

History
--------

.. _seong.lee: seong.lee@lge.com
.. _submissions/34: http://wall.lge.com:8110/gitweb?p=bsp/ref/linuxtv-ext-header.git;a=tag;h=refs/tags/submissions/34

======= ========== ============ =======
Version Date       Changed by   Comment
======= ========== ============ =======
1.02    2019-05-15 `seong.lee`_ | CA_EXT_CID_GET_NEGO_BUFF Read & Write.
                                | Kernel cannot handle data merging due to
                                | limitation of Embedded System(`submissions/34`_)
1.03    2020-04-01 yongsu.yoo   | Explainations for General Descriptions,
                                | CA_RESET(), CA_GET_SLOT_INFO(),
                                | dvb_ca_en50221_io_read() and
                                | dvb_ca_en50221_write() are updated
0.0.0   ...        ...          ...
======= ========== ============ =======

.. note::

  Organize Version number is managed as follows:

  * First digit: SEETV 2019 Development Guide is Version 1
  * Second digit: TBD
  * Third digit: Modify in case of API addition, interface change, or document
    content modification. (Even if the same person revises the same date several
    times, the version will be updated only by 1.)

Overview
--------

.. image:: ca-overview.png
  :width: 100%
  :alt: Example of single module in connection with host

The CI(Common Interface) provides a standard interface between CA module and TV host.
Through this interface, broadcast suppliers can select any type of CA(Conditional Access)
solutions of various CA solution suppliers.

This enables TVs which meet the CI spec can display any type of CA-based broadcasting contents by
just changing CAM(CA Module). This is accomplished by standardizing the interface
between TV host and CA module. Above figure shows the role of CI between TV host and CA module.

The broadcast signal source flows and is descrambled by the following sequence:

#. Host(Tuner -> Demodulator)
#. Module(Descrambler)
#. Host(Demultiplexer - > MPEG Decoder)

Transport Stream Interface
^^^^^^^^^^^^^^^^^^^^^^^^^^

The above picture shows the flow of transport stream.
The transport stream received from the demodulator is descrambled through the
CI(Common Interface).
Then, it is demuxed and sent to the screen and speaker.

Data filtering, Control Word
^^^^^^^^^^^^^^^^^^^^^^^^^^^^

By using data filters, ECMs and EMMs are extracted.
Then, CW(Control word) is extracted and descrambled.

Command Interface
^^^^^^^^^^^^^^^^^

It shows the flow of command between Receiver and CA system.

Data Types
----------

The Digital TV CA device controls the conditional access hardware.
It can be accessed through ``/dev/dvb/adapter0/ca?``.
Data types and and ioctl definitions can be accessed by including
``linux/dvb/ca.h`` in your application.

* `Standard CA Data Types <https://linuxtv.org/downloads/v4l-dvb-apis-new/uapi/dvb/dmx_types.html>`_

  * :c:type:`v4l-dvb-apis:ca_slot_info`

* Extended CA Data Types

  * :cpp:class:`ca_ext_control`
  * :cpp:enum:`ca_src_type`
  * :cpp:enum:`ca_ext_ciplus_datarate`
  * :cpp:enum:`ca_ext_error_mode`
  * :cpp:enum:`ca_ext_pcmcia_speed`
  * :cpp:class:`ca_ext_source`

Function Calls
--------------

* `Standard CA Function Calls <https://linuxtv.org/downloads/v4l-dvb-apis-new/uapi/dvb/dmx_fcalls.html>`_ -
  Below is the standard function call that should be modified for SEE TV project.

  * :c:func:`v4l-dvb-apis:CA_RESET`

    If CA_RESET is called, CAM HW becomes reset and the kernel's CAM controlling SW,
    the dvb_ca_en50221_thread also resets its internal state to DVB_CA_SLOTSTATE_NONE
    and the CAM Initializing process restarts. This function is called when CI-mw wants
    to erase previous problematic or undefined conditions of CAM.

    During the dvb_ca_en50221_thread is resetting the CAM (The dvb_ca_en50221_thread
    stays in the state of DVB_CA_SLOT_STATE_UNINITIALISED or DVB_CA_SLOTSTATE_WAITREADY
    during the resetting operation), if the CA_RESET ioctl is called, the CA_RESET ioctl
    must be rejected so that the dvb_ca_en50221_thread's original resetting operation is
    not restarted by the CA_RESET ioctl, the dvb_ca_en50221_thread's original resetting
    operation will keep going. In this moment, the rejected CA_RESET ioctl must
    return -1 and its errno must be EBUSY. You can see this case when you insert
    CAM on TV. When CAM is inserted on TV, the kernel recognizes that CAM is connected
    and the kernel resets the CAM and then the CI-mw also recognizes that CAM is
    connected and the CI-mw also trys to reset the CAM. This two events occur nearly
    at the same time whereas each CAM reset takes 2~3 seconds. This means that the two
    CAM resets are overlapped each other. This principle guarantees that the reset of 
    the kernel has higher priority than that of applications and unnecessarily 
    duplicate reset operations will not occur.

    In the state that CICAM is inserted on TV, if the CA_RESET-ioctl is called,
    the CA_GET_SLOT_INFO's returning flag's bit[0] must keep to the previous value.
    The original dvb_ca_en50221.c makes the flag be 0 in this case. This must be
    modified.

  * :c:func:`v4l-dvb-apis:CA_GET_SLOT_INFO`

    Type :c:type:`v4l-dvb-apis:ca_slot_info` should be CA_CI_PHYS.
    also during cam initialization, driver should get a buffer size of CA Card.

    If the dvb_ca_en50221_thread detects some problematic conditions, the thread’s
    states becomes DVB_CA_SLOTSTATE_INVALID. When the state of the dvb_ca_en50221_thread
    becomes DVB_CA_SLOTSTATE_INVALID, the CA_GET_SLOT_INFO must return
    CA_EXT_CI_MODULE_INVALID. This is because if CI-mw detects the 
    CA_EXT_CI_MODULE_INVALID from CA_GET_SLOT_INFO, CI-mw will call CA_RESET ioctl
    for recovering the problematic conditions. The CI-mw's maximum number of
    resetting trial is 3.

  * ``dvb_ca_en50221_io_read``

    The dvb_ca_en50221.c originally supports the link layer read operation. But the
    physical layer read interface also should be supported. The physical layer read
    interface means that the read ioctl returns the raw read data from CAM and the
    merging operation of the read data, which was once realized in kernel layer, 
    will be realized in application layer.

  * ``dvb_ca_en50221_io_write``

    The dvb_ca_en50221.c originally supports the link layer write operation. But the
    physical layer write interface also should be supported. The physical layer write
    interface means that the write ioctl writes the segmented data on CAM and the
    segmenting operation of the original large size data, which was once realized in
    kernel layer, will be realized in application layer.

  * ``dvb_ca_en50221_thread``

    The Negotiatiing operation for the buffer size is realized in the
    dvb_ca_en50221_thread. After negotiating the buffer size,
    the dvb_ca_en50221_thread writes the negotiated buffer size to CICAM. But there
    exists a bug in the dvb_ca_en50221_write_data that in using the write_cam_control,
    the flags "SW | IRQEN | CMDREG_HC" should be used, but only the flags
    "IRQEN | CMDREG_HC" are used. This bug must be fixed.
 
    There is no need to store data in the rx buffer.

  * ``dvb_ca_en50221_io_poll``

    Only data available is checked, not data termination of the rx buffer.

* Extended IOCTL

  * :c:macro:`CA_EXT_S_CTL`
  * :c:macro:`CA_EXT_G_CTL`

* Extended CA Function Calls

  * :c:macro:`CA_EXT_CID_INPUTSOURCE`
  * :c:macro:`CA_EXT_CID_DA_STATUS`
  * :c:macro:`CA_EXT_CID_ERROR_MODE`
  * :c:macro:`CA_EXT_CID_PLUS_CAPA`
  * :c:macro:`CA_EXT_CID_DATA_RATE`
  * :c:macro:`CA_EXT_CID_PCMCIA_SPEED`
  * :c:macro:`CA_EXT_CID_PLUS_VERSION`
  * :c:macro:`CA_EXT_CID_PLUS_IIR_STATUS`
  * :c:macro:`CA_EXT_CID_SET_RS_BIT`
  * :c:macro:`CA_EXT_CID_GET_NEGO_BUFF`

Reference
---------

* https://linuxtv.org/downloads/v4l-dvb-apis-new/uapi/dvb/ca.html
* `5.7 CI <http://collab.lge.com/main/display/NCDRNTF/5.7+CI>`_
* https://git.kernel.org/pub/scm/linux/kernel/git/sashal/linux-4.1.git/plain/drivers/media/dvb-core/dvb_ca_en50221.c
* `01. [SEETV][Design] CI public interface review <http://collab.lge.com/main/pages/viewpage.action?pageId=864871845>`_
