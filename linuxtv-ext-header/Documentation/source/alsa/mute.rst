Mute
====

History
--------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.3   2019-04-15 kenneth0.park@lge.com Modify Input Gain Initial Value.
1.0.0   ...        ...                   ...
0.0.0   ...        ...                   ...
======= ========== ===================== =======

Overview
--------

.. image:: img/audio-overview.png
  :width: 100%
  :alt: ADEC Overview

The variable type used in Kcontrol is always ``int``.

In case of Audio Mute, AV Mute Service consists of functions created to control
Audio Mute.

These functions are configured to mute each input / output.

Input resource of BLOCK is as follows:

  * ADEC0
  * ADEC1
  * ADEC2
  * ADEC3
  * AMIX0
  * AMIX1
  * AMIX2
  * AMIX3
  * AMIX4
  * AMIX5
  * AMIX6
  * AMIX7 (The numbers after each port are for the physical number and do not
    limit the port numbers actually used)

The output resource of BLOCK is as follows:

  * SPK
  * OPTIC
  * HP
  * ARC
  * BLUETOOTH
  * WISA

Data Types
----------

* No Data Types

Function Calls
--------------

* Priority 3

  * :c:macro:`MUTE_INPUT`
  * :c:macro:`MUTE_OUTPUT`