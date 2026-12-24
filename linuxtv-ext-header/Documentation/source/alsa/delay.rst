Delay
=====

History
--------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.5   2023-07-03 kwangshik.kim@lge.com Add new function LOW_LATENCY_MODE
1.0.4   2020-04-13 cheolhwa.yoo@lge.com  Add new function AUDIO_LATENCY_TIME
1.0.3   2019-05-02 kenneth0.park@lge.com Modify more for delay min/max
1.0.0   ...        ...                   ...
0.0.0   ...        ...                   ...
======= ========== ===================== =======

Overview
--------

.. image:: img/audio-overview.png
  :width: 100%
  :alt: ADEC Overview

The variable type used in Kcontrol is always ``int``.

Audio Delay is responsible for storing data in the buffer internally to
eliminate gaps between video and audio.

Variable delays between:

* input : 0 ~ 250 ms
* output : 0 ~ 400 ms

The default premise is that AV Lip Sync, which is broken on the MainSoc chip,
should be solved by itself on the MainSoc chip.
The purpose of this function is to compensate for AV Lip sync
(For reference, PTS used in DTV, independent of PCR's Lip sync).
If the AV sync delay value of the setting menu is changed, the delay of 20ms per
UI value is variable and this delay value has a fixed value regardless of the
sampling rate.

Below is a diagram of a variable that can be modified by the DELAY function.
It is divided into input delay and output delay.
Setting the delay value The data in the delay buffer before setting must be
flushed.

Data Types
----------

* :type:`delay_input_src_type_t`
* :type:`low_latency_mode_type_t`

Function Calls
--------------

* Priority 3

  * :c:macro:`DELAY_INPUTOUTPUT`
  * :c:macro:`AUDIO_LATENCY_TIME`
  * :c:macro:`LOW_LATENCY_MODE`
