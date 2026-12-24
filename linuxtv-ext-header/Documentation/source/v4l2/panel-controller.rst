Panel controller
================

.. seealso::

  :doc:`/status-files/vbe-status`

History
--------

.. _sungjun.gi: sungjun.gi@lge.com

History
-------

======= ========== ================= =======
Version Date       Changed by        Comment
======= ========== ================= =======
1.4     2020-02-25 sungjun.gi_ Merge implementation guide from old guid
0.0.0   ...        ...               ...
======= ========== ================= =======

Overview
--------

PanelController manages the display output of LED model.

Overview
^^^^^^^^

renderer/ src_export_pane/ dil folder structure applied in webOS4.0

Scope
^^^^^

The PanelController module is a module that controls the panel-dependent parts, and the main features are as follows.

* Panel power sequence control
* Panel timing, PWM, Spread Spectrum, PMIC, M+ related HW setting table management
* Panel information get/set

Data Types
----------

* Standard V4L2

  * :c:type:`v4l-dvb-apis:v4l2_control`

    * :c:func:`v4l-dvb-apis:VIDIOC_S_CTRL`
    * :c:func:`v4l-dvb-apis:VIDIOC_G_CTRL`

  * :c:type:`v4l-dvb-apis:v4l2_ext_controls`

    * :c:func:`v4l-dvb-apis:VIDIOC_S_EXT_CTRLS`
    * :c:func:`v4l-dvb-apis:VIDIOC_G_EXT_CTRLS`


Function Calls
--------------

* :ref:`v4l2-open`
* :ref:`v4l2-close`
* :c:macro:`V4L2_CID_EXT_VBE_INIT`
* :c:macro:`V4L2_CID_EXT_VBE_RESUME`
* :c:macro:`V4L2_CID_EXT_VBE_DISPLAYOUTPUT`
* :c:macro:`V4L2_CID_EXT_VBE_MUTE`
* :c:macro:`V4L2_CID_EXT_VBE_SSC`
* :c:macro:`V4L2_CID_EXT_VBE_MIRROR`
* :c:macro:`V4L2_CID_EXT_VBE_MPLUS_BOEBYPASS`
* :c:macro:`V4L2_CID_EXT_VBE_MPLUS_MODE`
* :c:macro:`V4L2_CID_EXT_VBE_DGA4CH`
* :c:macro:`V4L2_CID_EXT_VBE_MPLUS_PARAM`
* :c:macro:`V4L2_CID_EXT_VBE_INNER_PATTERN`
* :c:macro:`V4L2_CID_EXT_VBE_TSCIC`
* :c:macro:`V4L2_CID_EXT_VBE_EPI_SCRAMBLE`
* :c:macro:`V4L2_CID_EXT_VBE_EPI_10BIT`
* :c:macro:`V4L2_CID_EXT_VBE_MPLUS_DATA`
* :c:macro:`V4L2_CID_EXT_VBE_PWM_INIT`
* :c:macro:`V4L2_CID_EXT_VBE_PWM_PARAM`
* :c:macro:`V4L2_CID_EXT_VBE_PWM_APPLY_PARAM`
* :c:macro:`V4L2_CID_EXT_VBE_PWM_SET_DUTY`
* :c:macro:`V4L2_CID_EXT_VBE_VCOM_PAT_CTRL`
* :c:macro:`V4L2_CID_EXT_VBE_VCOM_PAT_DRAW`
* :c:macro:`V4L2_CID_EXT_VBE_CPC`
* :c:macro:`V4L2_CID_EXT_VBE_ORBIT`
* :c:macro:`V4L2_CID_EXT_VBE_LSR`
* :c:macro:`V4L2_CID_EXT_VBE_GSR`
* :c:macro:`V4L2_CID_EXT_VBE_OSD_GAIN`
* :c:macro:`V4L2_CID_EXT_VBE_ALPHA_OSD`
* :c:macro:`V4L2_CID_EXT_VBE_GSR_STATUS`
* :c:macro:`V4L2_CID_EXT_VBE_LOCK_STATUS`
* :c:macro:`V4L2_CID_EXT_VBE_DEMURA`
* :c:macro:`V4L2_CID_EXT_VBE_PCLRC`
* :c:macro:`V4L2_CID_EXT_VBE_OUTPUT_BYPASS`
* :c:macro:`V4L2_CID_EXT_VBE_GSR_STRESS_COUNT`
