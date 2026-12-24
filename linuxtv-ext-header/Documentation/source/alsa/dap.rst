.. _dap-doc:

DAP
========

History
--------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.0   2020-07-08 kwangshik.kim@lge.com create dap guide
======= ========== ===================== =======

Overview
--------

.. image:: img/audio-overview.png
  :width: 100%
  :alt: ADEC Overview

Description
^^^^^^^^^^^

In TV Service Middleware, Sound Engine maps sound function UI function and
Sound Engine Driver's block function according to UI Scenario.

DAP is abbreviation for Dolby Audio Post-processing
As :ref:`lgse-doc`., it is used to apply various sound effect for user

see also :ref:`soundengine-common-doc`, :ref:`lgse-doc`

:file:`alsa-ext-dap.h` is used.

Definitions
^^^^^^^^^^^

Sound Engine API
  Sound Engine Block Control implemented in SoC Driver and Parameter delivered
  Interface functions

Sound Engine (UI operation) Scenario
  UI operation and Sound Engine Block mapping table
  The worst case can be verified by listing the numbers in all cases.

Sound Engine Parameter
  A set of tuning values that can precisely tune each Sound Effect in the
  Sound Engine.

  SE Middleware provides a branch structure for tuning parameters for TOOL,
  INCH, AMP, REGION, etc.

GEQ (Graphical Equalization)
  Same functionality of LGSE Parametric EQ, SoundMode or UserEQ mapping EQ Block

Magic Space Sound (MSS)
  EQ for spatial acoustic correction, 10 band EQ, independent operation with
  existing PEQ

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

* :type:`lgse_dap_surround_virtualizer_mode_t`
* :type:`lgse_dap_perceptual_height_filter_mode_ext_type_t`
* :type:`lgse_dap_virtual_bass_mode_ext_type_t`
* :type:`lgse_dap_regulator_mode_ext_type_t`

Function Calls
--------------

* Priority 4

  * :c:macro:`LGSE_DAP_SURROUNDVIRTUALIZERMODE`
  * :c:macro:`LGSE_DAP_DIALOGUEENHANCER`
  * :c:macro:`LGSE_DAP_VOLUMELEVELER`
  * :c:macro:`LGSE_DAP_VOLUMEMODELER`
  * :c:macro:`LGSE_DAP_VOLUMEMAXIMIZER`
  * :c:macro:`LGSE_DAP_OPTIMIZER`
  * :c:macro:`LGSE_DAP_PROCESSOPTIMIZER`
  * :c:macro:`LGSE_DAP_SURROUNDDECODER`
  * :c:macro:`LGSE_DAP_SURROUNDCOMPRESSOR`
  * :c:macro:`LGSE_DAP_VIRTUALIZERSPEAKERANGLE`
  * :c:macro:`LGSE_DAP_INTELLIGENCEEQ`
  * :c:macro:`LGSE_DAP_MEIDAINTELLIGENCE`
  * :c:macro:`LGSE_DAP_GRAPHICALEQ`
  * :c:macro:`LGSE_DAP_PERCEPTUALHEIGHTFILTER`
  * :c:macro:`LGSE_DAP_BASSENHANCER`
  * :c:macro:`LGSE_DAP_BASSEXTRACTION`
  * :c:macro:`LGSE_DAP_VIRTUALBASS`
  * :c:macro:`LGSE_DAP_REGULATOR`
