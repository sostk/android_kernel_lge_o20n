PQ
==

.. seealso::

  :doc:`/status-files/pq-status`

History
--------
.. _woojoong.kim: woojoong.kim@lge.com
.. _hyeonseok8695.lee: hyeonseok8695.lee@lge.com
.. _youngin.choi: youngin.choi@lge.com

======= ========== ==================== =======
Version Date       Changed by           Comment
======= ========== ==================== =======
1.2.8   2021-04-29 `youngin.choi`_      add V4L2_CID_EXT_VPQ_VIDEO_PATTERN_INFO
1.2.7   2020-08-26 `woojoong.kim`_      Add V4L2_CID_EXT_VPQ_DB_DATA
1.2.6   2020-08-14 `hyeonseok8695.lee`_ modify extra inner pattern's MAX_EXT_PATTERN_WINBOX and dolby sw version doc
1.2.5   2020-06-30 `youngin.choi`_      add V4L2 CID for aipq(V4L2_CID_EXT_AIPQ_SQM_MODE, V4L2_CID_EXT_AIPQ_SR_MODE)
1.2.4   2020-06-01 `woojoong.kim`_      add V4L2 CID for video latency(V4L2_CID_EXT_VPQ_VIDEO_LATENCY)
1.2.3   2019-10-01 `hyeonseok8695.lee`_ VPQ Set Dolby GD Delay - Add 100, 120 frame rate for Dolby HFR ready
0.0.0   \...       \...                 \...
======= ========== ==================== =======

Overview
--------

It is the function for Video Picture Quality module.

Data Types
----------

* Standard V4L2

  * :c:type:`v4l-dvb-apis:v4l2_control`

    * :c:func:`v4l-dvb-apis:VIDIOC_S_CTRL`
    * :c:func:`v4l-dvb-apis:VIDIOC_G_CTRL`

  * :c:type:`v4l-dvb-apis:v4l2_ext_controls`

    * :c:func:`v4l-dvb-apis:VIDIOC_S_EXT_CTRLS`
    * :c:func:`v4l-dvb-apis:VIDIOC_G_EXT_CTRLS`


* Extended V4L2

  * :cpp:any:`v4l2_ext_vpq_cmn_data`


Function Calls
--------------

* Extended V4L2 PQ_LED

  * :c:macro:`V4L2_CID_EXT_LED_INIT`
  * :c:macro:`V4L2_CID_EXT_LED_DB_IDX`
  * :c:macro:`V4L2_CID_EXT_LED_DEMOMODE`
  * :c:macro:`V4L2_CID_EXT_LED_EN`
  * :c:macro:`V4L2_CID_EXT_LED_FIN`
  * :c:macro:`V4L2_CID_EXT_LED_DB_DATA`
  * :c:macro:`V4L2_CID_EXT_LED_CONTROL_SPI`
  * :c:macro:`V4L2_CID_EXT_LED_APL_DATA`
  * :c:macro:`V4L2_CID_EXT_LED_BPL_DATA`


* Extended V4L2 PQ_MEMC

  * :c:macro:`V4L2_CID_EXT_MEMC_INIT`
  * :c:macro:`V4L2_CID_EXT_MEMC_LOW_DELAY_MODE`
  * :c:macro:`V4L2_CID_EXT_MEMC_MOTION_COMP`
  * :c:macro:`V4L2_CID_EXT_MEMC_MOTION_PRO`


* Extended V4L2 PQ_HDR

  * :c:macro:`V4L2_CID_EXT_HDR_INV_GAMMA`
  * :c:macro:`V4L2_CID_EXT_HDR_PIC_INFO`
  * :c:macro:`V4L2_CID_EXT_HDR_3DLUT`
  * :c:macro:`V4L2_CID_EXT_HDR_EOTF`
  * :c:macro:`V4L2_CID_EXT_HDR_OETF`
  * :c:macro:`V4L2_CID_EXT_HDR_TONEMAP`
  * :c:macro:`V4L2_CID_EXT_HDR_COLOR_CORRECTION`
  * :c:macro:`V4L2_CID_EXT_HDR_HLG_Y_GAIN_TBL`


* Extended V4L2 PQ_DOLBY

  * :c:macro:`V4L2_CID_EXT_DOLBY_CFG_PATH`
  * :c:macro:`V4L2_CID_EXT_DOLBY_PICTURE_MODE`
  * :c:macro:`V4L2_CID_EXT_DOLBY_PICTURE_MENU`
  * :c:macro:`V4L2_CID_EXT_DOLBY_SW_VERSION`
  * :c:macro:`V4L2_CID_EXT_DOLBY_PWM_RATIO`
  * :c:macro:`V4L2_CID_EXT_DOLBY_GD_DELAY`
  * :c:macro:`V4L2_CID_EXT_DOLBY_AMBIENT_LIGHT`
  * :c:macro:`V4L2_CID_EXT_DOLBY_CONTENTS_TYPE`


* Extended V4L2 PQ_VPQ

  * :c:macro:`V4L2_CID_EXT_VPQ_INIT`
  * :c:macro:`V4L2_CID_EXT_VPQ_PICTURE_CTRL`
  * :c:macro:`V4L2_CID_EXT_VPQ_SHARPNESS`
  * :c:macro:`V4L2_CID_EXT_VPQ_HISTO_DATA`
  * :c:macro:`V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST`
  * :c:macro:`V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST_LUT`
  * :c:macro:`V4L2_CID_EXT_VPQ_CM_DB_DATA`
  * :c:macro:`V4L2_CID_EXT_VPQ_NOISE_REDUCTION`
  * :c:macro:`V4L2_CID_EXT_VPQ_MPEG_NOISE_REDUCTION`
  * :c:macro:`V4L2_CID_EXT_VPQ_BYPASS_BLOCK`
  * :c:macro:`V4L2_CID_EXT_VPQ_BLACK_LEVEL`
  * :c:macro:`V4L2_CID_EXT_VPQ_GAMMA_DATA`
  * :c:macro:`V4L2_CID_EXT_VPQ_SUPER_RESOLUTION`
  * :c:macro:`V4L2_CID_EXT_VPQ_NOISE_LEVEL`
  * :c:macro:`V4L2_CID_EXT_VPQ_LOW_DELAY_MODE`
  * :c:macro:`V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST_BYPASS_LUT`
  * :c:macro:`V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST_COLOR_GAIN`
  * :c:macro:`V4L2_CID_EXT_VPQ_TESTPATTERN`
  * :c:macro:`V4L2_CID_EXT_VPQ_COLORTEMP_DATA`
  * :c:macro:`V4L2_CID_EXT_VPQ_REAL_CINEMA`
  * :c:macro:`V4L2_CID_EXT_VPQ_GAMUT_3DLUT`
  * :c:macro:`V4L2_CID_EXT_VPQ_OD_TABLE`
  * :c:macro:`V4L2_CID_EXT_VPQ_OD_EXTENSION`
  * :c:macro:`V4L2_CID_EXT_VPQ_LOCALCONTRAST_TABLE`
  * :c:macro:`V4L2_CID_EXT_VPQ_LOCALCONTRAST_DATA`
  * :c:macro:`V4L2_CID_EXT_VPQ_PSP`
  * :c:macro:`V4L2_CID_EXT_VPQ_GAMUT_MATRIX_PRE`
  * :c:macro:`V4L2_CID_EXT_VPQ_GAMUT_MATRIX_POST`
  * :c:macro:`V4L2_CID_EXT_VPQ_PQ_MODE_INFO`
  * :c:macro:`V4L2_CID_EXT_VPQ_LUMINANCE_BOOST`
  * :c:macro:`V4L2_CID_EXT_VPQ_OBC_DATA`
  * :c:macro:`V4L2_CID_EXT_VPQ_OBC_LUT`
  * :c:macro:`V4L2_CID_EXT_VPQ_OBC_CTRL`
  * :c:macro:`V4L2_CID_EXT_VPQ_DECONTOUR`
  * :c:macro:`V4L2_CID_EXT_VPQ_EXTRA_PATTERN`
  * :c:macro:`V4L2_CID_EXT_VPQ_STEREO_FACE_CTRL`
  * :c:macro:`V4L2_CID_EXT_VPQ_VIDEO_LATENCY`
  * :c:macro:`V4L2_CID_EXT_VPQ_DB_DATA`
  * :c:macro:`V4L2_CID_EXT_VPQ_VIDEO_PATTERN_INFO`

* Extended V4L2 PQ_AI

  * :c:macro:`V4L2_CID_EXT_AIPQ_SQM_MODE`
  * :c:macro:`V4L2_CID_EXT_AIPQ_SR_MODE`

.. note::

  문서화. ioctl 파라미터 사용이 led, memc, hdr, dolby, vpq 로 묶여있음. 이를 어떻게 표현할지.
