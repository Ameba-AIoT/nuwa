.. zephyr:code-sample:: ameba-usbh-cdc-ecm
   :name: Ameba USB CDC ECM host

   Reach the network through a CDC ECM USB Ethernet adapter.

Overview
********

In this application, Ameba is designed as an USB CDC ECM host which can communicate with USB CDC ECM device and do DHCP test.
The topology:

.. code-block:: console

   [Ameba] ---USB Cable--- [USB CDC ECM device] ---RJ45--- [Router]

On nuwa the link is a Zephyr Ethernet network interface on the Zephyr network stack, see
``usb_eth_itf.h`` of the USB stack (``common/app``), its frames through ``usb_eth_adapter.h``, and the Zephyr DHCPv4 client gets the board address from the network
behind the device. The board brings up no other network interface, Wi-Fi included, so the default
route is always the USB link. ping and iperf run from the Zephyr shell, ``net ping`` and ``zperf``
(iperf2 compatible), in place of the SDK ``AT+PING``, ``AT+IPERF`` and ``AT+IPERF3``.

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

   ./nuwa.py build -b rtl8721f_evb -a zsdk/samples/usb/usbh_cdc_ecm

Replace the board with any of the supported boards listed in Requirements.

Sample Output
*************

#. Set up the test environment as the topology. The USB CDC ECM device can be:

   * any USB Ethernet adapter that implements the standard CDC ECM class;
   * a Realtek RTL8152 / RTL8153 / RTL8156 USB Ethernet adapter (VID 0x0BDA). For these the host also programs the MAC address ``00:11:22:33:44:55`` and the LED setting given by the example into the adapter;
   * another Ameba board running the ``usbd_cdc_ecm`` example. It has no RJ45 side: it is the DHCP server itself at 192.168.45.1, and its first lease is 192.168.45.100.

#. Reset the board, following log shall be printed on the LOGUART console, make sure there is no USB related error reported:

   .. code-block:: console

      [ECM-I] USBH CDC ECM demo start
      [ECM-I] INIT
      [ECM-I] Enter link status task
      [ECM-I] ECM link is down (1)

   ``ECM link is down (<n>)`` repeats every 10 s while no device is attached or its Ethernet link is down.

#. Connect the USB CDC ECM device. If the test runs successfully, the console will show:

   .. code-block:: console

      [ECM-I] ATTACH
      [ECM-I] SETUP
      [ECM-I] Do DHCP
      [ECM-I] MAC[00 11 22 33 44 55]
      <inf> usb_eth_itf: USB Ethernet got IP 192.168.1.100
      [ECM-I] Switch to link

   The ``MAC[...]`` line shows the MAC address the device uses (``00 11 22 33 44 55`` for a Realtek RTL815x adapter, the adapter's own MAC otherwise), and ``USB Ethernet got IP`` the address assigned by DHCP. If DHCP fails, ``<wrn> usb_eth_itf: DHCP timeout`` (after 30 s) and ``[ECM-I] DHCP fail, retry`` are printed and DHCP is retried 1 s later.

#. After getting the IP address, ping the router from the board shell, no packet shall be lost:

   .. code-block:: console

      uart:~$ net ping -c 10 <router_ip>

#. The example also supports throughput tests with ``zperf``, see Throughput test.

#. Hotplug check: the example tears down and re-inits the USB stack on every detach, so unplug and re-plug the USB cable, following log shall be printed for each cycle (``Switch to unlink (detach event)`` comes from the link thread, so its position may vary), followed by the log of step 3:

   .. code-block:: console

      [ECM-I] DETACH
      [ECM-I] Switch to unlink (detach event)
      [ECM-I] DEINIT
      [ECM-I] Free heap: 0x<value>
      [ECM-I] INIT
      [ECM-I] Reinit done

   The ``Free heap`` value shall stay stable across cycles, a value that keeps dropping indicates a memory leak.

#. Ethernet cable check, for a device with VID 0x0BDA only (for other VIDs the example takes the link as always up once enumerated): unplug the RJ45 cable of the adapter, ``[ECM-I] Switch to unlink`` is printed; plug it in again, the log from ``Do DHCP`` in step 3 is printed again.

Throughput test
***************

The topology:

.. code-block:: console

   [Ameba] ---USB Cable--- [USB CDC ECM device] ---RJ45--- [Router] ---RJ45--- PC

Once ``Switch to link`` is printed, the USB link carries the board traffic, the board has no other
network interface. Connect the PC to the same network by cable.

The board runs iperf2 with ``zperf``; the PC shall use iperf2 (not iperf3). Replace ``<PC_IP>`` with
the PC address and ``<BOARD_IP>`` with the address of the ``USB Ethernet got IP`` line. The default
port is 5001.

.. list-table::
   :header-rows: 1

   * - Test
     - Board
     - PC
   * - TCP, board sends
     - ``zperf tcp upload <PC_IP> 5001 10 1460``
     - ``iperf -s``
   * - TCP, board receives
     - ``zperf tcp download 5001``
     - ``iperf -c <BOARD_IP> -i 1 -t 10``
   * - UDP, board sends
     - ``zperf udp upload <PC_IP> 5001 10 1460 40M``
     - ``iperf -s -u``
   * - UDP, board receives
     - ``zperf udp download 5001``
     - ``iperf -c <BOARD_IP> -u -b 30M -i 1 -t 10 -l 1460``

Keep the packet size at most 1460 bytes for TCP, and at most 1472 bytes for UDP so a datagram fits
one Ethernet frame without IP fragmentation. ``zperf tcp download stop`` and
``zperf udp download stop`` end a board server, ``zperf help`` lists the options.

Notes
*****

This example provides no AT command; it runs automatically after boot.

For other chips, refer to the AN for setup guide.
