.. _soundengine-common-doc:

SoundEngine Common
==================

History
--------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.2   2022-12-15 kwangshik.kim@lge.com add soundengine and sound output combiantion description
1.0.1   2020-08-21 kwangshik.kim@lge.com Add description in Sound Engine Mode/DownMix
1.0.0   2020-07-08 kwangshik.kim@lge.com create soundengine common guide
======= ========== ===================== =======

Overview
--------

.. role:: raw-html(raw)
    :format: html

.. image:: img/audio-overview.png
  :width: 100%
  :alt: ADEC Overview

Description
^^^^^^^^^^^

In TV Service Middleware, Sound Engine maps sound function UI function and
Sound Engine Driver's block function according to UI Scenario.

see also :ref:`lgse-doc`, :ref:`dap-doc`

.. warning::

  * ``alsa-ext-soundengine-common.h`` is used.

Definitions
^^^^^^^^^^^

Sound Engine Mode
  According to Middleware scenario, one of Sound Engine module (LGSE, DAP, etc) is selected.
  This API is called with :type:`lgse_index_ouptut_t`

Sound Engine Init
  To prepare which Sound Engine Mode will be used, Middleware calls Sound Engine Init API at the initialization.

Sound Engine Index of Output
  Sound Engine can be applied to a combination of sound output, such as TV Spaker, HDMI ARC, Bluetooth(BT) and etc.
  To set Sound Engine Parameters to a specific sound output, pre-defined index is used.

(Examples of possible sound output combinations where sound is out through Sound Engine)

  Table showing relation between :type:`lgse_index_ouptut_t` and :type:`common_output_ext_type_t` :raw-html:`<br />`
  :c:macro:`LGSE_SET_SE_INDEX_MATCHED_OUTPUT` would be called to match sound output and sound engine index clearly

+-----------------------------------+-------------------------------------+
| Connected Sound Output            | Matched Sound Engine Index          |
+===================================+=====================================+
| COMMON_SPK                        | LGSE_SPK                            |
+-----------------------------------+-------------------------------------+
| COMMON_SE_BT                      | LGSE_BT                             |
+-----------------------------------+-------------------------------------+
| COMMON_SE_ARC                     | LGSE_ARC                            |
+-----------------------------------+-------------------------------------+
| - COMMON_SPK                      | - LGSE_SPK_BTSUR                    |
| - COMMON_SE_BT_SUR                | - LGSE_BT_BTSUR                     |
+-----------------------------------+-------------------------------------+
| - COMMON_SPK                      | - LGSE_SPK                          |
| - COMMON_ARC                      | -                                   |
+-----------------------------------+-------------------------------------+

  Examples :raw-html:`<br />`
  1) if only `COMMON_SPK` is connected for sound output, index `LGSE_SPK` is connected to sound output `COMMON_SPK` :raw-html:`<br />`
  2) if `COMMON_SPK` and `COMMON_SE_BT_SUR` are connected for sound output, index `LGSE_SPK_BTSUR` is connected to sound output `COMMON_SPK` and index `LGSE_BT_BTSUR` is connected to sound output `COMMON_SE_BT_SUR` :raw-html:`<br />`
  3) if `COMMON_SPK` and `COMMON_ARC` are connected for sound output, index `LGSE_SPK_ARC` or index `LGSE_SPK` can be connected to sound output `COMMON_SPK` either :raw-html:`<br />`
     it would be determined by :c:macro:`LGSE_SET_SE_INDEX_MATCHED_OUTPUT` function

Sound Engine DownMix
  According to Middleware scenario, multi channel input can be downmixed by Sound Engine or Decoder.
  This API is called with :type:`lgse_index_ouptut_t`

Constraints
^^^^^^^^^^^

Mutax Lock
""""""""""

All Sound Engine Middleware operations can be performed with the following
functions after a function is executed with a 1-lock structure.

If there is no return from the driver, there is a possibility of lock up.
Therefore, the driver (HAL function) must pass the control right after execution.

Remark
""""""

Data Types
----------

* :type:`lgse_se_init_ext_type_t`
* :type:`lgse_se_mode_ext_type_t`
* :type:`lgse_index_ouptut_t`

Function Calls
--------------

* Priority 3

  * :c:macro:`LGSE_SOUNDENGINE_INIT`
  * :c:macro:`LGSE_SOUNDENGINE_MODE`
  * :c:macro:`LGSE_INDEX_OUTPUT_CAPABILITY`
  * :c:macro:`LGSE_DOWNMIX`
  * :c:macro:`LGSE_SE_INDEX_MATCHED_OUTPUT`
