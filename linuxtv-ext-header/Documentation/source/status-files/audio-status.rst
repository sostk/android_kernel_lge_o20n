Audio Status
============

.. note::

  For document writer, each status file must be splitted files.
  Or some new hierarchy for status files of audio(alsa).

History
-------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.5   2022-12-15 kwangshik.kim@lge.com Add new sound output and sound engine combinations
1.0.4   2020-06-02 kenneth0.park@lge.com Fill whole part
1.0.3   2019-05-30 kenneth0.park@lge.com Add amixer path
1.0.0   ...        ...                   ...
======= ========== ===================== =======

Overview
--------

For checking audio driver's status, we require some items and format to
describe that information. Even chip vendor also add some values for
check driver status.

Detail
------

Default Print Rules
^^^^^^^^^^^^^^^^^^^

For parsing these information, we should follow below rules:

  #. Items should be placed key and value.
  #. Before you print the Items, print which linuxtv-ext-header version
     like this: ``version=linuxtv-ext-header ver.1.0.1 (submissions/21)``
  #. If some of section need many categories, you should print "Start"
     & "End" for separate that information. (See the example below)

.. code-block:: bash

  example)
  version=linuxtv-ext-header ver.1.0.1 (submissions/21)
  [ATV]
  Open=1
  Connect=1
  Band_Country=DVB_SEL
  Band_SoundSystem=BG
  Standard=BG_NICAM
  CurAnalog=PAL_NICAM_STEREO
  UserAnalog=PAL_NICAM_STEREO_FORCED
  SifExist=PRESENT
  HDEV=1

Section
^^^^^^^

ADEC
""""

Path
''''

* /proc/lgtv-driver/audio/adec.p0
* /proc/lgtv-driver/audio/adec.p1

Contents
''''''''

================= ===================== ======================================= =======
Key               Example Values        Description                             Remarks
================= ===================== ======================================= =======
AdecPortNum       0,1,2,3 ...           Describe which port it is
Open              1,0                   Status of Open
Connect           None, ATP0, ATP1, ... None                                    Those values are based on alsa-ext-adec.h
Start             1,0                   Status of Start
UserCodec         None, PCM, AC3 ...    What codec set on "Adec Codec" by user  Those values are based on alsa-ext-adec.h
CurCodec          None, PCM, AC3 ...    What codec that Adec actually decoding  Those values are based on alsa-ext-adec.h
SrcCodec          None, PCM, AC3 ...    Input source codec that defined by Adec Those values are based on alsa-ext-adec.h
SrcBitrates       192                   Input source's bit rates (kb/s)
SrcSamplingRate   48                    Input source's Sampling rates (kHz)
SrcChannel        5.1                   Input source's channel number
OutputCodec       PCM                   Adec output codec
OutputChannel     2                     Adec output codec
PTS               123123124             Input source's PTS
Language          None, English, ...    Input source's language
DolbyDRCMode      LINE, RF, DRC_OFF     What user set on "Adec DolbyDRCMode"    Those values are based on alsa-ext-adec.h
Downmix           LORO, LTRT            What user set on "Adec DownMixMode"     Those values are based on alsa-ext-adec.h
SyncMode          1,0                   What user set on "Adec SyncMode"        Those values are based on alsa-ext-adec.h
TrickMode         None, Pause, ...      What user set on "Adec TrickMode"       Those values are based on alsa-ext-adec.h
Delay             15                    Delay for Adec X
Mute              1,0                   Mute for Adec X
Gain              0x800000              Gain for Adec X
AudioDescription  1,0                   Print AudioDescription On/Off Status
================= ===================== ======================================= =======

Example
'''''''

.. code-block:: bash

  version=linuxtv-ext-header ver.1.0.1 (submissions/21)
  AdecPortNum=0
  Open=1
  Connect=ATP0
  Codec=1
  Start=1
  UserCodec=AC4
  CurCodec=AC4_ATMOS
  SrcCodec=AC4_ATMOS
  SrcBitrate=192
  SrcSamplingRate=48
  SrcChannel=5.1
  OutputCodec=PCM
  OutputChannel=2
  PTS=123123124
  Language=English
  DolbyDRCMode=LINE
  Downmix=LORO
  SyncMode=1
  TrickMode=None
  Gain=0x800000
  Mute=0
  Delay=15
  Audio Description=0

ATV
""""""

Path
''''

* /proc/lgtv-driver/audio/atv

Contents
''''''''

================= ===================== ============================================ =======
Key               Example Values        Description                                  Remarks
================= ===================== ============================================ =======
Open              1,0                   Status of Open
Connect           1,0                   Status of Connect
BandCountry       NONE, ATSC, ...       What country set on "Sif BandSetup"          Those values are based on alsa-ext-atv.h
BandSoundSystem   UNKNOWN, BG, ...      What country set on "Sif BandSetup"          Those values are based on alsa-ext-atv.h
Standard          DETECT, BG_NICAM, ... What country set on "Sif StandardSetup"      Those values are based on alsa-ext-atv.h
CurAnalogMode     PAL_UNKNOWN, ...      Current analog mode what driver detected     Those values are based on alsa-ext-atv.h
UserAnalogMode    PAL_UNKNOWN, ...      Analog mode what user set                    Those values are based on alsa-ext-atv.h
SifExist          ABSENT, PRESENT, ...  What driver detected sif siginal             Those values are based on alsa-ext-atv.h
HDev              1,0                   What user set "Sif HDev"
================= ===================== ============================================ =======

Example
'''''''

.. code-block:: bash

  version=linuxtv-ext-header ver.1.0.1 (submissions/21)
  Open=1
  Connect=1
  BandCountry=DVB
  BandSoundSystem=BG
  Standard=BG_NICAM
  CurAnalogMode=PAL_NICAM_STEREO
  UserAnalogMode=PAL_NICAM_STEREO_FORCED
  SifExist=PRESENT
  HDev=1

SNDOUT
""""""

Path
''''

* /proc/lgtv-driver/audio/sndout

Contents
''''''''

* SPK

================= ===================== =================================================================================================================================== =========
Key               Example Values        Description                                                                                                                         Remarks
================= ===================== =================================================================================================================================== =========
Open              1,0                   Status of Open
Connect           1,0                   Status of Connect
SpkOutputChannel  2                     What user set for spk output channel number
Gain              0x800000              Gain for this sndout
Mute              1,0                   Mute for this sndout
Delay             15                    Delay for this sndout
ProcessingDelay   10                    Calculated total (input + output + driver internal) delay by driver  input will be selected by MainAudioOutput value output is SPK
SE_Index          0, 10, 20, ..., 0xFF  This value would be set if this sound output is connected to speicific Sound Engine Index (`lgse_index_ouptut_t`)                   0xFF means default and there is no sound engine connected
================= ===================== =================================================================================================================================== =========

* OPTIC

==================== ===================== ==================================================================== =======
Key                  Example Values        Description                                                          Remarks
==================== ===================== ==================================================================== =======
Open                 1,0                   Status of Open
Connect              1,0                   Status of Connect
Light                1,0                   Status of optic light
OpticMode            NONE, PCM, ...        What use set for "Sndout Spdif OutputType" optic                     Those values are based on alsa-ext-sndout.h
OutputCodec          UNKNOWN, PCM, ...     Output Codec's for audio data through the optic                      If it's pass-through, use "Pass-Through"
OutputChannel        2                     Output audio data's channel number.                                  If it's pass-through, use "Pass-Through"
SrcCopyProtection    UNKNOWN, ...          Input's copy protection Info                                         Those values are based on alsa-ext-sndout.h
OutputCopyProtection UNKNOWN, FREE, ...    Output's copy protection Info                                        Those values are based on alsa-ext-sndout.h
Gain                 0x800000              Gain for this sndout
Mute                 1,0                   Mute for this sndout
Delay                15                    Delay for this sndout
ProcessingDelay      10                    Calculated total (input + output + driver internal) delay by driver  input will be selected by MainAudioOutput value output is OPTIC
==================== ===================== ==================================================================== =======

* OPTIC_LG

==================== ===================== ==================================================================== =======
Key                  Example Values        Description                                                          Remarks
==================== ===================== ==================================================================== =======
Open                 1,0                   Status of Open
Connect              1,0                   Status of Connect
Light                1,0                   Status of optic light
OpticMode            NONE, PCM, ...        What use set for "Sndout Spdif OutputType" optic                     Those values are based on alsa-ext-sndout.h
OutputCodec          UNKNOWN, PCM, ...     Output Codec's for audio data through the optic                      If it's pass-through, use "Pass-Through"
OutputChannel        2                     Output audio data's channel number.                                  If it's pass-through, use "Pass-Through"
SrcCopyProtection    UNKNOWN, ...          Input's copy protection Info                                         Those values are based on alsa-ext-sndout.h
OutputCopyProtection UNKNOWN, FREE, ...    Output's copy protection Info                                        Those values are based on alsa-ext-sndout.h
SoundBarID           0xF048A6, ...         What driver set for send optic command
SoundBarVolume       10                    What driver set for send optic command
SoundBarMute         1,0                   What driver set for send optic command
SoundBarPower        1,0                   What driver set for send optic command
Gain                 0x800000              Gain for this sndout
Mute                 1,0                   Mute for this sndout
Delay                15                    Delay for this sndout
ProcessingDelay      10                    Calculated total (input + output + driver internal) delay by driver  input will be selected by MainAudioOutput value output is OPTIC_LG
==================== ===================== ==================================================================== =======

* ARC

==================== ===================== ==================================================================== =======
Key                  Example Values        Description                                                          Remarks
==================== ===================== ==================================================================== =======
Open                 1,0                   Status of Open
Connect              1,0                   Status of Connect
ArcOnOff             1,0                   Status of ARC on/off
ArcMode              NONE, PCM, ...        What use set for "Sndout Spdif OutputType" arc                       Those values are based on alsa-ext-sndout.h
OutputCodec          UNKNOWN, PCM, ...     Output Codec's for audio data through the optic                      If it's pass-through, use "Pass-Through"
OutputChannel        2                     Output audio data's channel number.                                  If it's pass-through, use "Pass-Through"
SrcCopyProtection    UNKNOWN, ...          Input's copy protection Info                                         Those values are based on alsa-ext-sndout.h
OutputCopyProtection UNKNOWN, FREE, ...    Output's copy protection Info                                        Those values are based on alsa-ext-sndout.h
Gain                 0x800000              Gain for this sndout
Mute                 1,0                   Mute for this sndout
Delay                15                    Delay for this sndout
ProcessingDelay      10                    Calculated total (input + output + driver internal) delay by driver  input will be selected by MainAudioOutput value output is ARC
==================== ===================== ==================================================================== =======

* BLUETOOTH, HP, WISA, SE_BT

==================== ===================== ==================================================================== =======
Key                  Example Values        Description                                                          Remarks
==================== ===================== ==================================================================== =======
Open                 1,0                   Status of Open
Connect              1,0                   Status of Connect
Gain                 0x800000              Gain for this sndout
Mute                 1,0                   Mute for this sndout
Delay                NA                    BT, WISA, SE_BT's delay is NA
ProcessingDelay      10                    Calculated total (input + output + driver internal) delay by driver  input will be selected by MainAudioOutput value output is ARC
SE_Index             0, 10, 20, ..., 0xFF  This value would be set if this sound output is connected to speicific Sound Engine Index (`lgse_index_ouptut_t`)  0xFF means default and there is no sound engine connected
==================== ===================== ===================================================================================================================== =======


* Misc

==================== ===================== ====================================== =======
Key                  Example Values        Description                            Remarks
==================== ===================== ====================================== =======
ConnectedAdec        0,1, ...              Connected adec port
ConnectedAmixer      0,1,2, ...            Connected audio mixer device
MainAudioOutput      ADEC0                 What user set for mainAudioOutput      Those values are based on alsa-ext-sndout.h
==================== ===================== ====================================== =======

Example
'''''''

.. code-block:: bash

  version=linuxtv-ext-header ver.1.0.1 (submissions/21)
  [SPK]
  Open=1
  Connect=1
  SpkOutputChannel=2
  Gain=0x800000
  Mute=1
  Delay=15
  SE_Index=10

  [OPTIC]
  Open=1
  Connect=1
  Light=On
  OpticMode=AUTO
  OutputCodec=AC4
  OutputChannel=2
  SrcCopyProtection=Free
  OutputCopyProtection=Free
  Gain=0
  Mute=0
  Delay=0
  ProcessingDelay=0

  [OPTIC_LG]
  Open=1
  Connect=1
  Light=On
  OpticMode=PCM
  OutputCodec=PCM
  OutputChannel=2
  SrcCopyProtection=Free
  OutputCopyProtection=Free
  SoundBarID=0xF048A6
  SoundBarVolume=10
  SoundBarMute=0
  SoundBarPower=1
  Gain=0
  Mute=0
  Delay=0
  ProcessingDelay=0

  [ARC]
  Open=1
  Connect=1
  ArcOnOff=On
  ArcMode=AUTO
  OutputCodec=AC3
  OutputChannel=2
  SrcCopyProtection=Free
  OutputCopyProtection=Free
  Gain=0
  Mute=0
  Delay=0
  ProcessingDelay=0

  [BLUETOOTH]
  Open=1
  Connect=1
  Gain=0
  Mute=0
  Delay=NA
  ProcessingDelay=0
  SE_Index=0xFF

  [HP]
  Open=1
  Connect=1
  Gain=0
  Mute=0
  Delay=0
  ProcessingDelay=0

  [WISA]
  Open=1
  Connect=1
  OutputChannel=5.1
  Gain=0
  Mute=0
  Delay=NA
  ProcessingDelay=0

  [SE_BT]
  Open=1
  Connect=1
  Gain=0
  Mute=0
  Delay=NA
  ProcessingDelay=0
  SE_Index=0xFF

  [Misc]
  ConnectedAdec=0,1
  ConnectedAmixer=6,7,8
  MainAudioOutput=ADEC0


LGSE
""""""

Path
''''

* /proc/lgtv-driver/audio/lgse

Contents
''''''''

==================== ===================== ====================================== =======
Key                  Example Values        Description                            Remarks
==================== ===================== ====================================== =======
openedPort           0,1,2,3,4, ...        Opened Port Index
==================== ===================== ====================================== =======

Example
'''''''

.. code-block:: bash

  version=linuxtv-ext-header ver.1.0.1 (submissions/21)
  openedPort 6,7,8

HDMI
""""""

Path
''''

* /proc/lgtv-driver/audio/hdmi

Contents
''''''''

==================== ===================== ========================================================= =======
Key                  Example Values        Description                                               Remarks
==================== ===================== ========================================================= =======
HDMIConnected        1,0                   HDMI Cable is Connected or Not                            Get these data from HDMI module
AudioData            1,0                   Check HDMI data has audio data or not                     Get these data from HDMI module
Codec                UNKNOWN, PCM, ...     What driver detected for audio codec base on HDMI Packet  Those values are based on alsa-ext-hdmi.h
SamplingRate         48                    Input source's sampling rate information.
N                    6144                  This value is for calculate sampling rate with CTS.
CTS                  25200                 Circle time stamp
==================== ===================== ========================================================= =======

Example
'''''''

.. code-block:: bash

  version=linuxtv-ext-header ver.1.0.1 (submissions/21)
  openedPort 6,7,8