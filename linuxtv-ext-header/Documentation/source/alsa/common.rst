Common
======

History
--------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.3   2020-02-12 kenneth0.park@lge.com Add description for devices.
1.0.2   2019-03-11 kenneth0.park@lge.com Add variable to Output.
                                         COMMON_SE_BT, COMMON_MAX_OUTPUT
0.0.0   ...        ...                   ...
======= ========== ===================== =======

Overview
--------

The variable type used in Kcontrol is always ``int``.

Announces ENUM for input/output devices used in SNDOUT, DELAY, MUTE, GAIN.

For PCM devices such as the alsa mixer among the input types, the functions
are described in the following list.

Driver should support ALSA plugins like dnsoop, dmix ... etc.

=========== ================ ================== ======
Device Name Playback/Capture Usage              Remark
=========== ================ ================== ======
hw:0,0      Playback         GStreamer          PCM
hw:0,1      Playback         GStreamer          PCM
hw:0,2      Playback         GStreamer          PCM
hw:0,3      Playback         GStreamer          PCM
hw:0,4      Playback         GStreamer          PCM
hw:0,5      Playback         System             PCM
hw:0,6      Playback         Pulse Audio        PCM
hw:0,7      Playback         Pulse Audio        PCM
hw:0,8      Playback         Game               PCM, MP3, AC3, AAC
hw:0,9      Playback         Game               PCM, MP3, AC3, AAC
hw:0,10     Capture          BT, Wisa, BT_SPK   PCM
hw:0,11     Capture          AENC               MP3, AAC
hw:0,12     Capture          Other Applications PCM
=========== ================ ================== ======

Playback:
  Device Name:
    "hw0,0", "hw0,1", "hw0,2", "hw0,3",
    "hw0,4", "hw0,5", "hw0,6", "hw0,7",
  channel:
    2
  format:
    S16_LE, S16_BE
  bitrates:
    44100, 48000

Capture:
  Device Name:
    "hw0,10", "hw0,12"
  channel:
    2, 6
  format:
    S16_LE
  bitrates:
    48000

"hw:0,8", "hw:0,9" information described at alsa/directplay
"hw:0,11" information described at alsa/aenc

Data Types
----------

* :type:`common_output_ext_type_t`
* :type:`adec_src_codec_ext_type_t`

Function Calls
--------------

* No function calls