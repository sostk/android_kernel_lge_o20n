HDMI
====

History
--------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.1   2019-01-28 kenneth0.park@lge.com value.enumerated.item -> value.integer.value
1.0.0   ...        ...                   ...
0.0.0   ...        ...                   ...
======= ========== ===================== =======

Overview
--------

.. image:: img/audio-overview.png
  :width: 100%
  :alt: ADEC Overview

The variable type used in Kcontrol is always ``int``.

The part that transmits the information obtained from the HDMI driver using
ALSA's Kcontrol.

Data Types
----------

* :type:`ahdmi_type_ext_type_t`
* :type:`ahdmi_copyprotection_ext_type_t`

Function Calls
--------------

* Priority 2

  * :c:macro:`AHDMI_PORT0_AUDIOMODE`
  * :c:macro:`AHDMI_PORT1_AUDIOMODE`
  * :c:macro:`AHDMI_PORT2_AUDIOMODE`
  * :c:macro:`AHDMI_PORT3_AUDIOMODE`

* Priority 4
  * :c:macro:`AHDMI_PORT0_COPYPROTECTIONINFO`
  * :c:macro:`AHDMI_PORT1_COPYPROTECTIONINFO`
  * :c:macro:`AHDMI_PORT2_COPYPROTECTIONINFO`
  * :c:macro:`AHDMI_PORT3_COPYPROTECTIONINFO`