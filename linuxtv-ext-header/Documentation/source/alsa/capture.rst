Capture
=======

History
--------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.2   2019-04-30 kenneth0.park@lge.com Add More Description for Capture Normal
0.0.0   ...        ...                   ...
======= ========== ===================== =======

Overview
--------

The Variable type used in Kcontrol is always ``int``.

We can capture 3 types of data:

* Default
* COMMON_BLUETOOTH
* COMMON_WISA
* COMMON_SE_BT

It's decide by "Sndout Connect" function.

It means:

* if we didn't connect with BT, WiSA, SE_BT, ARC, OPTIC, OPTIC LG,
  the capture data should be upload normal pcm data.
  And this default gain is 0dB. and mute is off.

* if we connect SNDOUT with BT, the capture data should be upload
  normal pcm data.
  And this default gain and mute based on "Gain Output" and "Mute Output" 0x8(BT)

* if we connect with WISA, it should be upload wisa pcm data.
  We can choose the channel number using "snd_pcm_hw_params_set_channels" function.
  And this default gain and mute based on "Gain Output" and "Mute Output" 0x40(Wisa)

* if we connect with SE_BT, it should be upload PCM data for BT_SURROUND.
  And this default gain and mute based on "Gain Output" and "Mute Output" 0x80(SE_BT)

Limitation
^^^^^^^^^^

List
""""

Discuss some of the limitations for the function to work.

#. Capture is affected by Input Gain and Output Gain.
#. It is not affected by changes in Input.
#. Application uses "hw:0,10" to activate Capture function.

If additional restrictions are required, add them to this page.

SIC Limitation
""""""""""""""

#. In case the currently implemented Capture is not connected to Sndout,
   NULL data can be delivered a lot since it cannot match the output rate.
   Therefore, it is necessary to check whether the corresponding part
   is not a problem in future implementation
#. At least one Sndout Connect should be established for capture audio data.

Data Types
----------

* No Datatypes

Function Calls
--------------

* Priority 3 - Need to Implement ALSA Capture Device & Capture functions.

Example
-------

Normal PCM, ALSA API
^^^^^^^^^^^^^^^^^^^^

.. code-block:: c

  /*
    A Minimal Capture Program

    This program opens an audio interface for capture, configures it for
    stereo, 16 bit, 44.1kHz, interleaved conventional read/write
    access. Then its reads a chunk of random data from it, and exits. It
    isn't meant to be a real program.

    From on Paul David's tutorial : http://equalarea.com/paul/alsa-audio.html

    Fixes rate and buffer problems

    sudo apt-get install libasound2-dev
    gcc -o alsa-record-example -lasound alsa-record-example.c && ./alsa-record-example hw:0
  */

  #include <stdio.h>
  #include <stdlib.h>
  #include <alsa/asoundlib.h>

  main (int argc, char *argv[])
  {
    int i;
    int err;
    char *buffer;
    int buffer_frames = 128;
    unsigned int rate = 44100;
    snd_pcm_t *capture_handle;
    snd_pcm_hw_params_t *hw_params;
        snd_pcm_format_t format = SND_PCM_FORMAT_S16_LE;

    if ((err = snd_pcm_open (&capture_handle, argv[1], SND_PCM_STREAM_CAPTURE, 0)) < 0) {
        fprintf (stderr, "cannot open audio device %s (%s)\n",
                argv[1],
                snd_strerror (err));
        exit (1);
    }

    fprintf(stdout, "audio interface opened\n");

    if ((err = snd_pcm_hw_params_malloc (&hw_params)) < 0) {
        fprintf (stderr, "cannot allocate hardware parameter structure (%s)\n",
                snd_strerror (err));
        exit (1);
    }

    fprintf(stdout, "hw_params allocated\n");

    if ((err = snd_pcm_hw_params_any (capture_handle, hw_params)) < 0) {
        fprintf (stderr, "cannot initialize hardware parameter structure (%s)\n",
                snd_strerror (err));
        exit (1);
    }

    fprintf(stdout, "hw_params initialized\n");

    if ((err = snd_pcm_hw_params_set_access (capture_handle, hw_params, SND_PCM_ACCESS_RW_INTERLEAVED)) < 0) {
        fprintf (stderr, "cannot set access type (%s)\n",
                snd_strerror (err));
        exit (1);
    }

    fprintf(stdout, "hw_params access setted\n");

    if ((err = snd_pcm_hw_params_set_format (capture_handle, hw_params, format)) < 0) {
        fprintf (stderr, "cannot set sample format (%s)\n",
                snd_strerror (err));
        exit (1);
    }

    fprintf(stdout, "hw_params format setted\n");

    if ((err = snd_pcm_hw_params_set_rate_near (capture_handle, hw_params, &rate, 0)) < 0) {
        fprintf (stderr, "cannot set sample rate (%s)\n",
                snd_strerror (err));
        exit (1);
    }

    fprintf(stdout, "hw_params rate setted\n");

    if ((err = snd_pcm_hw_params_set_channels (capture_handle, hw_params, 2)) < 0) {
        fprintf (stderr, "cannot set channel count (%s)\n",
                snd_strerror (err));
        exit (1);
    }

    fprintf(stdout, "hw_params channels setted\n");

    if ((err = snd_pcm_hw_params (capture_handle, hw_params)) < 0) {
        fprintf (stderr, "cannot set parameters (%s)\n",
                snd_strerror (err));
        exit (1);
    }

    fprintf(stdout, "hw_params setted\n");

    snd_pcm_hw_params_free (hw_params);

    fprintf(stdout, "hw_params freed\n");

    if ((err = snd_pcm_prepare (capture_handle)) < 0) {
        fprintf (stderr, "cannot prepare audio interface for use (%s)\n",
                snd_strerror (err));
        exit (1);
    }

    fprintf(stdout, "audio interface prepared\n");

    buffer = malloc(128 * snd_pcm_format_width(format) / 8 * 2);

    fprintf(stdout, "buffer allocated\n");

    for (i = 0; i < 10; ++i) {
        if ((err = snd_pcm_readi (capture_handle, buffer, buffer_frames)) != buffer_frames) {
        fprintf (stderr, "read from audio interface failed (%s)\n",
                err, snd_strerror (err));
        exit (1);
        }
        fprintf(stdout, "read %d done\n", i);
    }

    free(buffer);

    fprintf(stdout, "buffer freed\n");

    snd_pcm_close (capture_handle);
    fprintf(stdout, "audio interface closed\n");

    exit (0);
  }

Normal PCM, APLAY, ARECORD, AMIXER utils
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. code-block:: bash

  # amixer -c 0 cset name="Sndout Open" 8
  # amixer -c 0 cset name="Sndout Connect" 8,1,0
  // 0 is port number.
  # arecord -D hw:0,10 -c 2 -f S32_LE -r 48000 -d 10 -v /tmp/cap.pcm

WISA, ALSA API
^^^^^^^^^^^^^^

.. code-block:: c

  #include <stdio.h>
  #include <stdlib.h>
  #include <alsa/asoundlib.h>

  main (int argc, char *argv[])
  {
    int i;
    int err;
    char *buffer;
    int buffer_frames = 128;
    unsigned int rate = 48000;
    snd_pcm_t *capture_handle;
    snd_pcm_hw_params_t *hw_params;
      snd_pcm_format_t format = SND_PCM_FORMAT_S16_LE;

    if ((err = snd_pcm_open (&capture_handle, argv[1], SND_PCM_STREAM_CAPTURE, 0)) < 0) {
      fprintf (stderr, "cannot open audio device %s (%s)\n",
               argv[1],
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "audio interface opened\n");

    if ((err = snd_pcm_hw_params_malloc (&hw_params)) < 0) {
      fprintf (stderr, "cannot allocate hardware parameter structure (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "hw_params allocated\n");

    if ((err = snd_pcm_hw_params_any (capture_handle, hw_params)) < 0) {
      fprintf (stderr, "cannot initialize hardware parameter structure (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "hw_params initialized\n");

    if ((err = snd_pcm_hw_params_set_access (capture_handle, hw_params, SND_PCM_ACCESS_RW_INTERLEAVED)) < 0) {
      fprintf (stderr, "cannot set access type (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "hw_params access setted\n");

    if ((err = snd_pcm_hw_params_set_format (capture_handle, hw_params, format)) < 0) {
      fprintf (stderr, "cannot set sample format (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "hw_params format setted\n");

    if ((err = snd_pcm_hw_params_set_rate_near (capture_handle, hw_params, &rate, 0)) < 0) {
      fprintf (stderr, "cannot set sample rate (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "hw_params rate setted\n");

    /* channel should be set to 6 */
    if ((err = snd_pcm_hw_params_set_channels (capture_handle, hw_params, 6)) < 0) {
      fprintf (stderr, "cannot set channel count (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "hw_params channels setted\n");

    if ((err = snd_pcm_hw_params (capture_handle, hw_params)) < 0) {
      fprintf (stderr, "cannot set parameters (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "hw_params setted\n");

    snd_pcm_hw_params_free (hw_params);

    fprintf(stdout, "hw_params freed\n");

    if ((err = snd_pcm_prepare (capture_handle)) < 0) {
      fprintf (stderr, "cannot prepare audio interface for use (%s)\n",
               snd_strerror (err));
      exit (1);
    }

    fprintf(stdout, "audio interface prepared\n");

    buffer = malloc(128 * snd_pcm_format_width(format) / 8 * 2);

    fprintf(stdout, "buffer allocated\n");

      while ( thread flag )
      {
          snd_pcm_readi(pcm , buffer , sz);

          if(snd_pcm_avail(pcm) > 0) continue;
          while(snd_pcm_wait(pcm, 10) == 0)
          {
              if(thread flag == false) break;
          }
      }

    free(buffer);

    fprintf(stdout, "buffer freed\n");

    snd_pcm_close (capture_handle);
    fprintf(stdout, "audio interface closed\n");

    exit (0);
  }

WISA, APLAY, ARECORD, AMIXER utils
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. code-block:: bash

  # amixer -c 0 cset name="Sndout Open" 0x40
  # amixer -c 0 cset name="Sndout Connect" 0x40,1,0
  // 0 is port number.
  # arecord -D hw:0,10 -c 6 -f S32_LE -r 48000 -d 10 -v /tmp/wisa.pcm