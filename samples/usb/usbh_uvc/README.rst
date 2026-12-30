.. zephyr:code-sample:: ameba-usbh-uvc
   :name: Ameba USB Video host

   Capture frames from a USB Video Class camera attached to the USB host port.

Overview
********

In this application, Ameba acts as a USB UVC host to capture video frames from a USB camera. On nuwa the example runs the ``SIMPLE`` scenario: frames are captured, checked and dropped. The SDK ``VFS`` (save to an SD card) and ``HTTPC`` (upload to an HTTP server) scenarios need the SDK file system and lwIP, which nuwa does not have.

Camera requirements:

* USB Video Class camera (UVC 1.0/1.1/1.5) streaming over an **isochronous IN** endpoint; bulk-streaming cameras are not supported.
* One of the formats MJPEG, uncompressed YUV (YUY2), H264 or H265 (frame-based).
* On SoCs with the UVC hardware decoder (RTL8721F (``rtl8721f_evb``)) at most 2 video streams are supported.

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

   ./nuwa.py build -b rtl8721f_evb -a zsdk/samples/usb/usbh_uvc

Replace the board with any of the supported boards listed in Requirements.

``boards/rtl8721f_evb.conf`` sets ``CONFIG_USBH_UVC_FRAME_BUF_SIZE=40960``: without PSRAM the 296 KB SRAM of ``rtl8721f_evb`` holds three 40 KB frame buffers, enough for VGA/QVGA MJPEG. For 720p, enable PSRAM and raise it to ``174080`` with ``CONFIG_HEAP_MEM_POOL_SIZE=786432``. ``0`` keeps the example default (170 KB).

Sample Output
*************

Attach a USB camera to the USB port of the Ameba development board, then reset the board. The LOGUART console shall print the following output. Confirm that no USB-related errors are reported.

.. code-block:: console

   [UVC-I] USBH UVC demo start                    #criteria: init
   ...
   [UVC-I] INIT                                   #criteria: init_complete
   [UVC-I] ATTACH                                 #criteria: attach
   [UVC-I] Set paras ok: MJPEG 1280*720@30fps     #criteria: set_param
   [UVC-I] Captured frame 1, len=20832
   ...
   [UVC-I] Captured frame 200, len=108264         #criteria: capture_complete
   [UVC-I] TP 4126 KB/s @ 6653 ms, fps 30/s       #criteria: throughput
   [UVC-I] TP 4.02 MB/s (28109312 bytes)
   [UVC-I] Cycle 1 PASS: frames 200, total pass 1 fail 0 frames 200, heap 0x<value>
   [UVC-I] Set paras ok: MJPEG 1280*720@30fps
   ...

.. note::

   Values shown above (frame lengths, throughput, timestamps) are examples. Actual values vary depending on the camera and connection. The ``Set paras ok: <fmt> <w>*<h>@<fps>fps`` line shows the parameters actually applied. The ``Captured frame 200`` line confirms all 200 frames (1-200) were captured successfully.

.. note::

   SIMPLE runs a long run: one cycle is set param, start, capture ``USBH_UVC_LOOP`` frames, stop, and the next cycle starts ``USBH_UVC_CYCLE_DELAY_MS`` (1 s) later on the same camera, until it is unplugged. Every cycle ends with a ``Cycle <n> PASS|FAIL`` line; a cycle that did not capture all its frames reads ``FAIL``, and a failed set param is retried after the same delay. The totals are kept across replugs and the ``heap`` value shall stay stable.

.. note::

   If the log shows ``[UVC-W] Frm > buf <n>, truncated, enlarge frame_buf_size``, a camera frame was larger than ``USBH_UVC_FRAME_BUF_SIZE`` and that frame was dropped (it is never handed to the application). Increase ``CONFIG_USBH_UVC_FRAME_BUF_SIZE`` of the board, see Building and Running. ``[UVC-W] Dev frm size <n> > buf <n>, frames may be dropped`` printed at stream setup is an early hint of the same problem.

.. note::

   With MJPEG, a frame without valid JPEG SOI/EOI markers is reported as ``[UVC-E] [mjpeg] image error: ...`` or ``[UVC-E] [mjpeg] image too short: <n>``; capture continues. ``[UVC-I] Stop (fail:5)`` means no frame arrived for ``USBH_UVC_MAX_FAIL_COUNT`` consecutive tries, which ends the cycle. ``Set paras err: ...`` / ``Set paras timeout: ...`` means the camera rejected or did not answer the stream negotiation.


**Hotplug** (``USBH_UVC_HOT_PLUG`` 1): unplug the camera, the stack is torn down and re-initialized:

.. code-block:: console

   [UVC-I] DETACH
   [UVC-I] Test exit on detach
   [UVC-I] Test thread exit
   [UVC-I] DEINIT
   [UVC-I] Free heap: 0x...
   [UVC-I] INIT
   [UVC-I] Reinit done

``Test exit on detach`` is only printed when the camera is unplugged during a capture. Re-plug the camera and the long run starts again. The ``Free heap`` value shall stay stable across cycles. If the stack cannot be rebuilt, ``[UVC-E] Reinit fail`` and ``[UVC-E] Hotplug thread exit`` are printed.

AT Commands
***********

The command name is case-sensitive, the sub commands and values are not. ``AT+USBHUVC`` is registered in every build.

.. list-table::
   :header-rows: 1

   * - Command
     - Range / default
     - Description
   * - ``AT+USBHUVC=status``
     - -
     - Print ``app: <USBH_UVC_APP>``, ``device: streaming|idle``, ``format: <w>x<h>@<fps>``, one item per line.
   * - ``AT+USBHUVC=help``
     - -
     - Print the usage, also when the example is not running. ``?`` is the same.

Errors
******

.. list-table::
   :header-rows: 1

   * - Case
     - Log
     - Result
   * - No parameter
     - The usage
     - ``ERROR: -2``
   * - The example is not running
     - ``[UVC-E] Not running``
     - ``ERROR: -7``
   * - Unknown sub command
     - ``[UVC-E] Invalid cmd: <cmd>, try AT+USBHUVC=help``
     - ``ERROR: -2``

