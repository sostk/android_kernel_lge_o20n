Driver Reservation
==================

History
--------

======= ========== ============== =======
Version Date       Changed by     Comment
======= ========== ============== =======
0.1     2019-05-03 dy.jin@lge.com Initial release
======= ========== ============== =======

Overview
--------

LGTV defines the v4l2 minor number and driver path as follows.

Reservation for vendor
^^^^^^^^^^^^^^^^^^^^^^

Minor number 240-249 for v4l2 driver is reserved for vendor. If vendor needs
v4l2 driver, they can use these minor number for their own purpose.

Data Types
----------

* :c:macro:`V4L2_EXT_DEV_NO_ATV`
* :c:macro:`V4L2_EXT_DEV_NO_AV`
* :c:macro:`V4L2_EXT_DEV_NO_ADC`
* :c:macro:`V4L2_EXT_DEV_NO_HDMI`
* :c:macro:`V4L2_EXT_DEV_NO_EARC`
* :c:macro:`V4L2_EXT_DEV_NO_VDEC`
* :c:macro:`V4L2_EXT_DEV_NO_VDOGAV`
* :c:macro:`V4L2_EXT_DEV_NO_VDO0`
* :c:macro:`V4L2_EXT_DEV_NO_VDO1`
* :c:macro:`V4L2_EXT_DEV_NO_SCALER0`
* :c:macro:`V4L2_EXT_DEV_NO_SCALER1`
* :c:macro:`V4L2_EXT_DEV_NO_SCALER2`
* :c:macro:`V4L2_EXT_DEV_NO_SCALER3`
* :c:macro:`V4L2_EXT_DEV_NO_BACKEND`
* :c:macro:`V4L2_EXT_DEV_NO_PQ`
* :c:macro:`V4L2_EXT_DEV_NO_CAPTURE`
* :c:macro:`V4L2_EXT_DEV_NO_GPSCALER`
* :c:macro:`V4L2_EXT_DEV_NO_VBI`
* :c:macro:`V4L2_EXT_DEV_PATH_ATV`
* :c:macro:`V4L2_EXT_DEV_PATH_AV`
* :c:macro:`V4L2_EXT_DEV_PATH_ADC`
* :c:macro:`V4L2_EXT_DEV_PATH_HDMI`
* :c:macro:`V4L2_EXT_DEV_PATH_VDEC`
* :c:macro:`V4L2_EXT_DEV_PATH_VDOGAV`
* :c:macro:`V4L2_EXT_DEV_PATH_VDO0`
* :c:macro:`V4L2_EXT_DEV_PATH_VDO1`
* :c:macro:`V4L2_EXT_DEV_PATH_SCALER0`
* :c:macro:`V4L2_EXT_DEV_PATH_SCALER1`
* :c:macro:`V4L2_EXT_DEV_PATH_SCALER2`
* :c:macro:`V4L2_EXT_DEV_PATH_SCALER3`
* :c:macro:`V4L2_EXT_DEV_PATH_BACKEND`
* :c:macro:`V4L2_EXT_DEV_PATH_PQ`
* :c:macro:`V4L2_EXT_DEV_PATH_CAPTURE`
* :c:macro:`V4L2_EXT_DEV_PATH_GPSCALER`
* :c:macro:`V4L2_EXT_DEV_PATH_VBI`
* :c:macro:`V4L2_EXT_DEV_PATH_EARC`

Function Calls
--------------

* no function calls