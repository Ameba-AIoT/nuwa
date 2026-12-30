.. zephyr:code-sample:: ameba-usbh-hid
   :name: Ameba USB HID host

   Read reports of a HID mouse or keyboard attached to the USB host port.

Overview
********

In this application, Ameba is designed as a USB HID host. The HID class driver is generic: it serves every HID interface of the device (up to ``USBH_HID_MAX_ITF_NUM``), fetches its Report descriptor, sends SET_IDLE and hands every Input report to the application as raw bytes. The example decodes one device type, chosen by ``USBH_HID_APP`` in ``example_usbh_hid.c``, each matching a device type of the ``usbd_hid`` example:

.. list-table::
   :header-rows: 1

   * - ``USBH_HID_APP``
     - Device
     - Decoding
     - ``usbd_hid`` peer
   * - ``USBH_HID_APP_MEDIA`` (default)
     - Headset, speaker or keyboard media keys
     - Volume Up (0xE9), Volume Down (0xEA), Mute (0xE2), Play/Pause (0xCD) and Stop (0xB7) of the Consumer page, located in the Report descriptor with ``usbh_hid_find_field()``
     - ``CONFIG_USBD_HID_HEADSET``
   * - ``USBH_HID_APP_KEYBOARD``
     - Boot keyboard
     - Boot protocol, typed keys printed in US layout, LEDs set with ``AT+USBHHID=led``
     - ``CONFIG_USBD_HID_KEYBOARD``
   * - ``USBH_HID_APP_MOUSE``
     - Boot mouse
     - Report protocol, buttons, X/Y and wheel located in the Report descriptor with ``usbh_hid_find_field()`` and read with ``usbh_hid_get_field()``; Boot protocol, which has no wheel, when the descriptor does not locate X/Y
     - ``CONFIG_USBD_HID_MOUSE``
   * - ``USBH_HID_APP_VENDOR``
     - Vendor HID, Usage Page 0xFF00
     - ``AT+USBHHID=tx`` sends Output report 0x02, the Input report 0x01 looped back is checked
     - ``CONFIG_USBD_HID_VENDOR``

The first HID interface that fits the chosen application is used; the others are set up and their reports ignored.

Hot-plug is supported: when the HID device is unplugged and re-plugged, the host stack is automatically torn down and re-initialized so the new device is re-enumerated without a board reset.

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

   ./nuwa.py build -b rtl8721f_evb -a zsdk/samples/usb/usbh_hid

Replace the board with any of the supported boards listed in Requirements.

Sample Output
*************

#. Reset the board. The following log shall be printed on the LOGUART console:

   .. code-block:: console

      [HID-I] USBH HID demo start

#. Connect the USB port of the Ameba board to a USB HID device of the chosen type using a USB cable, e.g. a USB headset with in-line volume keys for ``USBH_HID_APP_MEDIA``, or a second Ameba board running ``usbd_hid`` with the matching device type.

#. Once the HID driver enumerates successfully, one ``SETUP`` line per HID interface appears, then the interface used:

   .. code-block:: console

      [HID-I] ATTACH
      [HID-I] SETUP itf 0 sub 0 proto 0 desc 25 OUT 0
      [HID-I] Use itf 0

#. Use the device. The decoded input is printed (without tag prefix):

   * ``USBH_HID_APP_MEDIA``: one line per press, a held key printed once:

     .. code-block:: console

        Volume Up
        Volume Down
        Mute
        Play/Pause
        Stop

   * ``USBH_HID_APP_KEYBOARD``: one line per key press, e.g. ``Key 04 'a' mod 00``, ``Key 04 'A' mod 02`` for Shift+a. ``AT+USBHHID=led,<mask>`` sets the LEDs, see AT commands.
   * ``USBH_HID_APP_MOUSE``: ``[HID-I] Mouse report protocol`` (or ``boot protocol``) once at setup, then one line per report, e.g. ``Mouse L0 R0 M0 x 50 y 0 wheel 0``. The wheel reads 0 in the boot protocol unless the mouse appends it.
   * ``USBH_HID_APP_VENDOR``: ``AT+USBHHID=tx[,<len>]`` sends one Output report; the ``usbd_hid`` vendor device loops it back and ``[HID-I] Vendor loopback <len> bytes OK`` is printed.

#. Unplug the USB device. The detach log appears and the hotplug thread reinitializes the host stack:

   .. code-block:: console

      [HID-I] DETACH
      [HID-I]
      ========== Hotplug #1 ==========
      [HID-I] Free heap: 0x...
      [HID-I] Reinit done

   The hotplug counter increases on every unplug. If the stack cannot be rebuilt, ``[HID-E] Reinit fail: <err>`` and ``[HID-E] Hotplug thread exit`` are printed and the board must be reset.

#. Re-plug the device. It is re-enumerated automatically (steps 3–4 repeat) without a board reset.

#. Reset and check the log via LOGUART console, make sure there is no error reported.

AT Commands
***********

The command name is case-sensitive, the sub commands and values are not.

.. list-table::
   :header-rows: 1

   * - Command
     - Range / default
     - Description
   * - ``AT+USBHHID=led,<mask>``
     - ``0``..``31``, or ``0x0``..``0x1F``
     - ``USBH_HID_APP_KEYBOARD`` only. Set the keyboard LEDs: bit0 Num, bit1 Caps, bit2 Scroll Lock, bit3 Compose, bit4 Kana. Sent through the Interrupt OUT endpoint, or SET_REPORT(Output) when the keyboard has none. Prints ``LED 0x<mask>``.
   * - ``AT+USBHHID=tx[,<len>]``
     - ``1``..``63``, default ``10``
     - ``USBH_HID_APP_VENDOR`` only. Send one Output report 0x02 carrying ``len`` bytes of value ``len & 0xFF``; the device loops it back as Input report 0x01. Prints ``TX <len> bytes``.
   * - ``AT+USBHHID=status``
     - -
     - Print ``app: <USBH_HID_APP>``, ``device: attached|detached`` and ``itf: <index>`` (255 while none), one item per line. Also works without a device.
   * - ``AT+USBHHID=help``
     - -
     - Print the usage, also when the example is not running. ``?`` is the same.

Example (``USBH_HID_APP_KEYBOARD``):

.. code-block:: console

   AT+USBHHID=led,0x02
   [HID-I] LED 0x02
   OK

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
     - ``[HID-E] Not running``
     - ``ERROR: -7``
   * - Unknown sub command
     - ``[HID-E] Invalid cmd: <cmd>, try AT+USBHHID=help``
     - ``ERROR: -2``
   * - ``led`` or ``tx`` in an app that has no such command
     - ``[HID-E] Not support``
     - ``ERROR: -2``
   * - No HID device set up
     - ``[HID-E] No device``
     - ``ERROR: -7``
   * - Bad value
     - ``[HID-E] Usage: AT+USBHHID=<that sub command>``
     - ``ERROR: -2``
   * - The report could not be sent
     - ``[HID-E] LED fail <err>`` / ``[HID-E] TX fail <err>``
     - ``ERROR: -7``
