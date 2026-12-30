.. zephyr:code-sample:: ameba-usbh-cdc-acm
   :name: Ameba USB CDC ACM host

   Talk to a CDC ACM device attached to the USB host port.

Overview
********

In this application, Ameba is designed as an USB CDC ACM host which can communicate with specific USB CDC ACM device as defined in ``usbd_cdc_acm`` application.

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

   ./nuwa.py build -b rtl8721f_evb -a zsdk/samples/usb/usbh_cdc_acm

Replace the board with any of the supported boards listed in Requirements.

Sample Output
*************

#. Prepare the peer device: build the ``usbd_cdc_acm`` example (``./nuwa.py build -b <board> -a zsdk/samples/usb/usbd_cdc_acm``) and flash it to another Ameba board. It echoes back every bulk OUT transfer, which the loopback test of this example relies on.

#. Reset the host board, following log shall be printed on the LOGUART console, make sure there is no USB related error reported:

   .. code-block:: console

      [ACM-I] USBH CDC ACM demo start
      [ACM-I] INIT
      [ACM-I] Wait for device attach

#. Connect the USB port of the peer board to the USB port of the host board with USB cable. Each enumerated device runs a long run until it is unplugged. One cycle opens the port as a PC terminal does (SET_LINE_CODING, a different baud rate per cycle, read back and compared, then DTR/RTS on), runs ``USBH_CDC_ACM_ROUNDS_PER_OPEN`` (10) rounds of ``USBH_CDC_ACM_LOOPBACK_CNT`` (100) bulk loopback transfers of 1024 bytes, each one checked against the numbered pattern sent (``USBH_CDC_ACM_CHECK_DATA``), closes the port (DTR/RTS off), and starts the next cycle after ``USBH_CDC_ACM_REOPEN_DELAY_MS`` (100 ms). If the test runs successfully, the console will show one line per cycle:

   .. code-block:: console

      [ACM-I] ATTACH
      [ACM-I] SETUP
      [ACM-I] Long run start, 10 x 100 x 1024B per open
      [ACM-I] Cycle 1 PASS: pass 1000 fail 0, total pass 1000 fail 0, heap 0x<value>
      [ACM-I] Cycle 2 PASS: pass 1000 fail 0, total pass 2000 fail 0, heap 0x<value>
      ...

   A failed transfer is counted and the run goes on; after ``USBH_CDC_ACM_MISS_MAX`` (3) failures in a row the rest of the cycle is given up. A cycle reads ``FAIL`` if any open, close or transfer step failed, with the cause printed before it: ``Open fail: <err>``, ``Line coding <rate>, want <rate>``, ``Close fail: <err>``, ``TX fail: <err>``, ``TX timeout``, ``RX fail: <err>``, ``RX timeout``, ``Data err: ...``. After ``USBH_CDC_ACM_REBUILD_FAIL_CYCLES`` (3) cycles in a row without a single good transfer, ``No data in 3 cycles, rebuild stack`` is printed and the stack is rebuilt as on a replug, which enumerates the device again and starts a new run. The totals are kept across replugs. The ``heap`` value shall stay stable across cycles.

#. Hotplug check: the example tears down and re-inits the USB stack on every detach, so unplug and re-plug the cable, following log shall be printed for each cycle, followed by a new long run as in step 3:

   .. code-block:: console

      [ACM-I] DETACH
      [ACM-I] DEINIT
      [ACM-I] Free heap: 0x<value>
      [ACM-I] INIT
      [ACM-I] Reinit done
      [ACM-I] ATTACH
      [ACM-I] SETUP

   The ``Free heap`` value shall stay stable across cycles, a value that keeps dropping indicates a memory leak.

Notes
*****

This example provides no AT command; it runs automatically after boot.

The interrupt IN (notify) test is disabled by default. To run it, set ``CONFIG_USBH_CDC_ACM_NOTIFY=y`` in ``prj.conf``

Set ``USBH_CDC_ACM_TP_TEST`` to ``1`` in ``example_usbh_cdc_acm.c`` for a throughput test: each cycle runs its 1000 transfers on a TX and an RX thread at once, without a data check, and prints ``TP TX <n> KB/s (<cnt>), RX <n> KB/s (<cnt>)`` before the cycle line. A cycle FAILs only on TX transfers that did not complete; RX counts what the peer echoed back, which is less than TX with the default ``usbd_cdc_acm`` peer, as it drops an OUT packet while its IN is still busy.
