Platform files of the USB examples
==================================

The USB examples under ``zsdk/samples/usb`` are synced from ``example/usb`` of the Ameba SDK. The
example sources are shared and kept byte for byte equal to their SDK counterparts, except the
platform files below: each has the path and name of an SDK file but holds the Zephyr adaptation of
nuwa, or exists on nuwa only. A platform source says so in its header (``PLATFORM FILE``).

Rules
-----

* ``<example>/src/example_*.c``, ``<example>/src/example_*.h`` and the data headers next to them
  are shared: copy them from ``example/usb/<example>/`` of the SDK unchanged, unless listed below.
* Skip the platform files when syncing. Check one by hand when the SDK changes the example it
  adapts.
* Keep platform code in these files: no ``#ifdef __ZEPHYR__`` in the shared ones. A shared source
  reaches a Zephyr service through the common interfaces of the USB stack, see
  ``common/usb/PLATFORM_FILES.rst`` of ``modules/hal/realtek/ameba``.
* "Byte for byte" is after the text cleanup of the nuwa pre-commit hook: no trailing whitespace,
  a newline at the end of each file.

Files of every example
----------------------

.. list-table::
   :header-rows: 1

   * - Path
     - nuwa
     - Ameba SDK
   * - ``<example>/src/main.c``
     - Zephyr ``main()``, calls the example entry
     - ``app_example.c``
   * - ``<example>/CMakeLists.txt``
     - Zephyr application build
     - Built by the SDK example framework
   * - ``<example>/prj.conf``, ``<example>/boards/*``
     - Zephyr Kconfig and devicetree overlays
     - ``prj.conf`` of the SDK menuconfig
   * - ``<example>/README.rst``
     - nuwa build, flash and test steps
     - ``README.md``

Example sources
---------------

.. list-table::
   :header-rows: 1

   * - Path
     - nuwa
     - Ameba SDK
   * - ``usbd_msc/src/example_usbd_msc.c``
     - Media is a Zephyr disk through ``msc_disk.h``
     - SD card, flash or RAM disk of the SDK VFS
   * - ``usbd_msc/src/msc_disk.c``, ``msc_disk.h``
     - nuwa only: Zephyr ``disk_access`` as the MSC media
     - None
   * - ``usbd_composite_cdc_acm_msc/src/example_usbd_composite_cdc_acm_msc.c``
     - As ``usbd_msc``
     - As ``usbd_msc``
   * - ``usbd_composite_cdc_acm_msc/src/msc_disk.c``, ``msc_disk.h``
     - nuwa only, as ``usbd_msc``
     - None
   * - ``usbh_msc/src/example_usbh_msc.c``
     - Zephyr file system through ``msc_fs.h``
     - FatFs of the SDK VFS
   * - ``usbh_msc/src/msc_fs.c``, ``msc_fs.h``
     - nuwa only: the FatFs calls of the example on the Zephyr file system
     - None
