AENC Status
===========

.. seealso::

  :doc:`/alsa/aenc`

History
-------

======= ========== =================== =======
Version Date       Changed by          Comment
======= ========== =================== =======
1.0.1   2019-06-21 hwachin.lee@lge.com driver status path change to /proc/lgtv-driver/audio/aenc
1.0.0   2019-06-21 hwachin.lee@lge.com initial update
======= ========== =================== =======

Rules of description display
----------------------------

In case of idle status, no need to display for other values.

Driver Status Path
^^^^^^^^^^^^^^^^^^

/proc/lgtv-driver/audio/aenc

Device Status
^^^^^^^^^^^^^

status
  idle / playing

pts
  value of current encoding ES ( hex )

decoder index
  current connected decoder index

volume gain (dB)
  currently encoding volume gain

format
  encoding format ( AAC / MP3 / PCM )

bitrate
  encoding bitrate ( 128k / 192k / etc )

Example
-------

.. code-block:: bash

  $ cat /proc/lgtv-driver/audio/aenc

  status : playing
  pts : 0x11706644
  decoder index : 1
  volume gain : 0 dB
  format : AAC
  bitrate : 128k