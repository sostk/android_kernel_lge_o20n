ALSA
====

.. toctree::
  :maxdepth: 1
  :glob:

  alsa/*

======== ==========
Priority Definition
======== ==========
1        Minimum APIs for DTV Audio
2        Minimum APIs for ATV/AV/HDMI
3        APIs for Basic function
         (Sound Engine, HW Setting, Delay 등)
4        APIs for Advanced function
         (ATMOS Detect, Multiview etc)
======== ==========

.. important::
  1. Value type should be ``int`` (default)

  .. figure:: alsa/img/alsa_struct-snd_ctl_elem_value.png
    :scale: 100%

  2. param[in] is put parameter and param[out] is get parameter.

  3. Whole functions should be excuted in 10 ms.
