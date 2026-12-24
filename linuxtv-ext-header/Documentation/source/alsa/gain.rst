Gain
====

History
--------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.3   2019-04-01 kenneth0.park@lge.com Modify Initial Value
1.0.0   ...        ...                   ...
0.0.0   ...        ...                   ...
======= ========== ===================== =======

Overview
--------

.. image:: img/audio-overview.png
  :width: 100%
  :alt: ADEC Overview

In the TV Service Middleware, the volume sets the input/output gain value for
the input (ATV, DTV, HDMI, Music, Movie) selected by the user.
Audio Description Volume and the overall volume of the TV.

And cause difficult calculate float values, we will change the value like below,
and then send it to driver.

.. code-block:: c

  //// mainVol, fineVol define by HW Side.
  /**
  * AUDIO Volume Structure
  * dB Scale     :     main, fine
  *   -127dB Min     : 0x00(-127dB)   0x00(0 dB)
  * - 125.9325 dB    : 0x01(-126 dB), 0x01(1/16 dB)
  * - 121.8125 dB    : 0x05(-122 dB), 0x03(3/16 dB)
  * -0.9375dB        : 0x7E(-1dB),    0x01(1/16dB)
  *    0 dB          : 0x7F(0 dB),    0x00(0 dB)
  *    30dB          : 0x9D(30dB),    0x00(0 dB)
  */
  typedef struct audio_volume
  {
      UINT8   mainVol;    // 1 dB step, -127 ~ +30 dB.
      UINT8   fineVol;    // 1/16 dB step, 0dB ~ 15/16dB
  } audio_volume_t;

  //// Define related constant
  /* define adec volume scale and step*/
  #define ADEC_MAIN_VOLUME_GAIN_0DB           0x7F
  #define ADEC_MAIN_VOLUME_GAIN_MUTE          0x00
  #define ADEC_FINE_VOLUME_GAIN_STEP          0x10
  #define ADEC_DRC_ON_VOLUME_GAIN_8DB         0x08

  /* define adec DSP volume value */
  #define ADEC_DSP_MAIN_VOLUME_GAIN_0DB       0x00800000
  #define ADEC_DSP_MAIN_VOLUME_GAIN_MUTE      0x00000000
  #define ADEC_DSP_MIX_VOLUME_GAIN_0DB        1024
  #define ADEC_DSP_MIX_VOLUME_GAIN_MUTE       0
  #define ADEC_DSP_VOLUME_MUTE_MIN            10
  #define ADEC_DSP_SE_VOLUME_ZERO             0

  //// Transformation equation for "GAIN Input" and "Gain Output"
  /* Convert UI value to dB volume */
  decibelVolume = (double)(volume.mainVol - ADEC_MAIN_VOLUME_GAIN_0DB) + (double)volume.fineVol/ADEC_FINE_VOLUME_GAIN_STEP;
  /* Convert dB value to DSP volume */
  adecVolume = (UINT32)((double)ADEC_DSP_MAIN_VOLUME_GAIN_0DB * (double)pow(10.0, decibelVolume/20.0));


  // we will send this "adecVolume" to Driver.

Data Types
----------

* No Data Types

Function Calls
--------------

* Priority 3

  * :c:macro:`GAIN_INPUT`
  * :c:macro:`GAIN_OUTPUT`
  * :c:macro:`GAIN_AUDIODESCRIPTION`