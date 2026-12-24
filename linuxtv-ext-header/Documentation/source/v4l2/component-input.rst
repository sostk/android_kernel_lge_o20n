Component input
===============

.. seealso::

  :doc:`/status-files/external-input-status`

History
-------

======= ========== =================== =======
Version Date       Changed by          Comment
======= ========== =================== =======
1.0     2018-12-07 yusun85.lee@lge.com First release
======= ========== =================== =======

Overview
--------

An analog signal consisting of Y or G (luminance, green) and two color
difference signals (Cb, Cr) or B, R (blue, red) with three components Line. In
order to process these analog signals on TV, it is necessary to change them to
digital signals. This process is done through an ADC (Analog to Digital
Converter).

3개의 구성으로 이루어진 아날로그 (component, RGB) 들의 경우 Sync가 있는 Y or
G(휘도, 녹색)와 2개의 색차 신호(Cb,Cr) or B,R(파랑, 빨강) 로 구성된 analog
신호로서 3개의 라인으로 전송된다. TV에서 이러한 아날로그 신호를 처리하기
위해서는 디지털 신호로 변경하는 작업이 필요하다. 이 과정은 ADC(Analog to Digital
Converter)를 통해서 이루어진다.

Overview
^^^^^^^^

.. image:: component-input-overview.jpg
  :width: 100%
  :alt: Component Input Overview

Data Types
----------

* Standard V4L2 Data Types

  * :c:type:`v4l-dvb-apis:v4l2_control`
  * :c:type:`v4l-dvb-apis:v4l2_ext_control`
  * :c:type:`v4l-dvb-apis:v4l2_ext_controls`

* Extended V4L2 Data Types

  * :cpp:any:`v4l2_ext_adc_input_src`
  * :cpp:any:`v4l2_ext_adc_calibration_type`
  * :cpp:any:`v4l2_ext_video_rect`
  * :cpp:any:`v4l2_ext_adc_timing_info`
  * :cpp:any:`v4l2_ext_adc_calibration_data`


Function Calls
--------------

* Standard V4L2 Function Calls & Commands

  * :ref:`v4l2-open`
  * :ref:`v4l2-close`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_INPUT`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_INPUT`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_CTRL`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_CTRL`
  * :c:func:`v4l-dvb-apis:VIDIOC_S_EXT_CTRLS`
  * :c:func:`v4l-dvb-apis:VIDIOC_G_EXT_CTRLS`
  * :c:func:`v4l-dvb-apis:VIDIOC_QUERYCAP`

* Extended V4L2 Control ids

  * :c:macro:`V4L2_CID_EXT_ADC_CALIBRATION_TYPE`
  * :c:macro:`V4L2_CID_EXT_ADC_RESET_CALIBRATION`
  * :c:macro:`V4L2_CID_EXT_ADC_FAST_SWITCH`
  * :c:macro:`V4L2_CID_EXT_ADC_TIMING_INFO`
  * :c:macro:`V4L2_CID_EXT_ADC_CALIBRATION_DATA`
  * :c:macro:`V4L2_CID_EXT_ADC_OTP_DATA`
