.. zephyr:code-sample:: ameba-usbd-composite-cdc-acm-uac
   :name: Ameba USB CDC ACM and Audio composite device

   Combine a CDC ACM serial port and a USB Audio Class function in one device.

Overview
********

In this application, Ameba is designed as a USB CDC ACM and UAC composite device, USB host can recognize Ameba as a CDC virtual serial port, an audio speaker and, with the record option (``CONFIG_USBD_UAC_RECORD``, on by default in ``prj.conf``), a microphone, which loops a built-in clip of the spoken word "Realtek" to the host on demand.

Both functions run at High Speed on an HS-capable SoC, UAC 1.0 included: it keeps one packet per ms (bInterval 4).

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

   ./nuwa.py build -b rtl8721f_evb -a zsdk/samples/usb/usbd_composite_cdc_acm_uac

Replace the board with any of the supported boards listed in Requirements.

Sample Output
*************

#. Reset the board, following log shall be printed on the LOGUART console. The test PASSes only if the lines below show up and no error level log (``-E``) is reported:

   .. code-block:: console

      [COMP-I] USBD ACM+UAC comp demo start
      [USBD-A] INIT
      [COMP-I] ATTACHED

   Notes:

   * ``[USBD-A] INIT`` comes from the USB device core, not from the example.
   * ``[COMP-I] ATTACHED`` is printed once the USB host has enumerated the device, so it only shows up after the cable is connected.
   * On RTL8721F (``rtl8721f_evb``) an extra ``[USB-I] UPHY para from ...`` line is printed by the USB HAL before ``[USBD-A] INIT``.

#. Connect the USB port of Ameba board to USB UAC host (for example PC) with USB cable.

#. Launch any serial port tool (e.g. Realtek Trace Tool), open the virtual serial port against the USB port of Ameba board, send messages to the Ameba board and the board will echo back the received messages. The echo data path prints no log.
   On Linux the port is ``/dev/ttyACMx`` (stop ModemManager first, e.g. ``sudo systemctl stop ModemManager``, then ``picocom -b 115200 /dev/ttyACM0``); on Windows 10/11 it is ``USB Serial Device (COMx)``.

#. After the USB Audio driver is successfully loaded, USB host end will recognize Ameba as an audio device.

#. Play music on a PC, with a speaker on the RTL8730E line out, sound will come out.

   .. code-block:: console

      - Open the OS Sound Bar, enable the Realtek ACM+UAC Composite Device speaker device if it is disabled. Locate the device in the Device Manager and enable it manually.
      - Open the OS Sound Bar, set Realtek ACM+UAC Composite Device Speaker as default device.
      - Open the Sound Control Panel, select the Realtek ACM+UAC Composite Device Speaker device -- configure the speakers -- choose a specific channel setup -- finalize the configuration, and then click Test.
      - With a speaker on the RTL8730E line out, sound will play.

   On a Linux PC, find the card with ``aplay -l`` (``Realtek ACM+UAC Composite Device``), then play a file or a test tone on it:

   .. code-block:: console

      aplay -D plughw:<card>,0 test.wav
      speaker-test -D plughw:<card>,0 -c 2 -r 48000 -F S16_LE -t sine

   The device declares UAC 1.0 playback at 44.1 kHz and 48 kHz, 2 channels, 16-bit (the defaults of the ``UAC`` menu).

#. Once the host selects an audio format and starts the stream, the playback worker brings up the audio track and following log is printed:

   .. code-block:: console

      [COMP-I] Audio track demo begin
      [COMP-I] Audio ch:2,rate:48000,bits=16
      [COMP-I] Track buf size:<value>
      [COMP-I] UAC stop 0

   The reported channel count, sample rate and bit width shall match the format selected on the host side. ``Track buf size`` is printed once the local playback stream is started; if the audio framework reports no minimum size, ``Track buf resize to <value>`` is printed before it. The board plays 2 channels: a stereo stream is played as is, and with ``COMP_UAC_DEMUX_CH_DEBUG`` set to 1 in ``example_usbd_composite_cdc_acm_uac.c`` (default) a stream of 4 or more channels is cut down to its front left and right channels; set it to 0 to hand every channel to the audio framework. On nuwa the RTL8730E (``rtl8730e_evb``) plays to the line out of the audio codec, the speaker connector of the EVB through the amplifier enabled by PB19, see ``boards/rtl8730e_evb.overlay``; 16-bit and 32-bit streams are played, a 24-bit stream is refused by the audio track. The host volume and mute scale the data on the board. The playback data path itself prints no log. The lines above are printed again every time the host switches the format.

   On RTL8721F (``rtl8721f_evb``) and RTL8721Dx (``rtl872xda_evb``), which have no audio codec driver on nuwa, no local playback stream is opened: ``[COMP-W] No local playback, count only`` is printed in place of ``Track buf size``, then a ``[COMP-I] Audio track get <len> <total>`` line every 10 s, ``<total>`` shall keep growing while the host plays.

#. With the record option built, the microphone streams 16 kHz, 2 channels, 16-bit. The following guide demonstrates how to capture and verify the recording data path using Windows 11 and Audacity as the test environment.

   .. code-block:: console

      - Configure Recording Software: Launch Audacity. Navigate to Audio Setup > Recording Device and select the target device: Microphone (Realtek ACM+UAC Composite Device).
      - Initialize Data Stream: Click the Record button on the Audacity toolbar to prepare the Host to receive audio frames.
      - Execute Test Command: In the device's serial console (UART), execute "AT+USBDACMUAC=record,1" command to trigger data transmission, and "AT+USBDACMUAC=record,0" to stop it.
      - Verify Output: Audacity receives the spoken word "Realtek" repeated once per second. Stop, then play back the track: each repetition shall sound the same, a click, a gap or a pitch shift indicates lost or misplaced packets.

   On a Linux PC, start the capture first, then trigger the replay on the board:

   .. code-block:: console

      arecord -D plughw:<card>,0 -c 2 -r 16000 -f S16_LE -d 10 rec.wav     # on the PC
      AT+USBDACMUAC=record,1                                                  # on the board
      aplay rec.wav                                                           # on the PC, the looping clip shall be heard

   Triggering the record command prints:

   .. code-block:: console

      [COMP-I] Record on
      [COMP-I] UAC record start

   Before the host has configured the device the command is refused with ``[COMP-W] Host not connected``.

#. Hotplug check: the example tears down and re-inits the whole composite stack on every detach, so unplug and re-plug the cable, following log shall be printed for each cycle:

   .. code-block:: console

      [COMP-I] DETACHED
      [USBD-A] DEINIT
      [COMP-I] Free heap: 0x<value>
      [USBD-A] INIT
      [COMP-I] ATTACHED

   The ``Free heap`` value shall stay stable across cycles, a value that keeps dropping indicates a memory leak.

AT Commands
***********

.. list-table::
   :header-rows: 1

   * - Command
     - Description
   * - ``AT+USBDACMUAC=record[,<0|1|on|off>]``
     - Switch the microphone (USB IN) replay, which loops a built-in 1 s clip of the spoken word "Realtek" (16 kHz, 2 ch, 16-bit) to the host. No parameter is ``record,1``. Switching on prints ``[COMP-I] Record on``, then ``[COMP-I] UAC record start`` as the stream starts; ``record,0`` prints ``[COMP-I] Record off`` and ``[COMP-I] UAC record stop``. Switching on while on, or off while off, changes nothing. A detach or a stop ends the stream and the switch reads off again. Needs ``CONFIG_USBD_UAC_RECORD=y``, on in the default ``prj.conf``.
   * - ``AT+USBDACMUAC=status``
     - Print the state, one ``key: value`` per line: ``host: configured|not configured``, ``mute: on|off|-`` and ``vol: <-100..0> dB|-inf dB|-`` as last set by the host (``-`` before the host set it), in whole dB. The device reports a -100 dB to 0 dB range in 1 dB steps and scales the data by 10^(dB/20), 0 dB plays the data as is. The host sends dB only: a host volume slider in percent maps its position to dB by a curve of its own, e.g. the audio tapered curve of Windows, so the Windows percent is not a dB value and differs from any percent of the device. Compare dB, e.g. with ``alsamixer`` on Linux, ``record: on|off|not support``.
   * - ``AT+USBDACMUAC=help`` or ``AT+USBDACMUAC=?``
     - Print the usage, also when the example is not running.

The command is registered whenever the example is built. Subcommands and parameters are case-insensitive.

Errors
******

.. list-table::
   :header-rows: 1

   * - Output
     - Cause
   * - usage, ``ERROR: -2``
     - No parameter
   * - ``[COMP-E] Not running``, ``ERROR: -7``
     - The example is not running
   * - ``[COMP-E] Invalid cmd: <cmd>, try AT+USBDACMUAC=help``, ``ERROR: -2``
     - Unknown subcommand
   * - ``[COMP-W] Host not connected``, ``ERROR: -7``
     - A subcommand other than ``status`` before the host configured the device
   * - ``[COMP-E] Usage: AT+USBDACMUAC=<syntax>``, ``ERROR: -2``
     - Bad parameters of a subcommand
   * - ``[COMP-E] Not support``, ``ERROR: -2``
     - ``record`` without the record option
   * - ``[COMP-E] Record fail <err>``, ``ERROR: -7``
     - The record thread could not be woken

Notes
*****

Windows caches the descriptors of a device per VID/PID. After a firmware update that changes the UAC descriptors (e.g. channel count, microphone enabled or not), uninstall the device in Device Manager (with its driver) and replug it, otherwise the host may keep using the old layout and the audio endpoints do not work.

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
