ATV
===

History
--------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.5   2019-07-12 kenneth0.park@lge.com Add description for ATSC ATV Detect
0.0.0   ...        ...                   Create See TV ALSA Implementation Guide. SEE TV ALSA I/G first written.
======= ========== ===================== =======

Overview
--------

The Variable type used in Kcontrol is always ``int``.

.. image:: img/atv-logic.jpg
  :width: 50%
  :alt: ATV Logic

ATV is a module realted to Audio of Analog TV.
It provides the following functions:

* Audio System(BG/I/DK/L/MN) Detection
* Audio Standard(A2, NICAM, FM) Detection
* Voice Multi Mode Detection
* User selected voice multi-mode setting
* HDEV(High Deviation) Mode setting

Audio Standard Detection is performed through the following process when
switching channels. When switching the ATV channel with the LG HW Spec,
the video should be output and the audio should be output within 700ms.

For BTSC Country, we are using "Standard Setup" manually
(Driver can know that from "Sif BandSetup"s country value).

=============== =========== =========== =============== ===============
Input Signal    BTSC_MONO   BTSC_STEREO BTSC_SAP_MONO   BTSC_SAP_STEREO
=============== =========== =========== =============== ===============
KR(A2)          A2_MONO     A2_MONO     A2_MONO         A2_MONO
US/BR(BTSC)     BTSC_MONO   BTSC_STEREO BTSC_SAP_MONO   BTSC_SAP_STEREO
=============== =========== =========== =============== ===============

=============== =========== =========
Input Signal    A2_MONO     A2_STEREO
=============== =========== =========
KR(A2)          A2_MONO     A2_STEREO
US/BR(BTSC)     BTSC_MONO   BTSC_MONO
=============== =========== =========

For example, KR use NTSC_A2 for Standard Setup.
If the input signal is BTSC_MONO, "Sif CurAnalogMode" value should be A2_MONO.

Data Types
----------

* :type:`sif_soundsystem_ext_type_t`
* :type:`sif_country_ext_type_t`
* :type:`sif_standard_ext_type_t`
* :type:`sif_mode_ext_type_t`
* :type:`sif_existence_info_ext_type_t`
* :type:`sif_mode_user_ext_type_t`

Function Calls
--------------

* Priority 2

  * :c:macro:`SIF_OPEN`
  * :c:macro:`SIF_CLOSE`
  * :c:macro:`SIF_CONNECT`
  * :c:macro:`SIF_DISCONNECT`
  * :c:macro:`SIF_DETECTSOUNDSYSTEM`
  * :c:macro:`SIF_BANDSETUP`
  * :c:macro:`SIF_STANDARDSETUP`
  * :c:macro:`SIF_CUR_ANALOGMODE`
  * :c:macro:`SIF_USER_ANALOGMODE`
  * :c:macro:`SIF_SIFEXIST`
  * :c:macro:`SIF_HDEV`

* Priority 4

  * :c:macro:`SIF_A2THRESHOLDLEVEL`