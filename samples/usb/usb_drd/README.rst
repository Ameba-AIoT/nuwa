.. zephyr:code-sample:: ameba-usb-drd
   :name: Ameba USB DRD app switcher

   Build several USB examples into one image and switch between them at runtime.

Overview
********

In this application, Ameba is an USB DRD (dual role device) that builds several USB examples into one image and switches between them at runtime with the ``AT+USBAPP`` command, in any direction: device <-> host, host <-> host and device <-> device. Only one app owns the USB controller at a time.

The apps built in are the examples whose class is enabled in ``prj.conf``. By default only ``usbd_msc`` and ``usbh_msc`` are enabled; the others are listed there commented out, uncomment a group to add its app.

Each app behaves as its own example; see the README of that example for its test procedure and expected log. An app that has an AT command names it ``AT+USB<D|H><APP>`` after itself, so no two apps share a command.

The network apps (``usbd_cdc_ecm``, ``usbd_cdc_ncm``, ``usbd_rndis``, ``usbh_cdc_ecm``, ``usbh_cdc_ncm``, ``usbh_rndis`` and ``usbh_composite_cdc_acm_ecm``) share the one USB Ethernet interface of the Zephyr network stack, ``usb_eth_itf.h`` of the USB stack (``common/app``), and its frame path ``usb_eth_adapter.h``: each registers its TX at start and drops it at stop, and a start while another network app holds the interface fails with ``-RTK_ERR_BUSY``. A stop of the network app takes the interface down (DHCP server or client stopped, link down) before the USB stack goes away, and a later start brings it up again from scratch. The 4G dongle option of the ACM host class (``CONFIG_USBH_CDC_ACM_4G_DONGLE``) builds ``usbh_composite_cdc_acm_ecm`` in place of ``usbh_cdc_ecm``, and leaves ``usbh_cdc_acm`` out.

On nuwa the image builds in the apps of ``zsdk/samples/usb``: the SDK apps ``usbd_uvc`` and ``usbh_wifi_bridge`` are not part of it. The device and host cores are the one prebuilt ``lib_usb_drd.a`` (``CONFIG_USB_DRD_AMEBA``), the app manager is ``common/app/usb_app_mgr.c`` of the USB stack (``CONFIG_USB_APP_MGR``), and the sources of each app are built from its own example directory, see ``CMakeLists.txt``.

Classes with exclusive Kconfig choices can only take one value per image: the device HID type (mouse for ``usbd_hid``, headset buttons for ``usbd_composite_hid_uac``), the UAC version, record option and record format, and the MSC media are the ones selected in ``prj.conf``.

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

   ./nuwa.py build -b rtl8721f_evb -a zsdk/samples/usb/usb_drd

Replace the board with any of the supported boards listed in Requirements.

``prj.conf`` selects the DRD mode and groups the options of each app, with comments: uncomment a group to add its app, with the remaining options of the standalone example of that app (network stack, heap, stack sizes), and add its devicetree nodes to ``boards/<board>.overlay`` (e.g. the codec of the ``usbd_uac`` board overlay, the TRNG of the network apps on ``rtl8721f_evb``). The boards overlays of this example hold the SD card of ``usbd_msc``.

``CONFIG_USB_APP_DEFAULT`` names an app started at boot, e.g. ``"usbh_msc"``; leave it empty to start none.

Sample Output
*************

#. Reset the board, following log shall be printed on the LOGUART console, listing the apps built in:

   .. code-block:: console

      [DRD-I] USB DRD demo start
      [APP-I] Apps (2):
        usbd_msc device
        usbh_msc host

#. Commands

   .. list-table::
      :header-rows: 1

      * - Command
        - Description
      * - ``AT+USBAPP=list``
        - List the apps built in, ``*`` marks the running one.
      * - ``AT+USBAPP=start,<app>``
        - Start an app; the controller must be free.
      * - ``AT+USBAPP=stop``
        - Stop the running app and release everything it owns.
      * - ``AT+USBAPP=switch,<app>[,<ms>]``
        - Stop the running app, wait ``ms`` (0..10000, default 500) so the peer sees the disconnect, then start ``app``.
      * - ``AT+USBAPP=status``
        - Print ``app: <name>|none``, ``switch: <count>``, ``heap: <free heap>`` and ``broken: yes|no``, one item per line.
      * - ``AT+USBAPP=help``
        - Print the usage.

   Every command ends with ``OK`` or ``ERROR: <code>``. App names are case-insensitive. ``help`` works at any time; ``stop`` with no app running does nothing and ends with ``OK``. Start and stop print the free heap, which shall stay stable across repeated switches:

   .. code-block:: console

      [APP-I] Start usbd_cdc_acm (device), heap 0x...
      [APP-I] Stop usbd_cdc_acm, heap 0x...->0x...

#. Test flow with the default ``prj.conf`` (``usbd_msc`` and ``usbh_msc``); ``usbd_msc`` uses the SD card (SDIO mode) media by default, so insert an SD card, and ``usbh_msc`` needs a U-disk on the host port. The log of the app itself (see its README) is printed between these lines:

   .. code-block:: console

      AT+USBAPP=start,usbd_msc
      [APP-I] Start usbd_msc (device), heap 0x...
      OK

      AT+USBAPP=start,usbh_msc
      [APP-E] usbd_msc running, stop or switch
      ERROR: -3

      AT+USBAPP=switch,usbh_msc,1000
      [APP-I] Stop usbd_msc, heap 0x...->0x...
      [APP-I] Start usbh_msc (host), heap 0x...
      OK

      AT+USBAPP=status
      [APP-I] app: usbh_msc
      [APP-I] switch: 1
      [APP-I] heap: 0x...
      [APP-I] broken: no
      OK

      AT+USBAPP=list
      [APP-I] Apps (2):
        usbd_msc device
        usbh_msc host *
      OK

      AT+USBAPP=stop
      [APP-I] Stop usbh_msc, heap 0x...->0x...
      OK

   Repeat the ``switch`` in both directions; the switch count shall increase and the heap shall stay stable.

#. Error cases:

   .. list-table::
      :header-rows: 1

      * - Case
        - Log
        - End
      * - No parameter
        - The usage
        - ``ERROR: -2``
      * - The manager failed to initialize at boot
        - ``[APP-E] Not running``
        - ``ERROR: -7``
      * - ``start`` with an app not built in
        - ``[APP-E] Usage: AT+USBAPP=start,<app>, see AT+USBAPP=list``
        - ``ERROR: -2``
      * - ``switch`` with an app not built in, or ``ms`` out of 0..10000 or not a number
        - ``[APP-E] Usage: AT+USBAPP=switch,<app>[,<ms>], ms 0..10000, see AT+USBAPP=list``
        - ``ERROR: -2``
      * - ``start`` while an app runs
        - ``[APP-E] <app> running, stop or switch``
        - ``ERROR: -3``
      * - Unknown sub command
        - ``[APP-E] Invalid cmd: <cmd>, try AT+USBAPP=help``
        - ``ERROR: -2``
      * - The app start fails
        - ``[APP-E] Start <app> fail: <ret>``
        - ``ERROR: <ret>``
      * - The app stop fails
        - ``[APP-E] Stop <app> fail: <ret>``
        - ``ERROR: <ret>``
      * - ``start`` or ``switch`` after a failed stop
        - ``[APP-E] A stop failed, reset the board``
        - ``ERROR: -7``
      * - ``CONFIG_USB_APP_DEFAULT`` names an app not built in (at boot)
        - ``[APP-E] Auto-start app <app> not built in``
        - -
      * - The auto-start app fails to start (at boot)
        - ``[APP-E] Auto-start <app> fail``
        - -

#. If a stop, or the rollback of a failed start, times out (an app thread does not leave in time) the app keeps its resources, ``status`` reports ``broken: yes`` and no further app can be started until the board is reset.

Notes
*****

* Host apps need VBUS on the host port, see the board rework table above.
