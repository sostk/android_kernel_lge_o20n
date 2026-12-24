CEC
===

History
-------

======= ========== =========== ===========
Version Date       Changed by  Description
======= ========== =========== ===========
1.0     2019.3.12  yusun85.lee First release
======= ========== =========== ===========

Overview
--------

Consumer Electronics Control (CEC) is a feature of HDMI designed
to allow users to command and control devices connected through
HDMI by using only one remote control.
For example, by using the remote control of a television set to
control a set-top box and/or DVD player.
Up to 15 devices can be controlled.
CEC also allows for individual CEC-enabled devices to command
and control each other without user intervention.

* An optional supplement to HDMI using pin 13 of the HDMI connector.
* Provides high-level control functions between the various audiovisual
  products in a user's environment.
* Based on the old AV.link scart standard (EN 50157-2-[123]).
* Implemented in HDMI receivers/transmitters and USB HDMI-passthrough devices.
* Data packets: 1 header byte + 0 to 15 data bytes.
* Very, very slow data rate ~400 bits/s.

Topology
^^^^^^^^

.. figure:: cec-hdmi-cec-system.png
  :scale: 100 %
  :alt: HDMI CEC System

Terms
^^^^^

Physical Address (PA)
  Hierarchy placement.
  Sources get their Physical address from the EDID obtained from the
  sink.Range: 0.0.0.0 - F.F.F.F

  * Root device: 0.0.0.0: HDMI Sink, typically a TV
  * First device: 1.0.0.0: Device connected to HDMI port 1 on root device
  * Second device: 2.0.0.0: Device connected to HDMI port 2 on root device
  * Third device: 1.1.0.0: Device connected to HDMI port 1 on first device
  * Invalid: f.f.f.f: There is no physical address. CEC is typically disabled in this case

  Sources get their Physical address from the EDID obtained from the sink.

Logical Address (LA)
  Logical address 0-15: product type dependent. Not really an address, more like a nickname.0: TV (root device)

  * 1: Recording device 1
  * 2: Recording device 2
  * 3: Tuner 1
  * 4: Playback device 1
  * 5: Audio system
  * 6: Tuner 2
  * 7: Tuner 3
  * 8: Playback device 2
  * 9: Recording device 3
  * 10: Tuner 4
  * 11: Playback device 3
  * 12: Backup 1
  * 13: Backup 2
  * 14: Specific use
  * 15: Unregistered (as Initiator address), Broadcast (as Destination address)

Implementation
--------------

Structure of cec msg

.. code-block:: cpp
  :linenos:

  #define CEC_MAX_MSG_SIZE 16

  struct cec_msg {
    __u64 tx_ts;
    __u64 rx_ts;
    __u32 len;
    __u32 timeout;
    __u32 sequence;
    __u32 flags;
    __u8 msg[CEC_MAX_MSG_SIZE];
    __u8 reply;
    __u8 rx_status;
    __u8 tx_status;
    __u8 tx_arb_lost_cnt;
    __u8 tx_nack_cnt;
    __u8 tx_low_drive_cnt;
    __u8 tx_error_cnt;
  };

Open
^^^^

Description
"""""""""""

This function makes CED HW resource enabled.
Other functions of CEC operate normally only when HDMI is enabled by this
function.

CEC HW resource 를 사용 가능한 상태로 만든다.
CEC Driver 가 open 된 상태에서만 기능들이 정상적으로 동작 한다.

Commands & Parameters
"""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  int open(const char *device_name, int flags);

Return Value
""""""""""""

* On success 0 is returned.
* On error -1 and the errno variable is set appropriately.
  The generic error codes are described at the :ref:`v4l-dvb-apis:gen_errors` chapter.

Control Type
""""""""""""

None

Application Example
"""""""""""""""""""

.. code-block:: cpp
  :linenos:

  int fd;
  char* device_name = "/dev/cec0";

  fd = open(device_name, O_RDWR);

Remark
""""""

None

See Also
""""""""

None

Close
^^^^^

Description
"""""""""""

This function makes close the cec device.
Other functions of CEC don't operate normally and error is returned after
a cec device is closed.

CEC HW resource 를 사용 불가능 상태로 만든다.
CEC Device 가 close 된 상태에서는 CEC 의 다른 함수들이 정상적으로 동작하지 않고,
error 를 반환한다.

Commands & Parameters
"""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  int close(int fd);


Return Value
""""""""""""

* On success 0 is returned.
* On error -1 and the errno variable is set appropriately.
  The generic error codes are described at the :ref:`v4l-dvb-apis:gen_errors` chapter.

Control Type
""""""""""""

None

Application Example
"""""""""""""""""""

.. code-block:: cpp
  :linenos:

  int ret;

  ret = close(fd);

Remark
""""""

None

See Also
""""""""

None

CEC_TRANSMIT
^^^^^^^^^^^^

Description
"""""""""""

To send a CEC message the application has to fill in the struct :c:type:`v4l-dvb-apis:cec_msg` and
pass it to :c:func:`ioctl(CEC_RECEIVE)<v4l-dvb-apis:CEC_RECEIVE>`.
The :c:func:`ioctl(CEC_RECEIVE)<v4l-dvb-apis:CEC_RECEIVE>` is only available if :ref:`CEC_CAP_TRANSMIT <v4l-dvb-apis:CEC-CAP-TRANSMIT>` is set.
If there is no more room in the transmit queue, then it will return -1 and
set errno to the EBUSY error code.
The transmit queue has enough room for 18 messages (about 1 second worth of
2-byte messages).
Note that the CEC kernel framework will also reply to core messages (see
:ref:`v4l-dvb-apis:cec-core-processing`), so it is not a good idea to fully fill up the
transmit queue.

Commands & Parameters
"""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  // Parameter
  struct cec_msg {
          __u64 tx_ts;
          __u64 rx_ts;
          __u32 len; // mendatory
          __u32 timeout; // mendatory
          __u32 sequence;
          __u32 flags;
          __u8 msg[CEC_MAX_MSG_SIZE]; // mendatory
          __u8 reply; // mendatory
          __u8 rx_status;
          __u8 tx_status; // mendatory
          __u8 tx_arb_lost_cnt;
          __u8 tx_nack_cnt;
          __u8 tx_low_drive_cnt;
          __u8 tx_error_cnt;
  };

  // Command
  int ioctl(int fd, CEC_TRANSMIT, struct cec_msg *argp)

Return Value
""""""""""""

* On success 0 is returned.
* On error -1 and the errno variable is set appropriately.
  The generic error codes are described at the :ref:`v4l-dvb-apis:gen_errors` chapter.

  * NOTTY: The CEC_CAP_TRANSMIT capability wasn’t set, so this ioctl is not
    supported.
  * PERM: The CEC adapter is not configured, i.e. ioctl CEC_ADAP_S_LOG_ADDRS
    has never been called.
  * NONET:  The CEC adapter is not configured, i.e. ioctl CEC_ADAP_S_LOG_ADDRS
    was called, but the physical address is invalid so no logical address was
    claimed. An exception is made in this case for transmits from initiator
    0xf (‘Unregistered’) to destination 0 (‘TV’). In that case the transmi
    will proceed as usual.
  * BUSY:  Another filehandle is in exclusive follower or initiator mode,
    or the filehandle is in mode CEC_MODE_NO_INITIATOR. This is also returned
    if the transmit queue is full.
  * INVAL: The contents of struct cec_msg is invalid.
  * RESTARTSYS: The wait for a successful transmit was interrupted
    (e.g. by Ctrl-C).

Control Type
""""""""""""

None

Application Example
"""""""""""""""""""

Ping play

.. code-block:: cpp
  :linenos:

  int ret = 0;
  struct cec_msg cMsg;
  memset( &cMsg, 0x00, sizeof(cMsg) );

  cMsg.len = 1;
  cMsg.timeout = 1000;
  cMsg.msg[0] = 0x04; // TV is 0x0, Destination Player is 0x4

  ret = ioctl( fd, CEC_TRANSMIT, &cMsg );

  if (cMsg.tx_status == CEC_TX_STATUS_OK) // ping ok


Give Physical Address

.. code-block:: cpp
  :linenos:

  int ret = 0;
  struct cec_msg cMsg;
  memset( &cMsg, 0x00, sizeof(cMsg) );

  cMsg.len = 2;
  cMsg.timeout = 1000;
  cMsg.msg[0] = 0x04; // TV is 0x0, Destination Player is 0x4
  cMsg.msg[1] = CEC_MSG_GIVE_PHYSICAL_ADDR; // 0x83

  ret = ioctl( fd, CEC_TRANSMIT, &cMsg );

  if (cMsg.tx_status == CEC_TX_STATUS_OK)
    // polling to receive message

Remark
""""""

None

See Also
""""""""

None

CEC_RECEIVE
^^^^^^^^^^^

Description
"""""""""""

To receive a CEC message the application has to fill in the timeout field of
struct :c:type:`v4l-dvb-apis:cec_msg` and pass it to ioctl CEC_RECEIVE. If the file descriptor is in
non-blocking mode and there are no received messages pending, then it will
return -1 and set errno to the EAGAIN error code. If the file descriptor is
in blocking mode and timeout is non-zero and no message arrived within timeout
milliseconds, then it will return -1 and set errno to the ETIMEDOUT error code.

Commands & Parameters
"""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  // Parameter
  struct cec_msg {
          __u64 tx_ts;
          __u64 rx_ts;
          __u32 len; // mendatory
          __u32 timeout; // mendatory
          __u32 sequence;
          __u32 flags;
          __u8 msg[CEC_MAX_MSG_SIZE]; // mendatory
          __u8 reply; // mendatory
          __u8 rx_status; // mendatory
          __u8 tx_status;
          __u8 tx_arb_lost_cnt;
          __u8 tx_nack_cnt;
          __u8 tx_low_drive_cnt;
          __u8 tx_error_cnt;
  };

  // Command
  int ioctl(int fd, CEC_RECEIVE, struct cec_msg *argp)


Return Value
""""""""""""

* On success 0 is returned. 
* On error -1 and the errno variable is set appropriately. 
  The generic error codes are described at the :ref:`v4l-dvb-apis:gen_errors` chapter.

  * EAGAIN: No messages are in the receive queue, and the filehandle is in non-blocking mode.
  * ETIMEDOUT: The timeout was reached while waiting for a message.
  * ERESTARTSYS: The wait for a message was interrupted (e.g. by Ctrl-C).


Control Type
""""""""""""

None

Application Example
"""""""""""""""""""

Ping play

.. code-block:: cpp
  :linenos:

  int ret = 0;
  struct cec_msg cMsg;
  memset( &cMsg, 0x00, sizeof(cMsg) );

  cMsg.timeout = 3000; // Time out is 3 seconds, Wait indefinitely if it is set to 0

  ret = ioctl( fd, CEC_RECEIVE, &cMsg );

  if (cMsg.rx_status == CEC_RX_STATUS_OK)
      // check received message.

Remark
""""""

None

See Also
""""""""

None

CEC Initailize
^^^^^^^^^^^^^^

Description
"""""""""""

SoC측에서 Driver 자체적으로 CEC System이 초기화 시 수행될 수 있도록 한다.

On the SoC side, the driver itself can be run when the CEC system is initialized.

Commands & Parameters
"""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  // Recommend
  .probe

Return Value
""""""""""""

None

Control Type
""""""""""""

None

Application Example
"""""""""""""""""""

None

Remark
""""""

None

See Also
""""""""

None

References
----------

* `Linux TV Document <https://linuxtv.org/docs.php>`_
* :ref:`v4l-dvb-apis:cec`
* :doc:`v4l-dvb-apis:driver-api/cec-core`
* :doc:`v4l-dvb-apis:userspace-api/cec/cec-header`
* `CEC Frame Simultation <http://www.cec-o-matic.com>`_
