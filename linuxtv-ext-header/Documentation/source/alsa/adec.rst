ADEC
====

History
-------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.13  2020-07-29 cheolhwa.yo0@lge.com  Add Adec AC4 AssociateAudioVolume.
1.0.12  2019-06-19 kenneth0.park@lge.com Add Adec AC4 AutoADMixing.
                                         Change order of the function list.
1.0.0   ...        ...                   ...
0.0.0   ...        ...                   ...
======= ========== ===================== =======

Overview
--------

.. image:: img/audio-overview.png
  :width: 100%
  :alt: ADEC Overview

The variable type used in Kcontrol is always ``int``.

The ADEC Block contains functions that were originally used in Audio PATH.
In this block, each input (DTV, HDMI, Component, ATV) can be connected to the desired ADEC.
All inputs can be decoded to PCM through ADEC and can be output.
It can be output to SPDIF or ARC by bypass without decoding according to some user conditions.

The next block to be connected can be Sound Engine/Mixer/ Soundout.
However, the output should not be specified in this block but in the Sound Output Block.

Basically, ADEC and other resources have the following characteristics.

* Resilience: The resources of each module are open, ready to use, and disabled. (It is possible to connect only when it is open and not closed. If connect is called without being open, an error is returned.)
* Connectivity: The resources of each module are connected / disconnected according to the ALSA Implementation Guide.
* Parallelism: Multiple resources of the same property can exist at the same time.
* Independence: The resources of each module can be independently open / close / connect / disconnect without being affected by other resources.

Adec Input Resource is as follows.

* ATP (DTV): SDEC feeds Audio ES data fed through PID filtering to ADEC.
* AAD (ATV): It supports standard BG / I / L / DK and M, A2 system, BTSC system and NICAM system. It converts analog audio data into digital and supplies it to ADEC.
* ADC: Converts analog audio data to digital output from RCA connector, SCART and supplies it to ADEC.
* HDMI: This is a part to control the audio of HDMI. It checks the HDMI status (HDMI / DVI or Audio Codec information), performs monitoring and decodes it to conform to HDMI / DVI Path and corresponding codec.
* SYSTEM: It supplies PCM data output from Audio Clip Player to AMXI.

ADEC (Audio Decoder) decodes Audio ES data according to the spec defined in ATSC / DVB and converts it into Audio Data. Basically, two ADECs are composed of ADEC0 and ADEC1.
ADEC shall support Downmix, transcoding, DRC mode control, and Audio Description control.
AMIX connects to SYSTEM, specifies input ALSA HW port, mixes input PCM data and sends it to soundout.

Fade In/Out
^^^^^^^^^^^

Basically, since ADEC, AENC, Volume, SoundOut, etc. may switch ports or pipelines, fade in / out is required to prevent noise that may occur during conversion

Abbreviations
^^^^^^^^^^^^^

AAD
  Analog TV Audio Digital converter

AD
  Audio Description

ADC
  Analog Digital Converter.
  Unit that changes Analog Audio data to Digital from RCA connector, SCART IN

ADEC
  Audio Decoder

ATP
  Audio TP

ES
  Elementary Stream

PTS
  Presentation Time Stamp

RCA
  Radio Corporation of America

SIF
  Sound Intermediate Frequency

Data Types
----------

* :type:`adec_src_port_index_ext_type_t`
* :type:`adec_src_codec_ext_type_t`
* :type:`adec_dualmono_mode_ext_type_t`
* :type:`adec_dolbydrc_mode_ext_type_t`
* :type:`adec_downmix_mode_ext_type_t`
* :type:`adec_trick_mode_ext_type_t`
* :type:`adec_tp_mode_ext_type_t`
* :type:`adec_ac4_ad_ext_type_t`
* :type:`adec_ac4_lang_code_ext_type_t`

Function Calls
--------------

* Priority 1

  * :c:macro:`ADEC_OPEN`
  * :c:macro:`ADEC_CLOSE`
  * :c:macro:`ADEC_CONNECT`
  * :c:macro:`ADEC_DISCONNECT`
  * :c:macro:`ADEC_CODEC`
  * :c:macro:`ADEC_START`
  * :c:macro:`ADEC_STOP`
  * :c:macro:`ADEC0_INFO`
  * :c:macro:`ADEC1_INFO`
  * :c:macro:`ADEC2_INFO`
  * :c:macro:`ADEC3_INFO`
  * :c:macro:`ADEC_MAXCAPACITY`
  * :c:macro:`ADEC_USERMAXCAPACITY`

* Priority 3

  * :c:macro:`ADEC_SYNCMODE`
  * :c:macro:`ADEC_DOLBYDRCMODE`
  * :c:macro:`ADEC_DEFAULTPRL`
  * :c:macro:`ADEC_DOWNMIXMODE`
  * :c:macro:`ADEC_TRICKMODE`

* Priority 4

  * :c:macro:`ADEC_AC4_AUTO1STLANG`
  * :c:macro:`ADEC_AC4_AUTO2NDLANG`
  * :c:macro:`ADEC_AC4_AUTO_ADTYPE`
  * :c:macro:`ADEC_AC4_AUTO_PRIORITIZE_ADTYPE`
  * :c:macro:`ADEC_AC4_AUTO_ADMIXING`
  * :c:macro:`ADEC_TP_AUDIODESCRIPTION`
  * :c:macro:`ADEC_TP_DECODER_OUTPUTMODE`
  * :c:macro:`ADEC_AC4_DIALOGENHANCEGAIN`
  * :c:macro:`ADEC_AC4_PRES_GROUP_IDX`
  * :c:macro:`ADEC_DOLBY_OTTMODE`
  * :c:macro:`ADEC0_TP_BUFFERSTATUS`
  * :c:macro:`ADEC1_TP_BUFFERSTATUS`
  * :c:macro:`ADEC2_TP_BUFFERSTATUS`
  * :c:macro:`ADEC3_TP_BUFFERSTATUS`
  * :c:macro:`ADEC_AC4_AUTO_PRIORITIZE_ADTYPE`
  * :c:macro:`ADEC_AC4_ASSOCIATE_AUDIO_VOLUME`
