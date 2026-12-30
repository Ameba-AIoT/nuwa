/*
 * Copyright (c) 2026 Realtek Semiconductor Corp.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * PLATFORM FILE: nuwa only, not synced from the Ameba SDK. See
 * zsdk/samples/usb/PLATFORM_FILES.rst.
 */

/* The FAT mount of the U-disk for msc_fs.h; kept apart since the FatFs ff.h and msc_fs.h both
 * name FATFS and the f_* calls
 */

/* Includes ------------------------------------------------------------------*/

#include <ff.h>
#include <zephyr/fs/fs.h>

/* Private defines -----------------------------------------------------------*/

#define MSC_FS_MOUNT_POINT "/" CONFIG_USBH_MSC_DISK_NAME ":"

/* Private variables ---------------------------------------------------------*/

static FATFS msc_fs_fat;

static struct fs_mount_t msc_fs_mnt = {
	.type = FS_FATFS,
	.mnt_point = MSC_FS_MOUNT_POINT,
	.fs_data = &msc_fs_fat,
	.storage_dev = (void *)CONFIG_USBH_MSC_DISK_NAME,
	/* A U-disk without a FAT volume is reported, never formatted */
	.flags = FS_MOUNT_FLAG_NO_FORMAT,
};

/* Exported functions --------------------------------------------------------*/

struct fs_mount_t *msc_fs_mount_get(void)
{
	return &msc_fs_mnt;
}
