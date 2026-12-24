HDMI eARC
=========

History
--------

.. _sanghyun.han: sanghyun.han@lge.com

======= ========== =============== =======
Version Date       Changed by      Comment
======= ========== =============== =======
1.0     2019-04-26 `sanghyun.han`_ First release
======= ========== =============== =======

Overview
--------

HDMI eARC is a module responsible for HDMI Enhanced Audio Return Channel.
This document is based on High-Definition Multimedia Interface Specification
Version 2.1.


Overview
^^^^^^^^

The eARC driver supports CMDC for connection/disconnection of eARC and DMDC for 
audio transmission.

Using DMDC, audio payload bandwidth has been increased (uncompressed audio:
36.864Mbps, compressed audio 24.576Mbps), and Connect and disconnect eARC
without CEC communication with discovery and disconnection process using CMDC.

.. image:: hdmi-earc-overview.png
  :width: 100%
  :alt: HDMI eARC Overview

The TV connects and disconnects the eARC external audio device according to the
following Discovery and Disconnectation process.

TV is eARC TX.

The eARC driver must operate according to the Diagram below and deliver the
status to the TV MW.

.. image:: hdmi-earc-states.png
  :width: 100%
  :alt: HDMI eARC States


The eARC driver provides the following functions.

* eARC Discovery and Disconnection
* HBR Audio output
* eARC RX Capabilities Data Structure
* Audio Latency Control

DMDC
  Differential Mode Audio Channel (HDMI Specification 2.1 document 9.5.2 참조)

CMDC
  Common Mode Data Channel (HDMI Specification 2.1 document 9.5.3 참조)

TX IDLE1
  Non-Operation state for eARC (initial state)

  (refer to HDMI Specification 2.1 document 9.5.3.2 Discovery and Disconnection)

TX IDLE2
  HPD = High but neither ARC nor eARC is active

  (refer to HDMI Specification 2.1 document 9.5.3.2 Discovery and Disconnection)

TX DISC1
  Primary discovery state

  (refer to HDMI Specification 2.1 document 9.5.3.2 Discovery and Disconnection)

TX DISC2
  Secondary discovery state

  (refer to HDMI Specification 2.1 document 9.5.3.2 Discovery and Disconnection)

TX eARC
  eARC operation state

  (refer to HDMI Specification 2.1 document 9.5.3.2 Discovery and Disconnection)

System Diagram
^^^^^^^^^^^^^^

.. image:: hdmi-earc-system.png
  :width: 100%
  :alt: HDMI eARC System Diagram


The API for eARC enable/disable, connection/disconnection, capacity, and audio
latentity control is defined as V4L2, and the eARC output and Audio Codec
settings are defined as ALSA extenuation interface.

The EARC-related ALSA API is defined in the ALSA Implantation Guide 3.2.8
"Sandout EARC OnOff" and 3.9 "Sndout EARC OutputType".

EARCD receives eARC connection information through V4L2 eARC Driver Interface
and sends it to Audio Control Demon so that it can do eARC off/on through ALSA
API (Sandout EARC OnOff) if necessary.

EARCD receives eARC capability information through V4L2 eARC Driver Interface
and delivers the outputable Audio Codec List to Audio Control Demon. Audio
Control Demon sets the eARC output codec to ALSA API ("Sendout EARC OutputType")
considering input Audio Codec and User selection.

When the eARC connection fails, the eARCD requests an ARC connection to the
CEC/EDID control demon according to the user setting in the TX IDEL2 state.

All eARC V4L2 Driver Interfaces are only called in eARCD.

EARCD can HPD off/on for eARC Discovery and Disconception Process and uses
V4L2_CID_EXT_HDMI_HPD.

V4L2_CID_EXT_HDMI_HPD can be used in other Demons, so it should be implemented
in consideration.

Data Types
----------

* :c:type:`v4l2_control`
* :c:type:`v4l2_ext_control`
* :c:type:`v4l2_ext_controls`

Function Calls
--------------

* :c:macro:`VIDIOC_S_CTRL`
* :c:macro:`VIDIOC_G_CTRL`
* :c:macro:`V4L2_CID_EXT_EARC`
* :c:macro:`V4L2_CID_EXT_EARC_CONNECTION_INFO`
* :c:macro:`V4L2_CID_EXT_EARC_SET_ERX_LATENCY_REQ`
* :c:macro:`V4L2_CID_EXT_EARC_RESET_HDMI_HPD_BIT`
