.. zephyr:code-sample:: ameba-usbd-cdc-acm
   :name: Ameba USB CDC ACM device

   Enumerate as a CDC ACM virtual serial port and echo the received data.

Overview
********

In this application, Ameba is designed as an USB CDC ACM device, USB host can recognize Ameba as a virtual serial port and communicate with it via serial port tools.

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

   ./nuwa.py build -b rtl8721f_evb -a zsdk/samples/usb/usbd_cdc_acm

Replace the board with any of the supported boards listed in Requirements.

Sample Output
*************

#. Reset the board, following log shall be printed on the LOGUART console. The test PASSes only if the lines below show up and no error level log (``-E``) is reported:

   .. code-block:: console

      [ACM-I] USBD CDC ACM demo start
      [USBD-A] INIT
      [ACM-I] ATTACHED

   Notes:

   * ``[USBD-A] INIT`` comes from the USB device core, not from the example.
   * ``[ACM-I] ATTACHED`` is printed once the USB host has enumerated the device, so it only shows up after the cable is connected.
   * On RTL8721F (``rtl8721f_evb``) an extra ``[USB-I] UPHY para from ...`` line is printed by the USB HAL before ``[USBD-A] INIT``.

#. Connect the USB port of Ameba board to USB host (PC or another Ameba board as USB CDC ACM host) with USB cable.

#. Launch any serial port tool (e.g. Realtek Trace Tool), open the virtual serial port against the USB port of Ameba board, send messages to the Ameba board and the board will echo back the received messages. The echo data path prints no log.

   The device enumerates with VID ``0x0BDA`` and the PID of the SoC: ``0x8730`` (RTL8730E (``rtl8730e_evb``)), ``0x8722`` (RTL8721Dx (``rtl872xda_evb``)), ``0xF851`` (RTL8721F (``rtl8721f_evb``)). The peer side can be one of:

   * Linux host: the inbox ``cdc_acm`` driver binds it, ``dmesg`` shows the port name:

     .. code-block:: console

        dmesg | grep ttyACM
        cdc_acm 1-1:1.0: ttyACM0: USB ACM device

     Stop ModemManager first (``sudo systemctl stop ModemManager``), otherwise it probes the new port with AT commands. Then open the port, every typed character shall come back:

     .. code-block:: console

        picocom -b 115200 /dev/ttyACM0

     or check the echo with pyserial:

     .. code-block:: console

        python3 -c "import serial; s=serial.Serial('/dev/ttyACM0', 115200, timeout=1); s.write(b'hello'); print(s.read(5))"
        b'hello'

     The baud rate is not used by the USB link, any value works.

   * Windows 10/11 host: the inbox ``usbser`` driver binds it, the device shows up as ``USB Serial Device (COMx)`` in Device Manager > Ports (COM & LPT); open ``COMx`` with the serial port tool.
   * Another Ameba board running the ``usbh_cdc_acm`` example, see its README.

#. Hotplug check: the example tears down and re-inits the USB stack on every detach, so unplug and re-plug the cable, following log shall be printed for each cycle:

   .. code-block:: console

      [ACM-I] DETACHED
      [USBD-A] DEINIT
      [ACM-I] Free heap: 0x<value>
      [USBD-A] INIT
      [ACM-I] ATTACHED

   The ``Free heap`` value shall stay stable across cycles, a value that keeps dropping indicates a memory leak.

Notes
*****

This example provides no AT command; it runs automatically after boot.

Windows 10/11 needs no driver. Specially for Win7/XP host, please manually install the CDC
ACM driver ``RtkUsbCdcAcmSetup.INF`` in the example directory, and before the installation, please
make sure the VID/PID value used in CDC ACM class is included in the INF file. The nuwa boards use
VID ``0x0BDA`` with PID ``0xF851`` (``rtl8721f_evb``), ``0x8730`` (``rtl8730e_evb``) and ``0x8722``
(``rtl872xda_evb``), all listed in both device sections of the INF:

.. code-block:: ini

   [DeviceList]
   %DESCRIPTION%=DriverInstall, USB\VID_0BDA&PID_8722
   %DESCRIPTION%=DriverInstall, USB\VID_0BDA&PID_8730
   %DESCRIPTION%=DriverInstall, USB\VID_0BDA&PID_F851
   ; Add support for new VID/PID
   [DeviceList.NTamd64]
   %DESCRIPTION%=DriverInstall, USB\VID_0BDA&PID_8722
   %DESCRIPTION%=DriverInstall, USB\VID_0BDA&PID_8730
   %DESCRIPTION%=DriverInstall, USB\VID_0BDA&PID_F851
   ; Add support for new VID/PID

The INF also lists the PIDs of other Ameba SoCs; append a line to both sections for a product with
its own VID/PID.
