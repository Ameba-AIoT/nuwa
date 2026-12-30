.. zephyr:code-sample:: ameba-usbh-uac
   :name: Ameba USB Audio host

   Play to and record from a USB Audio Class device attached to the USB host port.

Overview
********

With USB host v2.0 interface, Ameba can be designed to a standard USB Audio Class 1.0 / 2.0 (UAC 1.0 / UAC 2.0) host. The version is detected per device from the AC interface ``bInterfaceProtocol``.

In this application, Ameba boots up as USB host which communicates with a UAC 1.0 or UAC 2.0 device, such as a USB headset or another Ameba board running the ``usbd_uac`` application built as UAC 1.0 or UAC 2.0:

* Playback (USB ISOC OUT): an embedded PCM clip (``example_usbh_uac_audio_data.h``, 2 channels / 16 bit / 48 kHz) is streamed to the device in a loop. For an asynchronous device with a feedback endpoint, such as ``usbd_uac`` with ``CONFIG_USBD_UAC_PLAYBACK_FEEDBACK``, the feedback is polled and the packet size follows the device rate.
* Record (USB ISOC IN): off after attach, started by ``AT+USBHUAC=record,1``. If the device has a microphone, the first advertised IN format is selected and the captured data is read continuously: on RTL8730E (``rtl8730e_evb``) it is also played to the line out of the codec (the speaker connector of the EVB, amplifier enabled by PB19, see ``boards/rtl8730e_evb.overlay``) through ``usb_audio_adapter.h`` of the USB stack (``common/app``); on RTL8721F (``rtl8721f_evb``), which has no audio codec driver on nuwa, it is read and dropped.
* Hot-plug: on every detach the host stack is torn down and re-initialized, so a re-plugged device runs again without a board reset.

Only for Reaktek RD internal usage.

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

   ./nuwa.py build -b rtl8721f_evb -a zsdk/samples/usb/usbh_uac

Replace the board with any of the supported boards listed in Requirements.

Sample Output
*************

#. Reset the board, the following log shall be printed on the LOGUART console:

   .. code-block:: console

      [UAC-I] USBH UAC demo start
      [UAC-I] Play wait setup
      [UAC-I] Rec wait setup
      [UAC-I] INIT

   The order of these lines may vary.

#. Connect the UAC device to the USB port of the board. After enumeration the class dumps the device capabilities, then the play thread starts. Recording stays off until ``AT+USBHUAC=record,1``, the ``Rec`` lines below follow that command:

   .. code-block:: console

      [UAC-I] ATTACH
      [UAC-I] SETUP
      [UAC-I] Play fmt list:
      [UAC-I] [0] CH=2 BW=16 FREQ=48000
      [UAC-I] Play start, data=<len> frame=<size> test_cnt=60
      [UAC-I] Rec fmt list:
      [UAC-I] [0] CH=1 BW=16 FREQ=48000
      [UAC-I] Rec start, frame=<size>
      [UAC-I] Play status loop=1 err=0
      [UAC-I] Rec status loop=<n> bytes=<n> empty=0
      ...

   A format with a continuous rate range (``bSamFreqType`` 0) takes one line printed as ``FREQ=<min>-<max>``, e.g. ``[0] CH=2 BW=16 FREQ=8000-48000``; any rate within it can be selected.
   Before ``Rec start``, ``Rec init ch=... rate=... bits=...`` and ``Rec track buf <n>`` are printed, then ``Rec track started`` on RTL8730E, or ``[UAC-W] Rec track fail, drain without output`` on RTL8721F, where the captured data is read and dropped. A device without speaker prints ``Play not support``; for a device without microphone ``AT+USBHUAC=record,1`` returns ``Not support``.

   The test PASSes when the clip is heard on the device, ``Play status`` and ``Rec status`` (if recording) keep printing every 10 s with ``loop`` increasing, and sooner (at most once per second) whenever ``err`` or ``empty`` grows, and no ``[UAC-E]`` log is reported. The ``err`` counter counts ISOC OUT errors and full-ring back-offs, ``empty`` counts reads that returned no data within 1 s.

#. Unplug the device. The detach log appears and the hotplug thread reinitializes the host stack:

   .. code-block:: console

      [UAC-I] DETACH play=<n> rec=<n>
      [UAC-I] Play stop loops=<n>
      [UAC-I] Rec stop loops=<n> bytes=<n>
      [UAC-I] ========== Hotplug #1 ==========
      [UAC-I] DEINIT
      [UAC-I] Free heap: 0x...
      [UAC-I] INIT
      [UAC-I] Reinit done

   The order of these lines may vary. Re-plug the device and step 2 repeats without a board reset. If the stack cannot be rebuilt, ``[UAC-E] Reinit fail <err>`` and ``[UAC-E] Hotplug thread exit`` are printed and the board must be reset.

   Typical failure logs: ``Probe Fail``, ``Play get fmt fail``, ``Play set alt fail``, ``Rec get fmt fail``, ``Rec set alt fail``, ``Play write err <err>``, ``Rec read err <err>``. After a write or read error on a device still attached, the stream is set up and started again after 500 ms (``USBH_UAC_RECOVER_DELAY_MS``), ``Stream recover`` is printed.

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
   * - ``AT+USBHUAC=play,<0|1|on|off>``
     - bool
     - on after attach
     - ``0`` stops playback (``usbh_uac_playback_stop``), the play thread waits; ``1`` starts it again. Prints ``Play on`` / ``Play off``.
   * - ``AT+USBHUAC=record,<0|1|on|off>``
     - bool
     - off after attach
     - ``1`` starts capture, ``0`` stops it. A device without microphone returns ``Not support``. Prints ``Record on`` / ``Record off``.
   * - ``AT+USBHUAC=vol,<0..100|up|down>[,<play|record>]``
     - 0..100 %
     - The device volume
     - ``up`` / ``down`` step by 10 from the volume the device reports, read before each step (a device keeps its own volume across an attach, e.g. 0 dB). The value is read back and printed as ``Play vol <n>`` / ``Record vol <n>``.
   * - ``AT+USBHUAC=mute[,<0|1|on|off>][,<play|record>]``
     - bool
     - off after attach
     - Without a value the mute is toggled: the device state is read (``GET_CUR``), inverted and written; if it can not be read, the last accepted value is used with a ``[UAC-W]`` log. The value is read back and printed as ``Play mute on|off`` / ``Record mute on|off``. With both arguments the order is fixed: ``mute,<bool>,<dir>``.
   * - ``AT+USBHUAC=status``
     - -
     - -
     - Prints ``attached``, ``play``, ``record``, ``play mute``, ``play vol``, ``record mute``, ``record vol``, one ``key: value`` per line. Works without a device.
   * - ``AT+USBHUAC=help`` or ``AT+USBHUAC=?``
     - -
     - -
     - Print the usage.

The step comes from ``USBH_UAC_VOL_STEP`` in ``example_usbh_uac.c``; ``USBH_UAC_VOL_INIT`` is only the start value while the device volume can not be read. ``status`` reads the volume and mute from the device.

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
     - ``[UAC-E] Not running``
     - ``ERROR: -7``
   * - Unknown subcommand
     - ``[UAC-E] Invalid cmd: <cmd>, try AT+USBHUAC=help``
     - ``ERROR: -2``
   * - No device set up (all but ``status``)
     - ``[UAC-E] No device``
     - ``ERROR: -7``
   * - Bad arguments
     - ``[UAC-E] Usage: AT+USBHUAC=<syntax>``
     - ``ERROR: -2``
   * - Stream or control missing on the device
     - ``[UAC-E] Not support``
     - ``ERROR: -2``
   * - Device refused the request
     - ``[UAC-E] Vol fail <err>`` / ``[UAC-E] Mute fail <err>``
     - ``ERROR: -7``
   * - Success
     - one result line, e.g. ``[UAC-I] Play vol 60``
     - ``OK``

Notes
*****

* The device must accept the playback format set by ``USBH_UAC_PLAYBACK_xxx``. For the record direction the first advertised IN format is used.
* For other chips, refer to the AN for setup guide.
