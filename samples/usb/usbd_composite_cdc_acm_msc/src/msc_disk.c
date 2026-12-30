/*
 * Copyright (c) 2026 Realtek Semiconductor Corp.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * PLATFORM FILE: nuwa only, not synced from the Ameba SDK. See
 * zsdk/samples/usb/PLATFORM_FILES.rst.
 */

/* Zephyr disk as the media of the Ameba USB MSC class (CONFIG_USBD_MSC_USER_DISK): the disk of the
 * msc-disk alias in the devicetree, an SD card (zephyr,sdmmc-disk) or a RAM disk (zephyr,ram-disk)
 */

/* Includes ------------------------------------------------------------------*/

#include <zephyr/devicetree.h>
#include <zephyr/fs/fs.h>
#include <zephyr/storage/disk_access.h>

#include "usb_os.h"
#include "msc_disk.h"

/* Private defines -----------------------------------------------------------*/

#define MSC_DISK_NODE DT_ALIAS(msc_disk)
#define MSC_DISK_NAME DT_PROP(MSC_DISK_NODE, disk_name)

BUILD_ASSERT(DT_NODE_EXISTS(MSC_DISK_NODE), "Set the msc-disk alias to the disk of the MSC media");

/* A RAM disk loses its content with power, so it is formatted at every attach */
#define MSC_DISK_IS_RAM DT_NODE_HAS_COMPAT(MSC_DISK_NODE, zephyr_ram_disk)

#if MSC_DISK_IS_RAM
BUILD_ASSERT(DT_PROP(MSC_DISK_NODE, sector_size) == USBD_MSC_BLK_SIZE,
	     "The MSC class reports USBD_MSC_BLK_SIZE byte blocks");
#endif

/* Private types -------------------------------------------------------------*/

/* Private macros ------------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/

static int msc_disk_getcapacity(u32 *sectors);
static int msc_disk_read(u32 sector, u8 *buffer, u32 count);
static int msc_disk_write(u32 sector, const u8 *buffer, u32 count);

/* Private variables ---------------------------------------------------------*/

static const char *const TAG = "MSCDISK";

/* Whether DISK_IOCTL_CTRL_INIT is in effect, to balance it with one DISK_IOCTL_CTRL_DEINIT */
static bool msc_disk_is_up;

/* Exported variables --------------------------------------------------------*/

const usbd_msc_disk_ops_t msc_media_ops = {
	.disk_getcapacity = msc_disk_getcapacity,
	.disk_read = msc_disk_read,
	.disk_write = msc_disk_write,
};

/* Private functions ---------------------------------------------------------*/

static int msc_disk_getcapacity(u32 *sectors)
{
	uint32_t count = 0U;
	int ret;

	ret = disk_access_ioctl(MSC_DISK_NAME, DISK_IOCTL_GET_SECTOR_COUNT, &count);
	if (ret != 0) {
		return ret;
	}
	*sectors = count;

	return 0;
}

static int msc_disk_read(u32 sector, u8 *buffer, u32 count)
{
	return disk_access_read(MSC_DISK_NAME, buffer, sector, count);
}

static int msc_disk_write(u32 sector, const u8 *buffer, u32 count)
{
	return disk_access_write(MSC_DISK_NAME, buffer, sector, count);
}

/* Exported functions --------------------------------------------------------*/

int msc_media_up(void)
{
	uint32_t sector_size = 0U;
	int ret;

	if (!msc_disk_is_up) {
		ret = disk_access_ioctl(MSC_DISK_NAME, DISK_IOCTL_CTRL_INIT, NULL);
		if (ret != 0) {
			RTK_LOGS(TAG, RTK_LOG_ERROR, "Disk %s init fail: %d\n", MSC_DISK_NAME, ret);
			return -RTK_ERR_IO;
		}
		msc_disk_is_up = true;
	}

	/* The class moves 512-byte blocks, as every SD card uses */
	ret = disk_access_ioctl(MSC_DISK_NAME, DISK_IOCTL_GET_SECTOR_SIZE, &sector_size);
	if ((ret != 0) || (sector_size != USBD_MSC_BLK_SIZE)) {
		RTK_LOGS(TAG, RTK_LOG_ERROR, "Disk %s sector size %u not supported: %d\n",
			 MSC_DISK_NAME, sector_size, ret);
		msc_media_down();
		return -RTK_ERR_IO;
	}

#if MSC_DISK_IS_RAM
	/* A fresh FAT volume on every attach, as the SDK RAM disk media does */
	ret = fs_mkfs(FS_FATFS, (uintptr_t)MSC_DISK_NAME, NULL, 0);
	if (ret != 0) {
		RTK_LOGS(TAG, RTK_LOG_ERROR, "Disk %s mkfs fail: %d\n", MSC_DISK_NAME, ret);
		msc_media_down();
		return -RTK_ERR_IO;
	}
#endif

	RTK_LOGS(TAG, RTK_LOG_INFO, "Disk %s up\n", MSC_DISK_NAME);

	return RTK_SUCCESS;
}

void msc_media_down(void)
{
	int ret;

	if (!msc_disk_is_up) {
		return;
	}

	ret = disk_access_ioctl(MSC_DISK_NAME, DISK_IOCTL_CTRL_DEINIT, NULL);
	if (ret != 0) {
		RTK_LOGS(TAG, RTK_LOG_WARN, "Disk %s deinit fail: %d\n", MSC_DISK_NAME, ret);
	}
	msc_disk_is_up = false;
}
