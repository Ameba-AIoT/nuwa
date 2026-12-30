.. zephyr:code-sample:: ameba-usbd-msc
   :name: Ameba USB MSC device

   Expose the SD card, or a RAM disk, as a USB mass storage device.

Overview
********

In this application, Ameba is designed as a USB MSC (mass storage class) device.

The storage media is the Zephyr disk of the ``msc-disk`` devicetree alias:

* RTL8730E (``rtl8730e_evb``) and RTL8721F (``rtl8721f_evb``): the SD card of
  the EVB SD socket (``zephyr,sdmmc-disk`` on ``sdhc0``, see ``boards/<board>.overlay``), exposed to
  the USB host as is: its content is kept, the example does not format it.
* RTL8721Dx (``rtl872xda_evb``), which has no SD host: a 96 KiB Zephyr RAM disk (``zephyr,ram-disk``
  in ``app.overlay``), formatted as FAT every time the USB stack is brought up, so the USB host sees
  a ready volume.

The example is the nuwa copy of the Ameba SDK ``usbd_msc`` example: the start/stop entries, the
hotplug handling and the endpoint/FIFO setup are the SDK ones, only the media is replaced. The SDK
media options (on-chip flash, second flash) and the SD card hotplug are not supported. The MSC class
reads and writes the disk through ``usbd_msc_config_t::disk_ops`` (``CONFIG_USBD_MSC_USER_DISK``),
see ``src/msc_disk.c``.

Requirements
************

Supported boards:

* ``rtl8721f_evb``
* ``rtl8730e_evb``
* ``rtl872xda_evb``

Hardware:

* RTL8730E and RTL8721F: an SD card (SDSC, SDHC or SDXC) in the SD socket of the EVB, inserted before
  the board is reset. It is shown to the host as it is, so format it on the PC if needed; the card
  detect pin is PC0 on ``rtl8730e_evb`` and PB19 on ``rtl8721f_evb``.
* RTL8721Dx: none.

Building and Running
********************

Build the application with the nuwa meta tool, e.g. for ``rtl8721f_evb``:

.. code-block:: console

   ./nuwa.py build -b rtl8721f_evb -a zsdk/samples/usb/usbd_msc

Replace the board with any of the supported boards listed in Requirements.

On RTL8721Dx the disk size is set by ``sector-count`` of the ``ramdisk0`` node in ``app.overlay``
(512-byte sectors, 192 by default). FAT needs at least 64 KiB, and the disk is a static buffer, so a
larger disk costs the same amount of RAM.

To use a RAM disk on RTL8730E or RTL8721F too, e.g. without an SD card, copy the ``ramdisk0`` node
of ``app.overlay`` into ``boards/<board>.overlay`` and point the ``msc-disk`` alias at it.

Sample Output
*************

#. Reset the board, following log shall be printed on the LOGUART console. The test PASSes only if the
   lines below show up and no error level log (``-E``) is reported:

   .. code-block:: console

      [MSC-I] USBD MSC demo start
      [MSCDISK-I] Disk SD up
      [USBD-A] INIT
      [MSC-I] Init
      [MSC-I] ATTACHED

   Notes:

   * ``[MSCDISK-I] Disk <name> up`` is printed once the disk is ready: ``Disk SD up`` on RTL8730E and
     RTL8721F once the SD card is initialized, ``Disk RAM up`` on RTL8721Dx once the RAM disk is
     formatted. Without an SD card ``[MSCDISK-E] Disk SD init fail: <err>`` is printed instead.
   * ``[USBD-A] INIT`` comes from the USB device core and ``[MSC-I] Init`` comes from the MSC class
     driver, not from the example.
   * ``[MSC-I] ATTACHED`` is printed once the USB host has enumerated the device, so it only shows up
     after the cable is connected.
   * On RTL8721F (``rtl8721f_evb``) an extra USB PHY calibration line is printed by the USB HAL right
     after ``[USBD-A] INIT``: ``[USB-I] UPHY para from autoload``, ``[USB-I] UPHY para from OTP`` or
     ``[USB-I] UPHY OTP flag 0x<flag>, use default``.
   * Failure lines: ``[MSC-E] Create USBD MSC thread fail``,
     ``[MSCDISK-E] Disk <name> init fail: <err>`` or ``[MSCDISK-E] Disk RAM mkfs fail: <err>`` followed by
     ``[MSC-E] Init disk fail``, ``[MSC-E] Init USBD fail``, ``[MSC-E] Init MSC class fail`` and
     ``[MSC-E] Create hotplug thread fail``, each followed by ``[MSC-E] USBD MSC demo aborted`` and
     ``[MSC-E] Start fail``. A failed re-init after a detach prints ``[MSC-E] Init disk fail <err>``
     and/or ``[MSC-E] Hotplug thread fail``.

#. Connect the USB port of Ameba board to USB host (PC or another Ameba board as USB MSC host) with
   USB cable.

#. USB host will recognize Ameba board as MSC device with the volume of the SD card (the 96 KiB
   FAT volume of the RAM disk on RTL8721Dx). The storage read/write
   data path prints no log.

   * Linux PC:

     .. code-block:: console

        lsusb                       # 0bda:<pid> Realtek MSC Device
        lsblk                       # find the new disk, e.g. /dev/sdb
        sudo mount /dev/sdb /mnt
        dd if=/dev/urandom of=test.bin bs=1k count=32
        sudo cp test.bin /mnt/ && sync
        md5sum test.bin /mnt/test.bin
        sudo umount /mnt
        sudo eject /dev/sdb

     The two ``md5sum`` values shall be identical. ``<pid>`` is ``8730`` on RTL8730E
     (``rtl8730e_evb``), ``8722`` on RTL8721Dx (``rtl872xda_evb``) and ``f851`` on RTL8721F
     (``rtl8721f_evb``).

   * Windows PC: the U-disk shows up in Explorer. Copy a file to it, copy it back and compare with
     ``fc /b <src> <copy>``, then use ``Safely Remove Hardware`` before unplugging.

#. Hotplug check: the example tears down and re-inits the USB stack on every detach, so unplug and
   re-plug the cable, following log shall be printed for each cycle:

   .. code-block:: console

      [MSC-I] DETACHED
      [MSC-I] Deinit
      [USBD-A] DEINIT
      [MSC-I] Free heap: 0x<value>
      [MSCDISK-I] Disk SD up
      [USBD-A] INIT
      [MSC-I] Init
      [MSC-I] ATTACHED

   The ``Free heap`` value shall stay stable across cycles, a value that keeps dropping indicates a
   memory leak. The RAM disk of RTL8721Dx is formatted again on every re-attach, so it starts empty:
   files written before the detach are gone. The SD card keeps its files.

Notes
*****

This example provides no AT command; it runs automatically after boot.
