.. zephyr:code-sample:: ameba-usbd-uac
   :name: Ameba USB Audio device

   Enumerate as a USB Audio Class speaker and microphone.

Overview
********

In this application, Ameba is designed as a UAC (USB Audio Class) device, UAC 1.0 by default (``prj.conf``) or UAC 2.0. USB host (e.g. Windows PC) can recognize Ameba as an audio device with speaker, then communicates with it via USB interface. With the record option (``CONFIG_USBD_UAC_RECORD``, on by default in ``prj.conf``) the device also exposes a microphone, which loops a built-in clip of the spoken word "Realtek" to the host on demand.

Both UAC versions run at High Speed on an HS-capable SoC and at Full Speed on an FS-only one. UAC 1.0 keeps one packet per ms at both speeds (bInterval 4 at High Speed, 1 at Full Speed), UAC 2.0 sends one packet per microframe at High Speed.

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

   ./nuwa.py build -b rtl8721f_evb -a zsdk/samples/usb/usbd_uac

Replace the board with any of the supported boards listed in Requirements.

Sample Output
*************

#. Reset the board, following log shall be printed on the LOGUART console. The test PASSes only if the lines below show up and no error level log (``-E``) is reported:

   .. code-block:: console

      [UAC-I] USBD UAC demo start
      [USBD-A] INIT
      [UAC-I] ATTACHED

   Notes:

   * ``[USBD-A] INIT`` comes from the USB device core, not from the example.
   * ``[UAC-I] ATTACHED`` is printed once the USB host has enumerated the device, so it only shows up after the cable is connected.
   * On RTL8721F (``rtl8721f_evb``) an extra USB PHY calibration line is printed by the USB HAL right after ``[USBD-A] INIT``: ``[USB-I] UPHY para from autoload``, ``[USB-I] UPHY para from OTP`` or ``[USB-I] UPHY OTP flag 0x<flag>, use default``.
   * Failure lines: ``[UAC-E] Create USBD UAC thread fail``, ``[UAC-E] USB init fail``, ``[UAC-E] UAC init fail`` or ``[UAC-E] Create ... fail``, followed by ``[UAC-E] USBD UAC demo aborted`` and ``[UAC-E] Start fail``.

#. Connect the USB port of Ameba board to USB UAC host (for example PC) with USB cable.

#. Once the host selects an audio format and starts the stream, the playback worker brings up the audio track and following log is printed:

   .. code-block:: console

      [UAC-I] Audio track demo begin
      [UAC-I] Audio ch:2,rate:48000,bits=16
      [UAC-I] Track buf size:<value>
      [UAC-I] UAC stop 0

   The reported channel count, sample rate and bit width shall match the format selected on the host side (UAC 1.0 declares 44.1 kHz and 48 kHz; UAC 2.0 declares 44.1 kHz up to the configured max rate). The board plays 2 channels: a stereo stream is played as is, and with ``USBD_UAC_DEMUX_CH_DEBUG`` set to 1 in ``example_usbd_uac.c`` (default) a stream of 4 or more channels is cut down to its front left and right channels; set it to 0 to hand every channel to the audio framework. On nuwa the RTL8730E (``rtl8730e_evb``) plays to the line out of the audio codec, the speaker connector of the EVB through the amplifier enabled by PB19, see ``boards/rtl8730e_evb.overlay``; 16-bit and 32-bit streams are played, a 24-bit stream is refused by the audio track. The host volume and mute scale the data on the board. The playback data path itself prints no log. Every time the host switches the format, ``[UAC-I] Audio track demo stop`` is printed and the four lines above are printed again for the new format. On RTL8721F (``rtl8721f_evb``) and RTL8721Dx (``rtl872xda_evb``), which have no audio codec driver on nuwa, no local playback stream is opened: ``[UAC-W] No local playback, count only`` is printed in place of ``Track buf size``, then a ``[UAC-I] Audio track get <len> <total>`` line every 10 s, ``<total>`` shall keep growing while the host plays.

#. After the USB Audio driver is successfully loaded, USB host end will recognize Ameba as an audio device. The device is named ``Realtek UAC1.0 Device`` on a UAC 1.0 build (default) and ``Realtek UAC2.0 Device`` on a UAC 2.0 build.

   * Windows:

     * Open ``Settings -> System -> Sound`` (or the Sound Control Panel), enable the ``Realtek UAC1.0 Device`` speaker if it is disabled, and set it as the default output device. If it does not show up, locate the device in the Device Manager and enable it manually.
     * In the Sound Control Panel, select the speaker -- configure the speakers -- choose a specific channel setup -- finalize the configuration, and then click Test.
     * With the record option, the microphone shows up under ``Input``: run ``AT+USBDUAC=record,1`` and check the input level meter, or record it with Audacity, refer to step 5.

   * Linux:

     .. code-block:: console

        aplay -l                                                  # find the card number of the device
        aplay -D plughw:<card>,0 -f S16_LE -r 48000 -c 2 test.wav

     With the record option, start the device clip with ``AT+USBDUAC=record,1``, then record and play back the result, the word "Realtek" is heard once per second (or open ``rec.wav`` in Audacity):

     .. code-block:: console

        arecord -l
        arecord -D hw:<card>,0 -f S16_LE -r 16000 -c 2 -d 5 rec.wav

   * With a speaker on the RTL8730E line out, sound will play.

#. Now user can play audio via the audio device.

   With the record option built, the following guide demonstrates how to capture and verify the recording data path using Windows 11 and Audacity as the test environment.

   .. code-block:: console

      - Configure Recording Software: Launch Audacity. Navigate to Audio Setup > Recording Device and select the target device: Microphone (Realtek UAC1.0 Device, or Realtek UAC2.0 Device on a UAC 2.0 build).
      - Initialize Data Stream: Click the Record button on the Audacity toolbar to prepare the Host to receive audio frames.
      - Execute Test Command: In the device's serial console (UART), execute "AT+USBDUAC=record,1" command to trigger data transmission, and "AT+USBDUAC=record,0" to stop it.
      - Verify Output: Audacity receives the spoken word "Realtek" repeated once per second. Stop, then play back the track: each repetition shall sound the same, a click, a gap or a pitch shift indicates lost or misplaced packets.

   Triggering the record command prints:

   .. code-block:: console

      [UAC-I] Record on
      [UAC-I] UAC record start

#. Hotplug check: the example tears down and re-inits the USB stack on every detach, so unplug and re-plug the cable, following log shall be printed for each cycle:

   .. code-block:: console

      [UAC-I] DETACHED
      [USBD-A] DEINIT
      [UAC-I] Free heap: 0x<value>
      [USBD-A] INIT
      [UAC-I] ATTACHED

   The ``Free heap`` value shall stay stable across cycles, a value that keeps dropping indicates a memory leak.

AT Commands
***********

.. list-table::
   :header-rows: 1

   * - Command
     - Description
   * - ``AT+USBDUAC=record[,<0|1|on|off>]``
     - Switch the microphone (USB IN) replay, which loops a built-in 1 s clip of the spoken word "Realtek" (16 kHz, 16-bit, 2 channels) to the host. No parameter is ``record,1``. Switching on prints ``[UAC-I] Record on``, then ``[UAC-I] UAC record start`` as the stream starts; ``record,0`` prints ``[UAC-I] Record off`` and ``[UAC-I] UAC record stop``. Switching on while on, or off while off, changes nothing. A detach or a stop ends the stream and the switch reads off again. Needs the record option (``CONFIG_USBD_UAC_RECORD=y``, default in ``prj.conf``).
   * - ``AT+USBDUAC=status``
     - Print the state, one ``key: value`` per line: ``host: configured|not configured``, ``mute: on|off|-`` and ``vol: <-100..0> dB|-inf dB|-`` as last set by the host (``-`` before the host set it), in whole dB. The device reports a -100 dB to 0 dB range in 1 dB steps and scales the data by 10^(dB/20), 0 dB plays the data as is. The host sends dB only: a host volume slider in percent maps its position to dB by a curve of its own, e.g. the audio tapered curve of Windows, so the Windows percent is not a dB value and differs from any percent of the device. Compare dB, e.g. with ``alsamixer`` on Linux, ``record: on|off|not support``.
   * - ``AT+USBDUAC=help`` or ``AT+USBDUAC=?``
     - Print the usage.

The command is registered whenever the example is built, with UAC 1.0 or UAC 2.0 and at High or Full Speed alike. Subcommands and parameters are case-insensitive.

Errors
******

.. list-table::
   :header-rows: 1

   * - Output
     - Cause
   * - usage, ``ERROR: -2``
     - No parameter
   * - ``[UAC-E] Not running``, ``ERROR: -7``
     - The example is not running
   * - ``[UAC-E] Invalid cmd: <cmd>, try AT+USBDUAC=help``, ``ERROR: -2``
     - Unknown subcommand
   * - ``[UAC-W] Host not connected``, ``ERROR: -7``
     - ``record`` before the host configured the device
   * - ``[UAC-E] Usage: AT+USBDUAC=<syntax>``, ``ERROR: -2``
     - Bad parameters of a subcommand
   * - ``[UAC-E] Not support``, ``ERROR: -2``
     - ``record`` without the record option
   * - ``[UAC-E] Record fail <err>``, ``ERROR: -7``
     - The record thread could not be woken

Notes
*****

Windows caches the descriptors of a device per VID/PID. After a firmware update that changes the UAC descriptors (e.g. channel count, microphone enabled or not), uninstall the device in Device Manager (with its driver) and replug it, otherwise the host may keep using the old layout and the audio endpoints do not work.
