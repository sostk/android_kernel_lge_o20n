Direct Play
===========

History
--------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.0   2019-01-30 kenneth0.park@lge.com Add explanation on PCM or other Code Play parts
0.0.0   ...        ...                   ...
======= ========== ===================== =======

Overview
--------

.. image:: img/audio-overview.png
  :width: 100%
  :alt: ADEC Overview

The variable type used in Kcontrol is always ``int``.

Send PCM and ES data to the Alsa Device Node so that it can be displayed on the
TV. Create a test sample code for this to respond.

Data Types
----------

* :type:`direct_src_codec_ext_type_t`

Function Calls
--------------

* Priority 3

  * :c:macro:`DIRECT_CODEC`

Example
-------

amixer and aplay
^^^^^^^^^^^^^^^^

.. code-block:: bash

  # amixer cset -c 0 name='Direct Codec' 1,5,0,0,0
  # aplay -D hw:0,9 /tmp/usb/sda1/Test/self_diag.mp3

alsa api
^^^^^^^^

.. code-block:: c

  #include <stdio.h>
  #include <stdlib.h>
  #include <alsa/asoundlib.h>

  #define BASIC
  class AlsaHctlCall{
      public:
      AlsaHctlCall(){
          if ((err = snd_hctl_open(&hctl, card, 0)) < 0) {
              printf("Control %s open error: %s\n", card, snd_strerror(err));
          }


          if ((err = snd_hctl_load(hctl)) < 0) {
              printf("Control %s load error: %s\n", card, snd_strerror(err));
          }
      }

      ~AlsaHctlCall(){
          if (hctl != NULL)
          {
              if (snd_hctl_close(hctl) < 0)
              {
                  cout << "device can't close" << endl;
              }
              hctl = NULL;
          }
      }

      void Run(string func_name, int count, ...){
          snd_hctl_elem_t *elem;
          snd_ctl_elem_id_t *id;
          snd_ctl_elem_value_t *control;

          va_list val;

          snd_ctl_elem_id_alloca(&id);
          snd_ctl_elem_value_alloca(&control);

          snd_ctl_elem_id_set_interface(id, SND_CTL_ELEM_IFACE_MIXER);
          snd_ctl_elem_id_set_name(id, func_name.c_str());

          if ((elem = snd_hctl_find_elem(hctl, id)) == NULL) {
              printf("Need to Implement : %s function\n",func_name.c_str());
              return ;
          }

          va_start(val, count);

          for ( int i=0; i < count; i++ )
          {
              snd_ctl_elem_value_set_integer(control, i, va_arg(val, int));
          }

          va_end(val);

          // Ctl Device에게 파라미터 전달
          if (snd_hctl_elem_write(elem, control) < 0) { // PUT
              cout << "write error happen, value is not correct" << endl;
              return ;
          }

      }
      private:
      int err = 0;
      const char *card = "hw:0";
      snd_hctl_t *hctl;
  };


  int main (int argc, char *argv[])
  {
      int i;
      int err;
      short buf[128];
      snd_pcm_t *playback_handle;
      snd_pcm_hw_params_t *hw_params;

      snd_pcm_format_t format = SND_PCM_FORMAT_S16_LE;
      unsigned int rate = 48000;
      unsigned int nchannel = 2;


      // should set these below values.
      int adecPort;
      int(direct_src_codec_ext_type_t) codecType;
      int samplingFreq;
      int numbOfChannel;
      int bitPerSample;

      // amixer part sudo.
      AlsaHctlCall hctl;
      hctl.run("Direct Codec", 5, codecType, samplingFreq, numbOfChannel, bitPerSample);

      // aplay part
      if ((err = snd_pcm_open (&playback_handle, argv[1], SND_PCM_STREAM_PLAYBACK, 0)) < 0) {
          fprintf (stderr, "cannot open audio device %s (%s)\n",
                  argv[1],
                  snd_strerror (err));
          exit (1);
      }

  #ifdef BASIC
      if ((err = snd_pcm_hw_params_malloc (&hw_params)) < 0) {
          fprintf (stderr, "cannot allocate hardware parameter structure (%s)\n",
                  snd_strerror (err));
          exit (1);
      }

      if ((err = snd_pcm_hw_params_any (playback_handle, hw_params)) < 0) {
          fprintf (stderr, "cannot initialize hardware parameter structure (%s)\n",
                  snd_strerror (err));
          exit (1);
      }

      if ((err = snd_pcm_hw_params_set_access (playback_handle, hw_params, SND_PCM_ACCESS_RW_INTERLEAVED)) < 0) {
          fprintf (stderr, "cannot set access type (%s)\n",
                  snd_strerror (err));
          exit (1);
      }

      if ((err = snd_pcm_hw_params_set_format (playback_handle, hw_params, format)) < 0) {
          fprintf (stderr, "cannot set sample format (%s)\n",
                  snd_strerror (err));
          exit (1);
      }

      if ((err = snd_pcm_hw_params_set_rate_near (playback_handle, hw_params, rate, 0)) < 0) {
          fprintf (stderr, "cannot set sample rate (%s)\n",
                  snd_strerror (err));
          exit (1);
      }

      if ((err = snd_pcm_hw_params_set_channels (playback_handle, hw_params, nchannel)) < 0) {
          fprintf (stderr, "cannot set channel count (%s)\n",
                  snd_strerror (err));
          exit (1);
      }

      if ((err = snd_pcm_hw_params (playback_handle, hw_params)) < 0) {
          fprintf (stderr, "cannot set parameters (%s)\n",
                  snd_strerror (err));
          exit (1);
      }

      snd_pcm_hw_params_free (hw_params);

      if ((err = snd_pcm_prepare (playback_handle)) < 0) {
          fprintf (stderr, "cannot prepare audio interface for use (%s)\n",
                  snd_strerror (err));
          exit (1);
      }
  #else

      if ((err = snd_pcm_set_params(playback_handle,
                                    format,
                                    SND_PCM_ACCESS_RW_INTERLEAVED,
                                    nchannel,
                                    rate,
                                    1,
                                    500000)) < 0) {   /* 0.5sec */
          printf("Playback open error: %s\n", snd_strerror(err));
          exit(EXIT_FAILURE);
      }

  #endif

      for (i = 0; i < 10; ++i) {
          if ((err = snd_pcm_writei (playback_handle, buf, 128)) != 128) {
              fprintf (stderr, "write to audio interface failed (%s)\n",
                      snd_strerror (err));
              exit (1);
          }
      }

      snd_pcm_close (playback_handle);
      exit (0);
  }

Limitation
----------

The constraints for the function to function are described below:

#. Since hw: 0,8 is connected to Adec0 and hw: 0.9 is connected to Adec1, ADEC0
   and ADEC1 should be already arranged before connecting hw: 0,8 and hw: 0,9.
#. In case of Gain/Mute/Delay, apply by changing Gain/Delay/Mute value
   of Adec Port connected to device node.

Flow:

#. Get resource allocation from RM. (Request Adec to use / Amixer (confirmation
   required) resource)
#. Request AudioD to connect Adec and Sndout
#. Set Codec using MIXER Interface
#. Data transmission using ALSA API
#. Disable Audio Input Mute (only for Decoder)