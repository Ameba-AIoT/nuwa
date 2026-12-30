.. zephyr:code-sample:: ameba-usbd-cdc-ecm
   :name: Ameba USB CDC ECM device

   Enumerate as a CDC ECM USB Ethernet adapter and serve the host with DHCP.

Overview
********

In this application, Ameba is designed as an USB CDC ECM device which can communicate with USB CDC ECM host (e.g., Ubuntu PC) and do DHCP test.

The topology:

.. code-block:: console

   [Ameba] ---USB Cable--- [USB CDC ECM Host]

On nuwa the link is a Zephyr Ethernet network interface on the Zephyr network stack, see
``usb_eth_itf.h`` of the USB stack (``common/app``), its frames through ``usb_eth_adapter.h``: the board side address is ``192.168.45.1/24`` and the Zephyr DHCPv4
server of the board leases ``192.168.45.100`` onwards to the host. ping and iperf run from the
Zephyr shell, ``net ping`` and ``zperf`` (iperf2 compatible), in place of the SDK ``AT+PING`` and
``AT+IPERF``; the USB AT commands of the example are kept. The board brings up no other network
interface.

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

   ./nuwa.py build -b rtl8721f_evb -a zsdk/samples/usb/usbd_cdc_ecm

Replace the board with any of the supported boards listed in Requirements.

Sample Output
*************

#. Reset the board, following log shall be printed on the LOGUART console. The test PASSes only if the lines below show up and no error level log (``-E``) is reported:

   .. code-block:: console

      [ECM-I] USBD CDC ECM demo start
      [USBD-A] INIT
      [ECM-I] Enter link status task!

   Notes:

   * ``[USBD-A] INIT`` comes from the USB device core, not from the example.
   * On RTL8721F (``rtl8721f_evb``) an extra ``[USB-I] UPHY para from ...`` line is printed by the USB HAL before ``[USBD-A] INIT``.

#. Connect the USB port of Ameba board to USB host (a Linux PC, see Linux host, or another Ameba board running the ``usbh_cdc_ecm`` example) with USB cable. Windows has no inbox CDC ECM driver, use a Linux host.

#. If the test run success, the console will show:

   .. code-block:: console

      [ECM-I] Status change 0 -> 1
      [ECM-I] Attached
      [ECM-I] DHCP Server MAC: 02:11:22:33:44:56
      [ECM-I] Device IP: 192.168.45.1
      [ECM-I] DHCP Server started

   ``DHCP Server MAC`` is the MAC of the board side of the link; the host side network interface gets MAC ``02:11:22:33:44:55``. The DHCP server lines show up once the host has activated the data interface.

#. After the host gets its IP address (the first lease is ``192.168.45.100``), ping the host from the
   board shell, no packet shall be lost:

   .. code-block:: console

      uart:~$ net ping -c 10 192.168.45.100

#. The example also supports the iperf test with ``zperf``, see Linux host.

#. Hotplug check: the example tears down and re-inits the USB stack on every detach, so unplug and re-plug the cable, following log shall be printed for each cycle:

   .. code-block:: console

      [ECM-I] Status change 1 -> 2
      [ECM-I] DETACHED
      [USBD-A] DEINIT
      [ECM-I] Free heap 0x<value>
      [USBD-A] INIT
      [ECM-I] Reinit done
      [ECM-I] Stopping USB ECM DHCP Server...
      [ECM-I] DHCP Server stopped

   After re-plug:

   .. code-block:: console

      [ECM-I] Status change 0 -> 1
      [ECM-I] Attached
      [ECM-I] DHCP Server MAC: 02:11:22:33:44:56
      [ECM-I] Device IP: 192.168.45.1
      [ECM-I] DHCP Server started

   The ``Free heap`` value shall stay stable across cycles, a value that keeps dropping indicates a memory leak. The DHCP server lines come from a separate thread polling every second, so they may interleave with the lines above.

AT Commands
***********

The command name is case-sensitive, the sub commands and values are not.

.. list-table::
   :header-rows: 1

   * - Command
     - Range / default
     - Description
   * - ``AT+USBDECM=link,<0|1|on|off>``
     - ``1``/``on``: up, ``0``/``off``: down
     - Report the upper-layer network link state to the host. The call is edge-triggered, repeating the same value is a no-op inside the class driver. The example reports up after every class init; the host only sees the link up while its data interface is active.
   * - ``AT+USBDECM=status``
     - -
     - Print ``host: attached|detached``, ``link: up|down`` and ``dhcp: on|off``, one item per line.
   * - ``AT+USBDECM=help``
     - -
     - Print the usage, also when the example is not running. ``?`` is the same.

Example:

.. code-block:: console

   AT+USBDECM=link,0
   [ECM-I] Link down
   OK
   [ECM-I] Stopping USB ECM DHCP Server...
   [ECM-I] DHCP Server stopped

   AT+USBDECM=link,on
   [ECM-I] Link up
   OK
   [ECM-I] DHCP Server MAC: 02:11:22:33:44:56
   [ECM-I] Device IP: 192.168.45.1
   [ECM-I] DHCP Server started

   AT+USBDECM=status
   [ECM-I] host: attached
   [ECM-I] link: up
   [ECM-I] dhcp: on
   OK

The link thread of the example follows the link state seen by the host, so it stops the DHCP server within a second after ``link,0`` and starts it again after ``link,1``. On a Linux host ``ip link show enx021122334455`` shows ``NO-CARRIER`` after ``link,0`` and the carrier back after ``link,1``.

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
     - ``[ECM-E] Not running``
     - ``ERROR: -7``
   * - Unknown sub command
     - ``[ECM-E] Invalid cmd: <cmd>, try AT+USBDECM=help``
     - ``ERROR: -2``
   * - Bad value
     - ``[ECM-E] Usage: AT+USBDECM=link,<0|1|on|off>``
     - ``ERROR: -2``
   * - The class refused the change
     - ``[ECM-E] Link fail <err>``
     - ``ERROR: -7``

Linux host
**********

#. The inbox ``cdc_ether`` driver binds the device, check with ``dmesg``:

   .. code-block:: console

      cdc_ether 1-1:1.0 eth0: register 'cdc_ether' at usb-..., CDC Ethernet Device, 02:11:22:33:44:55
      cdc_ether 1-1:1.0 enx021122334455: renamed from eth0

   The interface name depends on the distribution, ``enx021122334455`` is the name derived from the MAC.

#. NetworkManager usually runs DHCP on its own. Otherwise request a lease by hand and check it:

   .. code-block:: console

      sudo dhclient enx021122334455
      ip addr show enx021122334455

   The interface shall get ``192.168.45.100/24``.

#. Ping the board, no packet shall be lost:

   .. code-block:: console

      ping -c 10 192.168.45.1

#. Throughput with iperf2: the board runs ``zperf``, the PC shall run iperf2 (not iperf3):

   .. list-table::
      :header-rows: 1

      * - Test
        - Board
        - PC
      * - TCP, board receives
        - ``zperf tcp download 5001``
        - ``iperf -c 192.168.45.1 -i 1 -t 10``
      * - TCP, board sends
        - ``zperf tcp upload 192.168.45.100 5001 10 1460``
        - ``iperf -s``
      * - UDP, board receives
        - ``zperf udp download 5001``
        - ``iperf -c 192.168.45.1 -u -b 30M -i 1 -t 10 -l 1460``
      * - UDP, board sends
        - ``zperf udp upload 192.168.45.100 5001 10 1460 30M``
        - ``iperf -s -u``

   Keep the packet size at most 1460 bytes for TCP, and at most 1472 bytes for UDP so a datagram fits
   one Ethernet frame without IP fragmentation. ``zperf tcp download stop`` and
   ``zperf udp download stop`` end a board server, ``zperf help`` lists the options.

Notes
*****

For other chips, refer to the AN for setup guide.
