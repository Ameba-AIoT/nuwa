.. zephyr:code-sample:: ameba-usbd-vendor
   :name: Ameba USB vendor device

   Loop back BULK, INTR and ISOC data for the usbh_vendor host example.

Overview
********

In this application, Ameba is designed as an USB vendor specific device which can only communicate with the USB vendor specific USB host as defined in ``usbh_vendor`` application, i.e. another Ameba board running the ``usbh_vendor`` example.

The device exposes one BULK, one INTR and one ISOC endpoint pair and loops back every packet it receives: the data received on an OUT endpoint is sent back on the IN endpoint of the same type, directly from the receive callback in the USB ISR. Setting ``VENDOR_BULK_ASYNC_XFER`` / ``VENDOR_INTR_ASYNC_XFER`` / ``VENDOR_ISOC_ASYNC_XFER`` to 1 in ``example_usbd_vendor.c`` moves that loopback into a thread of its own. The endpoint addresses are:

.. list-table::
   :header-rows: 1

   * - SoC
     - BULK IN/OUT
     - INTR IN/OUT
     - ISOC IN/OUT
   * - RTL8721F (``rtl8721f_evb``)
     - 0x86 / 0x03
     - 0x84 / 0x05
     - 0x82 / 0x02
   * - RTL8730E (``rtl8730e_evb``), RTL8721Dx (``rtl872xda_evb``)
     - 0x81 / 0x02
     - 0x85 / 0x05
     - 0x83 / 0x04

Currently it is only for RD internal debug usage and not available as default.

Requirements
************

Supported boards:

* ``rtl8721f_evb``
* ``rtl8730e_evb``
* ``rtl872xda_evb``

Hardware:

None

Building and Running
********************

Build the application with the nuwa meta tool, e.g. for ``rtl8721f_evb``:

.. code-block:: console

   ./nuwa.py build -b rtl8721f_evb -a zsdk/samples/usb/usbd_vendor

Replace the board with any of the supported boards listed in Requirements.

Sample Output
*************

#. Reset the board, following log shall be printed on the LOGUART console. The test PASSes only if the lines below show up and no error level log (``-E``) is reported:

   .. code-block:: console

      [VND-I] USBD VENDOR demo start
      [USBD-A] INIT
      [VND-I] ATTACHED

   Notes:

   * ``[USBD-A] INIT`` comes from the USB device core, not from the example.
   * ``[VND-I] ATTACHED`` is printed once the USB host has enumerated the device, so it only shows up after the cable is connected.
   * On RTL8721F (``rtl8721f_evb``) an extra USB PHY calibration line is printed by the USB HAL right after ``[USBD-A] INIT``: ``[USB-I] UPHY para from autoload``, ``[USB-I] UPHY para from OTP`` or ``[USB-I] UPHY OTP flag 0x<flag>, use default``.
   * Failure lines: ``[VND-E] Create USBD VENDOR thread fail`` or ``[VND-E] USBD VENDOR demo aborted`` (start failed), ``[VND-E] Hotplug thread fail`` (re-init after a detach failed).

#. Connect the USB port of Ameba board to USB vendor host (another Ameba board as USB vendor host) with USB cable.

#. Check the log via LOGUART console, make sure there is no error reported. The loopback prints no log on the device side, the test result is printed on the LOGUART console of the USB vendor host instead, refer to the ``README.md`` of ``usbh_vendor`` for details. The test PASSes when the host prints:

   .. code-block:: console

      [VND-I] ISOC test PASS
      [VND-I] BULK loopback test PASS 100/100
      [VND-I] INTR loopback test PASS 100/100

   The BULK and INTR lines may come in either order, they run in parallel.

#. Hotplug check: the example tears down and re-inits the USB stack on every detach, so unplug and re-plug the cable, following log shall be printed for each cycle:

   .. code-block:: console

      [VND-I] DETACHED
      [USBD-A] DEINIT
      [VND-I] Free heap: 0x<value>
      [USBD-A] INIT
      [VND-I] ATTACHED

   The ``Free heap`` value shall stay stable across cycles, a value that keeps dropping indicates a memory leak.

Notes
*****

This example provides no AT command; it runs automatically after boot.

For other chips, refer to the AN for setup guide.
