.. zephyr:code-sample:: ameba-usbh-composite-uvc-uac
   :name: Ameba USB Video and Audio composite host

   Capture video and audio from a USB camera with a microphone.

Overview
********

In this application, Ameba is designed as a USB UVC and UAC composite host. It can connect to composite devices such as a USB camera with a built-in microphone. Ameba receives H264 video frames from the UVC class and captures PCM audio from the UAC microphone.

The composite behavior is achieved at the application level by registering the UVC and UAC standard class drivers to the host core simultaneously, without a dedicated composite class layer.

Requirements
************

Supported boards:

* ``rtl8721f_evb``
* ``rtl8730e_evb``

Hardware:

Some Ameba boards require hardware rework to support USB Host mode.
Populate the designated resistor footprint with a **0Ohm resistor** (or apply a solder bridge)
to enable VBUS power supply to the USB device.
Refer to the `EVB User Guide <https://aiot.realmcu.com/filelist?document_type=9>`_ for details.

Board Rework Reference
======================

RTL8730E (rtl8730e_evb)
-----------------------

.. list-table::
   :header-rows: 1

   * - Board Variant
     - Resistor
     - Rework Action
   * - RTL8730EA / QFN100
     - R20
     - Populate with 0Ohm resistor or solder bridge
   * - RTL8730EL / QFN144
     - R166
     - Populate with 0Ohm resistor, or use an OTG cable

RTL8721F (rtl8721f_evb)
-----------------------

.. list-table::
   :header-rows: 1

   * - Board Variant
     - Resistor
     - Rework Action
   * - RTL8721FC0-R00
     - R52
     - Populate with 0Ohm resistor
   * - RTL8721FA0-3V0
     - R52
     - Populate with 0Ohm resistor
   * - RTL8721FL0-2V0
     - R2
     - Populate with 0Ohm resistor *(pre-reworked by default)*

Building and Running
********************

Build the application with the nuwa meta tool, e.g. for ``rtl8721f_evb``:

.. code-block:: console

   ./nuwa.py build -b rtl8721f_evb -a zsdk/samples/usb/usbh_composite_uvc_uac

Replace the board with any of the supported boards listed in Requirements.

``boards/rtl8721f_evb.conf`` sets ``CONFIG_USBH_UVC_FRAME_BUF_SIZE=40960`` to fit the 296 KB SRAM of ``rtl8721f_evb`` without PSRAM. That is far below the 250 KB the 1080p H264 stream of this example needs, so most frames are dropped (``Frm > buf``) and only the enumeration and the audio path are meaningful there. For the video test enable PSRAM and raise it to ``256000`` with ``CONFIG_HEAP_MEM_POOL_SIZE=786432``, or use ``rtl8730e_evb``, which keeps the example default.

Device Requirements
*******************

* A High-Speed USB camera with a UVC function and, for the audio test, a UAC 1.0 / 2.0 microphone.
* Video: the camera shall advertise H264 at 1920x1080@30fps (``USBH_UVC_STREAM_WIDTH``/``HEIGHT``/``FRAMERATE`` in the example); otherwise ``UVC setparam fail`` is printed and no frame is received. A camera without UAC function is supported, video only.
* Microphone: a mono 48 kHz format is preferred; when the camera has none, ``[COMP-W] Rec: 1ch/48000Hz not found, using fmt[0]`` is printed and the first listed format is used.
* Speaker (if any): a 2 channel 48 kHz format is preferred, otherwise ``[COMP-W] Play: 2ch/48000Hz not found, using fmt[0]`` is printed; silence is played.
* Speaker output of the recording: on RTL8730E (``rtl8730e_evb``) it is also played to the line out of the codec (the speaker connector of the EVB, amplifier enabled by PB19, see ``boards/rtl8730e_evb.overlay``) through ``usb_audio_adapter.h`` of the USB stack (``common/app``); on RTL8721F (``rtl8721f_evb``), which has no audio codec driver on nuwa, it is read and dropped.

Sample Output
*************

#. Reset the board, the following log shall be printed on the LOGUART console, make sure there is no USB related error reported (the worker threads print their wait lines on their own, so the order may vary):

   .. code-block:: console

      [COMP-I] USBH UVC+UAC comp demo start
      [COMP-I] Ctrl wait setup
      [COMP-I] UVC stream wait
      [COMP-I] Play wait start
      [COMP-I] Rec wait start
      [COMP-I] UVC INIT
      [COMP-I] UAC INIT

#. Connect the USB port of the Ameba board to a USB UVC+UAC composite device (e.g. a USB camera with built-in microphone) with a USB cable.

#. Once the device enumerates successfully, video streaming starts automatically. Frame statistics are reported on the console at 1-second intervals:

   .. code-block:: console

      [COMP-I] UVC ATTACH
      [COMP-I] UAC ATTACH
      [COMP-I] UVC SETUP
      [COMP-I] UAC SETUP
      [COMP-I] UVC set param (1920x1080@30fps)
      [COMP-I] UVC setparam status=0
      [COMP-I] UVC streaming started
      [COMP-I] UVC frames: 300 (size=78643, ts=0)
      [COMP-I] UVC frames: 600 (size=78643, ts=0)

   The test FAILs if ``UVC setparam req fail``, ``UVC setparam fail/timeout``, ``UVC setparam fail=<err>`` or ``UVC start fail`` is printed, or the frame count stops increasing. A camera without UAC function prints ``[COMP-I] UVC-only device (no UAC attached)`` before ``UVC set param``.

#. If the device exposes a UAC microphone (ISOC IN), the available audio formats are listed and the preferred format is selected. Capture is off after attach: ``AT+USBHUVCUAC=record,1`` starts it. Audio data statistics are reported every 10 s:

   .. code-block:: console

      [COMP-I] Rec fmt list:
      [COMP-I] [0] CH=1 BW=16 FREQ=8000-8000
      [COMP-I] [5] CH=1 BW=16 FREQ=48000-48000
      [COMP-I] Record on
      [COMP-I] Rec init ch=1 rate=48000 bits=16
      [COMP-I] Rec track buf <n>
      [COMP-I] Rec track started
      [COMP-I] Rec data start, frame=<n>
      [COMP-I] Rec loop=940 bytes=960000
      [COMP-I] Rec loop=1880 bytes=1920000

   Each line prints ``FREQ=<min>-<max>``: a discrete rate shows the same value twice, a continuous rate range (``bSamFreqType`` 0) its bounds; the preferred rate is selected anywhere within a range. ``Rec fmt list`` is printed at setup, before ``record,1``. On RTL8721F (``rtl8721f_evb``), which has no audio codec driver on nuwa, ``[COMP-W] Rec track fail, drain without output`` is printed in place of ``Rec track started``, the captured data is read and dropped.
   ``[COMP-W] Rec loop=<n> no data``, printed as soon as a second passes without audio, means the stream runs but no audio is received.
   If the device has no speaker output (ISOC OUT not supported), the following message is printed; the play thread then waits for the next device setup, it does not exit:

   .. code-block:: console

      [COMP-W] Play not ready or not supported

#. Hotplug check: the example tears down and re-inits the USB stack on every detach, so unplug and re-plug the device, following log shall be printed for each cycle, followed by the log of step 3 (lines of different threads may interleave):

   .. code-block:: console

      [COMP-I] UVC DETACH frames=<n>
      [COMP-I] UAC DETACH played=<n> rec=<n>
      [COMP-I] UVC stream stop, total frames=<n>
      [COMP-I] Rec data stop, loops=<n> bytes=<n>
      [COMP-I]
      ========== Hotplug #1 ==========
      [COMP-I] UAC DEINIT
      [COMP-I] UVC DEINIT
      [COMP-I] Free heap: 0x<value>
      [COMP-I] UVC INIT
      [COMP-I] UAC INIT
      [COMP-I] Reinit done

   A ``[COMP-W] Play write err <n>`` or ``[COMP-W] Rec read err <n>`` right after the ``DETACH`` lines is expected: the streams are stopped by the detach. The same error on a device still attached gets the stream restarted after 500 ms (``USBH_UAC_RECOVER_DELAY_MS``), ``Play recover`` / ``Rec recover`` is printed. The ``Free heap`` value shall stay stable across cycles, a value that keeps dropping indicates a memory leak.

#. Make sure there is no error reported during the whole test.

AT Commands
***********

Type the AT commands on the LOGUART console. Parameters are comma separated; the command name is case-sensitive, the parameters are not. Booleans take ``0|1|on|off``. Every command ends with ``OK`` or ``ERROR: <code>``.

``play`` / ``record`` as the first token is the stream switch; as the last token of ``vol`` / ``mute`` it selects the direction (default ``play``).

.. list-table::
   :header-rows: 1

   * - Command
     - Range
     - Default
     - Notes
   * - ``AT+USBHUVCUAC=play,<0|1|on|off>``
     - bool
     - on after attach
     - ``0`` stops playback, the play thread waits; ``1`` starts it again. Prints ``Play on`` / ``Play off``.
   * - ``AT+USBHUVCUAC=record,<0|1|on|off>``
     - bool
     - off after attach
     - ``1`` starts capture, ``0`` stops it. A device without microphone returns ``Not support``. Prints ``Record on`` / ``Record off``.
   * - ``AT+USBHUVCUAC=vol,<0..100|up|down>[,<play|record>]``
     - 0..100 %
     - The device volume
     - ``up`` / ``down`` step by 10 from the volume the device reports, read before each step (a device keeps its own volume across an attach, e.g. 0 dB). The volume of every channel is read back (``Verify vol(<dir>) ...`` lines), then ``Play vol <n>`` / ``Record vol <n>`` is printed.
   * - ``AT+USBHUVCUAC=mute[,<0|1|on|off>][,<play|record>]``
     - bool
     - off after attach
     - Without a value the mute is toggled: the device state is read (``GET_CUR``), inverted and written; if it can not be read, the last accepted value is used with a ``[COMP-W]`` log. The mute of every channel is read back (``Verify mute(<dir>) ...`` lines), then ``Play mute on|off`` / ``Record mute on|off`` is printed. With both arguments the order is fixed: ``mute,<bool>,<dir>``.
   * - ``AT+USBHUVCUAC=status``
     - -
     - -
     - Prints ``attached``, ``play``, ``record``, ``play mute``, ``play vol``, ``record mute``, ``record vol``, one ``key: value`` per line. Works without a device.
   * - ``AT+USBHUVCUAC=help`` or ``AT+USBHUVCUAC=?``
     - -
     - -
     - Print the usage.

The step comes from ``USBH_UAC_VOL_STEP`` in ``example_usbh_composite_uvc_uac.c``; ``USBH_UAC_VOL_INIT`` is only the start value while the device volume can not be read. ``status`` reads the volume and mute from the device.

.. code-block:: console

   AT+USBHUVCUAC=status
   AT+USBHUVCUAC=record,1
   AT+USBHUVCUAC=vol,80
   AT+USBHUVCUAC=mute,1
   AT+USBHUVCUAC=vol,down,record
   AT+USBHUVCUAC=mute,record
   AT+USBHUVCUAC=play,0

Errors
******

Checked in this order, the first match is reported:

.. list-table::
   :header-rows: 1

   * - Case
     - Log
     - Return
   * - No parameter
     - usage
     - ``ERROR: -2``
   * - ``help`` / ``?``
     - usage
     - ``OK``
   * - Demo not running
     - ``[COMP-E] Not running``
     - ``ERROR: -7``
   * - Unknown subcommand
     - ``[COMP-E] Invalid cmd: <cmd>, try AT+USBHUVCUAC=help``
     - ``ERROR: -2``
   * - No device set up (all but ``status``)
     - ``[COMP-E] No device``
     - ``ERROR: -7``
   * - Bad arguments
     - ``[COMP-E] Usage: AT+USBHUVCUAC=<syntax>``
     - ``ERROR: -2``
   * - Stream or control missing on the device
     - ``[COMP-E] Not support``
     - ``ERROR: -2``
   * - Device refused the request
     - ``[COMP-E] Vol fail <err>`` / ``[COMP-E] Mute fail <err>``
     - ``ERROR: -7``
   * - Success
     - one result line, e.g. ``[COMP-I] Play vol 60``
     - ``OK``
