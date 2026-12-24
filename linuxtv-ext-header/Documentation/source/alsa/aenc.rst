AENC
====

.. seealso::

  :doc:`/status-files/aenc-status`

History
-------

======= ========== =================== =======
Version Date       Changed by          Comment
======= ========== =================== =======
2.0.2   2019-05-16 hwachin.lee@lge.com 0 db is 0x800000 for setting encoding volume.
2.0.1   2019-04-30 hwachin.lee@lge.com SND_CTL_ELEM_IFACE_PCM -> SND_CTL_ELEM_IFACE_MIXER
2.0.0   .          hwachin.lee@lge.com support PCM read
1.0.2   2019-04-08 hwachin.lee@lge.com Modify example code(hw0 → hw:0, hw0:11 → hw:0.11). Add pcm prepare function
1.0.1   2019-03-04 hwachin.lee@lge.com Modify snd_hctl_open. example hw0:11 → hw0
1.0.0   2019-02-19 hwachin.lee@lge.com Firset release
0.0.1   .          hwachin.lee@lge.com Initial update
======= ========== =================== =======

Overview
--------

* This document describes AENC Linux standard device driver interface which is based on ALSA.
* This document does not include PVR domain background.

.. _snd_pcm_open(): https://www.alsa-project.org/alsa-doc/alsa-lib/group___p_c_m.html#ga8340c7dc0ac37f37afe5e7c21d6c528b
.. _snd_pcm_readi(): https://www.alsa-project.org/alsa-doc/alsa-lib/group___p_c_m.html#ga4c2c7bd26cf221268d59dc3bbeb9c048
.. _snd_pcm_close(): https://www.alsa-project.org/alsa-doc/alsa-lib/group___p_c_m.html#ga042aba7262a4cbb4d444b6fc08cb7124
.. _snd_pcm_start(): https://www.alsa-project.org/alsa-doc/alsa-lib/group___p_c_m.html#ga6bdb88b68a9d9e66015d770f600c6aea
.. _snd_pcm_drop(): https://www.alsa-project.org/alsa-doc/alsa-lib/group___p_c_m.html#ga7000ca6010a1a2739daddff8e2fbb440

Describes brief role for each interface.

Interface
^^^^^^^^^

`snd_pcm_open()`_
  stream will be set as SND_PCM_STREAM_CAPTURE.

`snd_pcm_close()`_
  *TODO*

`snd_pcm_start()`_
  *TODO*

`snd_pcm_drop()`_
  *TODO*

`snd_pcm_readi()`_
  buffs should include data ptr and pts. It should be passed as frame unit.

KControl Aenc Info
  decoder Index, encoding codec, bitrate. It should be called before snd_pcm_open.

KControl Aenc Volume
  setting volume level

KControl Aenc PTS
  It is only for pcm read. read current pts.

Data Types
----------

* :class:`aenc_data_t`

* :enum:`aenc_encoding_format_t`
* :enum:`aenc_bitrate_t`

Function Calls
--------------

.. cpp:function:: int snd_pcm_open(snd_pcm_t **pcmp, const char *name, snd_pcm_stream_t stream, int mode)

  PCM device open to read encoded pcm data. See `snd_pcm_open()`_.

  return
    0 on success otherwise a negative error code.

  pcmp
    Returned PCM handle.

  name
    ASCII identifier of the PCM handle. LG will set it as "hw0:11".

  stream
    Wanted stream. should be set as SND_PCM_STREAM_CAPTURE.

  mode
    Open mode.

.. cpp:function:: int snd_pcm_close(snd_pcm_t *pcm)

  *TODO*

.. cpp:function:: int snd_pcm_start(snd_pcm_t *pcm)

  *TODO*

.. cpp:function:: int snd_pcm_drop(snd_pcm_t *pcm)

  *TODO*

.. cpp:function:: snd_pcm_sframes_t snd_pcm_readi(snd_pcm_t *pcm, void *buffer, snd_pcm_uframes_t size)

  *TODO*

.. cpp:function:: snd_pcm_sframes_t snd_pcm_avail(snd_pcm_t *pcm)

  *TODO*

.. cpp:function:: int snd_pcm_wait(snd_pcm_t *pcm, int timeout)

  *TODO*

.. c:macro:: KControl

  *TODO*

Example
-------

Psudo Code - AAC read
^^^^^^^^^^^^^^^^^^^^^

.. code-block:: cpp
  :linenos:

  snd_hctl_t *pmHctl = null;
  int ret = snd_hctl_open(&pmHctl, "hw:0", 0);
  ret = snd_hctl_load(pmHctl);

  snd_ctl_elem_id_t    *pmId      = nullptr;
  snd_ctl_elem_value_t *pmControl = nullptr;
  snd_hctl_elem_t      *pmElem    = nullptr;

  snd_ctl_elem_id_alloca        (&pmId);
  snd_ctl_elem_id_set_interface (pmId, SND_CTL_ELEM_IFACE_MIXER);
  snd_ctl_elem_id_set_name      (pmId,  "Aenc Info");

  pmElem = snd_hctl_find_elem(pmHctl, pmId);

  snd_ctl_elem_value_alloca     (&pmControl);
  snd_ctl_elem_value_set_integer(pmControl, 0, 0);               // decoder index
  snd_ctl_elem_value_set_integer(pmControl, 1, AENC_ENCODE_AAC); // codec
  snd_ctl_elem_value_set_integer(pmControl, 2, AENC_BIT_128K);   // bitrate
  snd_hctl_elem_write           (pmElem, pmControl);

  snd_ctl_elem_id_set_name(pmId,  "Aenc Volume");
  pmElem = snd_hctl_find_elem(pmHctl, pmId);
  snd_ctl_elem_value_set_integer(pmControl, 0, 0x800000); // volume setting
  snd_hctl_elem_write(pmElem, pmControl);

  snd_pcm_t *pcm;
  ret = snd_pcm_open(&pcm, "hw:0,11", SND_PCM_STREAM_CAPTURE, 0);
  ret = snd_pcm_prepare(pcm);
  ret = snd_pcm_start(pcm);

  while ( thread flag ) {
    snd_pcm_readi(pcm , buffer , sz);
    if (buffer->dataLen) {
      Take Buffer data;
    }

    if (snd_pcm_avail(pcm) > 0) {
      continue;
    }
    while (snd_pcm_wait(pcm, 10) == 0) {
      if(thread flag == false) break;
    }
  }

  snd_pcm_drop (pcm);
  snd_pcm_close(pcm);

  snd_hctl_free (pmHctl);
  snd_hctl_close(pmHctl);

PCM Read
^^^^^^^^

.. code-block:: cpp
  :linenos:

  snd_hctl_t *pmHctl = null;
  int ret = snd_hctl_open(&pmHctl, "hw:0", 0);
  ret = snd_hctl_load(pmHctl);

  snd_ctl_elem_id_t    *pmId      = nullptr;
  snd_ctl_elem_value_t *pmControl = nullptr;
  snd_hctl_elem_t      *pmElem    = nullptr;

  snd_ctl_elem_id_alloca        (&pmId);
  snd_ctl_elem_id_set_interface (pmId, SND_CTL_ELEM_IFACE_PCM);
  snd_ctl_elem_id_set_name      (pmId,  "Aenc Info");

  pmElem = snd_hctl_find_elem(pmHctl, pmId);

  snd_ctl_elem_value_alloca     (&pmControl);
  snd_ctl_elem_value_set_integer(pmControl, 0, 0);               // decoder index
  snd_ctl_elem_value_set_integer(pmControl, 1, AENC_ENCODE_PCM); // codec
  snd_hctl_elem_write           (pmElem, pmControl);

  snd_ctl_elem_id_set_name      (pmId,  "Aenc Volume");

  pmElem = snd_hctl_find_elem(pmHctl, pmId);
  snd_ctl_elem_value_set_integer(pmControl, 0, 0x800000); // volume setting
  snd_hctl_elem_write           (pmElem, pmControl);

  snd_pcm_t *pcm;
  snd_pcm_hw_params_t *hwParam;
  ret = snd_pcm_open(&pcm, "hw:0,11", SND_PCM_STREAM_CAPTURE, 0);
  snd_pcm_hw_params_malloc       (&hwParam);
  snd_pcm_hw_params_any          (pcm, hwParam);
  snd_pcm_hw_params_set_access   (pcm, hwParam, SND_PCM_ACCESS_RW_INTERLEAVED);
  snd_pcm_hw_params_set_format   (pcm, hwParam, mFormat);
  snd_pcm_hw_params_set_rate_near(pcm, hwParam, 48000, 0);
  snd_pcm_hw_params_set_channels (pcm, hwParam, 2);
  snd_pcm_hw_params              (pcm, hwParam);
  snd_pcm_hw_params_free         (hwParam);
  snd_pcm_prepare                (pcm);

  // Read PTS
  snd_ctl_elem_id_set_name(pmId,  "Aenc PTS");
  snd_hctl_elem_read      (pmElem, pmControl);
  long long currentPTS = snd_ctl_elem_value_get_integer64(pmControl, 0);
  snd_ctl_elem_value_free(pmControl);
  buffer = malloc(128 * snd_pcm_format_width(format) / 8 * 2);

  for (i = 0; i < 10; ++i) {
    if ((err = snd_pcm_readi(capture_handle, buffer, buffer_frames)) != buffer_frames) {
      exit (1);
    }
  }
  free(buffer);

  snd_pcm_close(capture_handle);

  snd_hctl_free (pmHctl);
  snd_hctl_close(pmHctl);