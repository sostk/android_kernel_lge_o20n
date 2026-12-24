Demux
=====

Recommend to open this document in Chrome Browser, not Internet Explorer.

History
--------

.. _seong.lee: seong.lee@lge.com

======= ========== ============ =======
Version Date       Changed by   Comment
======= ========== ============ =======
1.0.7   2019-06-13 `seong.lee`_ ECP temporary update
1.0.8   2020-04-01 yongsu.yoo   Explainations for dmx_filter is added
0.0.0   ...        ...          ...
======= ========== ============ =======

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

Demux is a module used to parse section data or PES data in TS (Transport Stream).
In addition, it supports stream related functions such as Descrambleng and
Scramblng check function.
It is compatible with MPEG-II System specification defined(MPEG2 System Spec)
in IEEE 13818-1. The basic Demux supports the following functions.

#. Section processing for PSI / SI / PSIP / DSMCC processing.
#. PES transmission to ADEC (Audio Decoder), VDEC (Video Decoder)
#. Subtitle, PES transmission to Teletext (DVB Spec only)
#. PCR processing for clock recorvery of STC module.
#. Check whether TS data is scrambled
#. Descrambling of Data

In case of section data, the buffer point of the data is transmitted to the PSI
/ SI / PSIP / DSMCC decoding module. Audio and video PES data are transmitted
to the buffer of the audio / video decoder respectively. In case of PES data
of Subtitle and Teletext,  the data buffer pointer of PES is transmitted by
PES unit just as section data. PCR is processed by PCR recovery module.
The PCR updates the system STC and the updated STC is used in A / V
synchronization and other modules. In addition, the SDEC must support all other
transport stream related functions, such as A / V scrambling check,
Descrambling, and the ability to set / get PIDs for each PID filter.

Data Types
----------

The Digital TV demux device controls the MPEG-TS filters for the digital TV.
If the driver and hardware supports, those filters are implemented at the
hardware. Otherwise, the Kernel provides a software emulation.

It can be accessed through ``/dev/adapter?/demux?``. Data types and and ioctl
definitions can be accessed by including ``linux/dvb/dmx.h`` in your application.
Extended data types and ioctl definitions can be accessed by including
``uapi/linux/dvb-ext/dmx-ext.h``.

* `Standard Demux Data Types <https://linuxtv.org/downloads/v4l-dvb-apis-new/uapi/dvb/dmx_types.html>`

  * :c:type:`dmx_output`
  * :c:type:`dmx_input`
  * :c:type:`dmx_ts_pes`
  * :c:type:`dmx_filter`

The definitions of the dmx_filter's sub parameters are like below

========= ========== ============ =========== ============ ================================================= =============================== ================================== ====================
Parameter 7th Byte   6th Byte     5th Byte    4th Byte     3th Byte                                          2nd Byte                        1st Byte                           0th Byte
========= ========== ============ =========== ============ ================================================= =============================== ================================== ====================
filter             0 protocol_ver           0 last_sec_num if (ver_num_filter)                               (table_id_ext)&0xFF             (table_id_ext>>8)&0xFF             table_id
                                                                ((ver_num & 1F) << 1)|(cur_next_indic & 1));
                                                           else if (not_ver_num_filter)
                                                                ((ver_num & 1F) << 1)|(cur_next_indic & 1));
                                                           else
                                                                                                          0;
mask               0         0xFF           0         0xFF if (ver_num_filter)                               (table_id_ext_filter_mask)&0xFF (table_id_ext_filter_mask>>8)&0xFF table_id_filter_mask  
                                                                ((111110)|(cur_next_indic & 1));
                                                           else if (not_ver_num_filter)
                                                                ((111110)|(cur_next_indic & 1));
                                                           else
                                                                                              0;
mode               0            0           0            0 if (not_ver_num_filter)
                                                                                         111110;
                                                           else
                                                                                              0;                                           0                                  0                    0
========= ========== ============ =========== ============ ================================================= =============================== ================================== ====================

  * :c:type:`dmx_sct_filter_params`
  * :c:type:`dmx_pes_filter_params` - Need to use the functions stated in below
    2.10 for values for enum dmx_input input.
  * :c:type:`dmx_stc`

* Extended Demux Data Types

  * :cpp:any:`dmx_ext_control`
  * :cpp:any:`dmx_country`
  * :cpp:any:`dmx_platform`
  * :cpp:any:`dmx_ext_dscrmb_type`
  * :cpp:any:`dmx_ext_dscrmb_key_type`
  * :cpp:any:`dmx_ext_dscrmb_key`
  * :cpp:any:`dmx_ext_dscramb_read_pids`
  * :cpp:any:`dmx_src_type`
  * :cpp:any:`dmx_ext_port_type`
  * :cpp:any:`dmx_ext_source`

Function Calls
--------------

* `Standard Demux Function Calls <https://linuxtv.org/downloads/v4l-dvb-apis-new/uapi/dvb/dmx_fcalls.html>`_ -
  The following are standard function calls that need to be supported for
  SEE TV development.

  * :c:func:`Digital TV demux open() <v4l-dvb-apis:dvb-dmx-open>`
  * :c:func:`Digital TV demux close() <v4l-dvb-apis:dvb-dmx-close>` -
    Call DMX_STOP before executing close.
  * :c:func:`Digital TV demux read() <v4l-dvb-apis:dvb-dmx-read>` -
    The read output for the PES filter and section
    filter are N packets in complete units.

  * :c:func:`v4l-dvb-apis:DMX_START`
  * :c:func:`v4l-dvb-apis:DMX_STOP`
  * :c:func:`v4l-dvb-apis:DMX_SET_FILTER`
  * :c:func:`v4l-dvb-apis:DMX_SET_PES_FILTER` - LG will use
    :c:type:`DMX_PES_OTHER <v4l-dvb-apis:dmx_ts_pes>`. It's pes_type for Teletext/Subtitle
    or any purpose in LG MW. LG will use a new fd for this request.
    There are 3 cases with :c:func:`v4l-dvb-apis:DMX_SET_PES_FILTER`.

    * Audio/Video/PCR

      .. code-block:: cpp

        dmx_output_t = DMX_OUT_DECODER
        dmx_pes_type_t = DMX_PES_AUDIO/DMX_PES_VIDEO/DMX_PES_PCR


    * PES filter for general purpose(Teletext, Subtitle, Data broadcasting)

      .. code-block:: cpp

        dmx_output_t = DMX_OUT_TAP
        dmx_pes_type_t = DMX_PES_OTHER

    * PVR

      .. code-block:: cpp

        dmx_output_t = DMX_OUT_TS_TAP
        dmx_pes_type_t = DMX_PES_OTHER

  * :c:func:`v4l-dvb-apis:DMX_SET_BUFFER_SIZE`
  * :c:func:`v4l-dvb-apis:DMX_GET_STC`

* Extended IOCTL

  * :c:macro:`DMX_EXT_S_CTL`
  * :c:macro:`DMX_EXT_G_CTL`

* Extended Demux Function Calls

  * :c:macro:`DMX_EXT_CID_PLATFORM`
  * :c:macro:`DMX_EXT_CID_COUNTRY`
  * :c:macro:`DMX_EXT_CID_MODEL_NO`
  * :c:macro:`DMX_EXT_CID_CHIP_ID`
  * :c:macro:`DMX_EXT_CID_DRV_VER`
  * :c:macro:`DMX_EXT_CID_PORT_NUM`
  * :c:macro:`DMX_EXT_CID_AFIFO`
  * :c:macro:`DMX_EXT_CID_INPUTSOURCE`
  * :c:macro:`DMX_EXT_CID_PCR_ONOFF`
  * :c:macro:`DMX_EXT_CID_REQUEST_SCRMB`
  * :c:macro:`DMX_EXT_CID_CANCEL_SCRMB`
  * :c:macro:`DMX_EXT_CID_CHECK_SCRMB`
  * :c:macro:`DMX_EXT_CID_DSCRMB_TYPE`
  * :c:macro:`DMX_EXT_CID_DSCRMB_PID`
  * :c:macro:`DMX_EXT_CID_DSCRMB_KEY`
  * :c:macro:`DMX_EXT_CID_ADD_PID`
  * :c:macro:`DMX_EXT_CID_ECP_INFO_NOTI`

Reference
---------

* https://linuxtv.org/downloads/v4l-dvb-apis-new/uapi/dvb/demux.html
* `5.3 SDEC <http://collab.lge.com/main/display/NCDRNTF/5.3+SDEC>`_
* `SEETV <http://collab.lge.com/main/pages/viewpage.action?pageId=940707917>`_
