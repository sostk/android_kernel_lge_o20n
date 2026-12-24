ADC
===

.. seealso::

  :doc:`/status-files/external-input-status`

History
--------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.2   2019-06-11 kenneth0.park@lge.com Fix Description for ADC Disconnect
1.0.1   2019.06.05 kenneth0.park@lge.com Fix Pseudo Code and description
1.0.0   2019.06.04 kenneth0.park@lge.com ALSA ADC Official I/G
0.0.0   2019.05.31 kenneth0.park@lge.com Create See TV ALSA Implementation Guide See TV ALSA I/G first written
======= ========== ===================== =======

Overview
--------

.. image:: img/audio-overview.png
  :width: 100%
  :alt: ADEC Overview

The Variable type used in Kcontrol is always ``int``.

Data Types
----------

* No Datatypes

Function Calls
--------------

* Priority 2

  * :c:macro:`ADC_OPEN`
  * :c:macro:`ADC_CLOSE`
  * :c:macro:`ADC_CONNECT`
  * :c:macro:`ADC_DISCONNECT`