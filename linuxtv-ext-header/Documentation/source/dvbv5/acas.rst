ACAS
====

History
--------

.. _seong.lee: seong.lee@lge.com

======= ========== ============ =======
Version Date       Changed by   Comment
======= ========== ============ =======
1.0.1   2019-04-02 `seong.lee`_ Change path name from "/dev/isdb/adapter0/acas0" to "/dev/dvb/adapter0/acas0"
0.0.0   ...        ...          ...
======= ========== ============ =======

.. note::

  Version number is managed as follows:

  * First digit: means SEETV version at present.
  * Second digit: SEETV version update I/G update year
    (I / G update year, not development model release year)
  * Third digit: Modify in case of API addition, interface change,
    or document content modification. (Even if the same person revises
    the same date several times, the version will be updated only by 1.)

Overview
--------

ACAS module is responsible for ACAS chip related control to support ACAS
function defined in ARIB spec. ACAS processes Descramble key extraction and
chip control from ECM / EMM data.
The following figure shows the flow of ACAS operation with related module.

Device file location is ``/dev/dvb/adapter0/acas0``.

Description
^^^^^^^^^^^

Unlike conventional BCAS, ACAS is limited to ACAS chip control.

.. image:: acas.png
  :width: 100%
  :alt: ACAS related module Interface and data flows

Chip Control
^^^^^^^^^^^^

The ACAS chip is an IC chip in which data that can obtain default key values and
fluctuating key values for watching paid broadcast is recorded. It is a module
that is in charge of interface that is needed in sending APDU command to obtain
the required data from the IC chip.

The basic operation is the same as BCAS, but there is no interface for card
connection / disconnection because the executable command is extended and fixed
type. Therefore, the features are divided into Initialize for module
initialization, Chip interface reset, and APDU interface functions.

Data Types
----------

.. note::

  Control with extended ioctl since it is a module without standard driver yet.

* :cpp:any:`acas_ext_control`
* :cpp:any:`acas_ext_transfer_apdu`

Function Calls
--------------

* Extended IOCTL

  * :c:macro:`ACAS_EXT_S_CTL`
  * :c:macro:`ACAS_EXT_G_CTL`

* Extended ACAS Function Calls

  * :c:macro:`ACAS_EXT_CID_INIT`
  * :c:macro:`ACAS_EXT_CID_RESET`
  * :c:macro:`ACAS_EXT_CID_TRANSFER_APDU`
  * :c:macro:`ACAS_EXT_CID_GET_RESET_TIME`