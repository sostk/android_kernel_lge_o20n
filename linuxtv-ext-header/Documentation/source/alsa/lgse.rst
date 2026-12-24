.. _lgse-doc:

LGSE
========

History
--------

======= ========== ===================== =======
Version Date       Changed by            Comment
======= ========== ===================== =======
1.0.0   2020-07-07 kwangshik.kim@lge.com create lgse guide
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

The User Volume is also controlled by the Sound Engine. (SW Volume)

see also :ref:`soundengine-common-doc`, :ref:`dap-doc`

.. warning::

  * You should use ``alsa-ext-lgse.h``.
  * All LGSE APIs can be called, but only supported APIs work.
  * To call supported APIs, snd_hctl_find_elem() is used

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

SXP
  Surround effect Block

PEQ
  Parametric EQ, SoundMode or UserEQ mapping EQ Block

Magic Space Sound
  EQ for spatial acoustic correction, 10 band EQ, independent operation with
  existing PEQ

Input Check
  This is not a user-related function, but a function for checking whether
  there is an audio signal in production

MODE FLAG
  Flag set by HAL_AUDIO_LGSE_SetMode, which turns the Sound Engine Block
  on and off

  Turns Block on / off by bit setting.

Functions for Multi Channel
  some functions are for multi channel Input (e.g. LGSE_XXX_FNXXX_1 or
  LGSE_XXX_FNXXX_2)

  These functions will be applied when number of input channels are lager than
  two (e.g. 6 for 5.1Ch)

  Otherwise, LGSE_XXX_FNXXX function will be applied for two channels.

  The number of Input channels should be detected internally in driver.

  The relation of The number of Input channels and the function name is
  described in each API description

Constraints
^^^^^^^^^^^

Worst Case
""""""""""

Worst Case does not turn on all functions of the Sound Engine Block,
but it is based on cases that require maximum performance according to
the Sound Engine UI behavior scenarios set every year.

2016 worst case: 0x1409cac7 (MODE FLAG) - Operation amount 182Mhz

Parameter setting according to branch structure
"""""""""""""""""""""""""""""""""""""""""""""""

The current branch structure is divided into Inch, Tool, Home / Store, and Extra
(User Defined) such as AMP and Orientation.

The Max number of each branch is 32 (use a bit of 32-bit unsigned int)

bit flag operation, one parameter set can be used in several models.

In LGSE function of HAL, the function receiving the parameter can be changed
according to various conditions such as product orientation and model. However,
the number of parameters is set according to the specified Spec.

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

Function Calls
--------------

* Priority 3

  * :c:macro:`LGSE_VERSION`
  * :c:macro:`LGSE_MODE`
  * :c:macro:`LGSE_INIT_MAIN`
  * :c:macro:`LGSE_VAR_MAIN`
  * :c:macro:`LGSE_INIT_FN000`
  * :c:macro:`LGSE_VAR_FN000`
  * :c:macro:`LGSE_INIT_FN001`
  * :c:macro:`LGSE_VAR_FN001`
  * :c:macro:`LGSE_INIT_FN002`
  * :c:macro:`LGSE_VAR_FN002`
  * :c:macro:`LGSE_VAR_FN004`
  * :c:macro:`LGSE_VAR_FN005`
  * :c:macro:`LGSE_INIT_FN008`
  * :c:macro:`LGSE_VAR_FN008`
  * :c:macro:`LGSE_INIT_FN009`
  * :c:macro:`LGSE_VAR_FN009`
  * :c:macro:`LGSE_INIT_FN010`
  * :c:macro:`LGSE_VAR_FN010`
  * :c:macro:`LGSE_OUT_FN010`
  * :c:macro:`LGSE_INIT_FN014`
  * :c:macro:`LGSE_VAR_FN014`
  * :c:macro:`LGSE_OUT_FN014`
  * :c:macro:`LGSE_INIT_FN016`
  * :c:macro:`LGSE_VAR_FN016`
  * :c:macro:`LGSE_VAR_FN017`
  * :c:macro:`LGSE_INIT_FN019`
  * :c:macro:`LGSE_VAR_FN019`
  * :c:macro:`LGSE_INIT_FN022`
  * :c:macro:`LGSE_VAR_FN022`
  * :c:macro:`LGSE_INIT_FN023`
  * :c:macro:`LGSE_INIT_FN024`
  * :c:macro:`LGSE_VAR_FN026`
  * :c:macro:`LGSE_VAR_FN028`
  * :c:macro:`LGSE_VAR_FN029`
  * :c:macro:`LGSE_INIT_FN030`
  * :c:macro:`LGSE_VAR_FN030`
  * :c:macro:`LGSE_OUT_FN030`
  * :c:macro:`LGSE_VAR_FN031`
  * :c:macro:`LGSE_VAR_FN032`

  * :c:macro:`LGSE_VAR_FN000_1`
  * :c:macro:`LGSE_VAR_FN002_1`
  * :c:macro:`LGSE_VAR_FN004_1`
  * :c:macro:`LGSE_VAR_FN008_1`
  * :c:macro:`LGSE_VAR_FN017_2`
  * :c:macro:`LGSE_VAR_FN017_3`
  * :c:macro:`LGSE_VAR_FN019_1`
  * :c:macro:`LGSE_VAR_FN022_1`
  * :c:macro:`LGSE_VAR_FN022_2`
  * :c:macro:`LGSE_INIT_FN030_1`
  * :c:macro:`LGSE_VAR_FN030_1`
