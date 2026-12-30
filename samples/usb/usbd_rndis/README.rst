.. zephyr:code-sample:: ameba-usbd-rndis
   :name: Ameba USB RNDIS device

   Enumerate as an RNDIS USB Ethernet adapter and serve the host with DHCP.

Overview
********

In this application, Ameba is designed as an USB RNDIS (Remote NDIS 1.0) device which can communicate with an RNDIS host (Windows inbox driver, Linux ``rndis_host``, or another Ameba board running ``usbh_rndis``) and do DHCP test.

The topology:

.. code-block:: console

   [Ameba] ---USB Cable--- [USB RNDIS Host]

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

   ./nuwa.py build -b rtl8721f_evb -a zsdk/samples/usb/usbd_rndis

Replace the board with any of the supported boards listed in Requirements.

Sample Output
*************

#. Reset the board, following log shall be printed on the LOGUART console. The test PASSes only if the lines below show up and no error level log (``-E``) is reported:

   .. code-block:: console

      [RNDIS-I] USBD RNDIS demo start
      [USBD-A] INIT
      [RNDIS-I] Enter link status task!

   Notes:

   * ``[USBD-A] INIT`` comes from the USB device core, not from the example.
   * On RTL8721F (``rtl8721f_evb``) an extra ``[USB-I] UPHY para from ...`` line is printed by the USB HAL before ``[USBD-A] INIT``.

#. Connect the USB port of Ameba board to USB host (a Linux PC, see Linux host, or another Ameba board running the ``usbh_rndis`` example) with USB cable. Windows binds its inbox RNDIS driver ("Remote NDIS Compatible Device") automatically.

#. If the test run success, the console will show:

   .. code-block:: console

      [RNDIS-I] Status change 0 -> 1
      [RNDIS-I] Attached
      [RNDIS-I] DHCP Server MAC: 02:11:22:33:44:56
      [RNDIS-I] Device IP: 192.168.45.1
      [RNDIS-I] DHCP Server started

   ``DHCP Server MAC`` is the MAC of the board side of the link; the host side network interface gets MAC ``02:11:22:33:44:55``. The DHCP server lines show up once the host has set the RNDIS packet filter.

#. After the host gets its IP address (the first lease is ``192.168.45.100``), ping the host from the
   board shell, no packet shall be lost:

   .. code-block:: console

      uart:~$ net ping -c 10 192.168.45.100

#. The example also supports the iperf test with ``zperf``, see Linux host.

#. Hotplug check: the example tears down and re-inits the USB stack on every detach, so unplug and re-plug the cable, following log shall be printed for each cycle:

   .. code-block:: console

      [RNDIS-I] Status change 1 -> 2
      [RNDIS-I] DETACHED
      [USBD-A] DEINIT
      [RNDIS-I] Free heap 0x<value>
      [USBD-A] INIT
      [RNDIS-I] Reinit done
      [RNDIS-I] Stopping USB RNDIS DHCP Server...
      [RNDIS-I] DHCP Server stopped

   After re-plug:

   .. code-block:: console

      [RNDIS-I] Status change 0 -> 1
      [RNDIS-I] Attached
      [RNDIS-I] DHCP Server MAC: 02:11:22:33:44:56
      [RNDIS-I] Device IP: 192.168.45.1
      [RNDIS-I] DHCP Server started

   The ``Free heap`` value shall stay stable across cycles, a value that keeps dropping indicates a memory leak. The DHCP server lines come from a separate thread polling every second, so they may interleave with the lines above.

AT Commands
***********

The command name is case-sensitive, the sub commands and values are not.

.. list-table::
   :header-rows: 1

   * - Command
     - Range / default
     - Description
   * - ``AT+USBDRNDIS=link,<0|1|on|off>``
     - ``1``/``on``: up, ``0``/``off``: down
     - Report the upper-layer network link state to the host. The call is edge-triggered, repeating the same value is a no-op inside the class driver. The example reports up after every class init; the host only sees the link up once it has set a non-zero packet filter. A change is reported with ``REMOTE_NDIS_INDICATE_STATUS_MSG`` (media connect / disconnect).
   * - ``AT+USBDRNDIS=status``
     - -
     - Print ``host: attached|detached``, ``link: up|down`` and ``dhcp: on|off``, one item per line.
   * - ``AT+USBDRNDIS=help``
     - -
     - Print the usage, also when the example is not running. ``?`` is the same.

Example:

.. code-block:: console

   AT+USBDRNDIS=link,0
   [RNDIS-I] Link down
   OK
   [RNDIS-I] Stopping USB RNDIS DHCP Server...
   [RNDIS-I] DHCP Server stopped

   AT+USBDRNDIS=link,on
   [RNDIS-I] Link up
   OK
   [RNDIS-I] DHCP Server MAC: 02:11:22:33:44:56
   [RNDIS-I] Device IP: 192.168.45.1
   [RNDIS-I] DHCP Server started

   AT+USBDRNDIS=status
   [RNDIS-I] host: attached
   [RNDIS-I] link: up
   [RNDIS-I] dhcp: on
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
     - ``[RNDIS-E] Not running``
     - ``ERROR: -7``
   * - Unknown sub command
     - ``[RNDIS-E] Invalid cmd: <cmd>, try AT+USBDRNDIS=help``
     - ``ERROR: -2``
   * - Bad value
     - ``[RNDIS-E] Usage: AT+USBDRNDIS=link,<0|1|on|off>``
     - ``ERROR: -2``
   * - The class refused the change
     - ``[RNDIS-E] Link fail <err>``
     - ``ERROR: -7``

Windows host
************

Windows 10/11 binds the inbox "Remote NDIS Compatible Device" driver to the Wireless Controller / RF / RNDIS interface class without any INF. The new network adapter gets its IP by DHCP from the board; check it with ``ipconfig``, then ``ping 192.168.45.1``.

Linux host
**********

#. The inbox ``rndis_host`` driver binds the device, check with ``dmesg``:

   .. code-block:: console

      rndis_host 1-1:1.0 usb0: register 'rndis_host' at usb-..., RNDIS device, 02:11:22:33:44:55
      rndis_host 1-1:1.0 enx021122334455: renamed from usb0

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
