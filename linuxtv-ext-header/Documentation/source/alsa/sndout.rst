SNDOUT
======

History
--------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.14  2020-04-21 kwangshik.kim@lge.com Add enum for SE + HDMI ARC sound output
1.0.13  2020-04-09 jungyong.choi@lge.com Add new output in SNDOUT
1.0.12  2019-07-04 kenneth0.park@lge.com Modify description of "Sndout ARC OnOff"
                                         and "Sndout EARC OnOff"
1.0.0   ...        ...                   ...
0.0.0   ...        ...                   ...
======= ========== ===================== =======

Overview
--------

.. image:: img/audio-overview.png
  :width: 100%
  :alt: ADEC Overview

The variable type used in Kcontrol is always ``int``.

Audio SNDOUT is responsible for the output of audio, providing control of the
input and output resources and the current output state.

  ex) Output audio to N (Source) x M (Output)

  The output connection of SNDOUT is made by resource open / close / connect /
  disconnect of PATH and is operated by pipeline controller when pipeline
  creation / termination / stop

  Output mute of SNDOUT is done by input mute and output mute of MUTE, and is
  used by intention of app or internal module.

  In addition to that, SNDOUT is responsible for audio specific output related
  settings.

  Input resource of SNDOUT is as follows:

  * COMMON_INPUT_ADEC_EXT_TYPE0
  * COMMON_INPUT_AMIXER_EXT_TYPE1 Port Number for each INPUT: UINT16

  The output resource of SNDOUT is as follows:

  * COMMON_SPK: SoundEngine + TV Speaker: Receives PCM data and controls AMP with I2S
  * COMMON_OPTIC: Receives ES or PCM data and transmits SPDIF format data to external output
  * COMMON_OPTIC_LG: SPDIF + SPDIF Modify CSD area (LG Spec both TV and CAV) => Control the Volume, Mute, and Power on / off of LG Soundbar
  * COMMON_BLUETOOTH: The audio data is transmitted to BT or Wifi through the PCM uploading block at the rear of the mixer.
  * COMMON_HP: The audio data is transmitted to Head Phone
  * COMMON_ARC: The audio data is transmitted to HDMI ARC
  * COMMON_SE_BT: SoundEngine + Bluetooth
  * COMMON_WISA: Output via WISA Importantly, SNDOUT must operate independently of the Input Source. As an example, input decoders should operate according to the connection of SNDOUT regardless of Play / Pause / Stop.
  * COMMON_CAPTURE: This output is for capture to send to mobile device.
  * COMMON_SE_ARC: SoundEngine + HDMI ARC
  * COMMON_SE_BT_SUR: SoundEngine + Bluetooth for Surround Effect

The only information we know about the input at SNDOUT is the input resource.
In other words, if the SNDOUT is connected after the decoder is played, the sound should be output after SNDOUT is connected,
If the decoder is played after SNDOUT is connected, the sound should be output after the decoder is played.

Below two functions are following below mapping table

  * :type:`sndout_optic_mode_ext_type_t`

    .. image:: img/PassThrough_Mapping_Table-OPTIC.png
      :width: 100%
      :alt: ADEC Overview

  * :type:`sndout_arc_mode_ext_type_t`

    .. image:: img/PassThrough_Mapping_Table-ARC.png
      :width: 100%
      :alt: ADEC Overview

Data Types
----------

* :type:`sndout_optic_mode_ext_type_t`
* :type:`sndout_arc_mode_ext_type_t`
* :type:`sndout_optic_copyprotection_ext_type_t`
* :type:`sndout_arc_copyprotection_ext_type_t`
* :type:`sndout_spk_output_ext_type_t`

Function Calls
--------------

* Priority 1

  * :c:macro:`SNDOUT_OPEN`
  * :c:macro:`SNDOUT_CLOSE`
  * :c:macro:`SNDOUT_CONNECT`
  * :c:macro:`SNDOUT_DISCONNECT`
  * :c:macro:`SNDOUT_MAINAUDIO_OUTPUT`

* Priority 3

  * :c:macro:`SNDOUT_SPDIF_OUTPUTTYPE`
  * :c:macro:`SNDOUT_SPDIF_CATERGORYCODE`
  * :c:macro:`SNDOUT_SPDIF_COPYPROTECTIONINFO`
  * :c:macro:`SNDOUT_OPTIC_LIGHTONOFF`
  * :c:macro:`SNDOUT_ARC_ONOFF`
  * :c:macro:`SNDOUT_OPTIC_LG`
  * :c:macro:`SNDOUT_SPK_OUTPUT`
  * :c:macro:`SNDOUT_CAPTURE_DISABLE`
  * :c:macro:`SNDOUT_CAPTURE_INPUT_TIMECLOCK`
  * :c:macro:`SNDOUT_CAPTURE_OUTPUT_RESAMPLING`
  * :c:macro:`SNDOUT_EARC_ONOFF`
  * :c:macro:`SNDOUT_EARC_OUTPUT_TYPE`
  * :c:macro:`SNDOUT_EAC3_ATMOS_ENCODE_ONOFF`
