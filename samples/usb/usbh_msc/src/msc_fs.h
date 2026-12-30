/*
 * Copyright (c) 2026 Realtek Semiconductor Corp.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * PLATFORM FILE: nuwa only, not synced from the Ameba SDK. See
 * zsdk/samples/usb/PLATFORM_FILES.rst.
 */

#ifndef MSC_FS_H
#define MSC_FS_H

/*
 * The FatFs calls of the SDK usbh_msc example on the Zephyr file system API. The U-disk is the
 * Zephyr disk CONFIG_USBH_MSC_DISK_NAME of the class glue, mounted as a FAT volume at
 * MSC_FS_MOUNT_POINT. The FRESULT values keep the FatFs numbering the example logs and tests:
 * FR_DISK_ERR is what it takes as "device went away", FR_NO_FILESYSTEM as "no FAT volume".
 */

/* Includes ------------------------------------------------------------------*/

#include <errno.h>
#include <stdio.h>
#include <zephyr/fs/fs.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Exported defines ----------------------------------------------------------*/

#define MSC_FS_MOUNT_POINT "/" CONFIG_USBH_MSC_DISK_NAME ":"

#define FA_READ        0x01U
#define FA_WRITE       0x02U
#define FA_OPEN_ALWAYS 0x10U

/* Exported types ------------------------------------------------------------*/

typedef enum {
	FR_OK = 0,
	FR_DISK_ERR = 1,
	FR_INT_ERR = 2,
	FR_NOT_READY = 3,
	FR_NO_FILE = 4,
	FR_INVALID_NAME = 6,
	FR_DENIED = 7,
	FR_WRITE_PROTECTED = 10,
	FR_INVALID_DRIVE = 11,
	FR_NO_FILESYSTEM = 13,
	FR_NOT_ENOUGH_CORE = 17,
	FR_INVALID_PARAMETER = 19,
} FRESULT;

typedef unsigned int UINT;
typedef unsigned char BYTE;
typedef char TCHAR;
typedef off_t FSIZE_t;

/* Unused: the mount is kept by msc_fs.c */
typedef struct {
	int unused;
} FATFS;

typedef struct fs_file_t FIL;

/* Exported macros -----------------------------------------------------------*/

/* Exported variables --------------------------------------------------------*/

/* Exported functions --------------------------------------------------------*/

/* fs_* errno to the FatFs result the example checks */
static inline FRESULT msc_fs_result(int err)
{
	switch (err) {
	case 0:
		return FR_OK;
	case -ENOENT:
		return FR_NO_FILE;
	case -EACCES:
		return FR_DENIED;
	case -EROFS:
		return FR_WRITE_PROTECTED;
	case -ENOMEM:
		return FR_NOT_ENOUGH_CORE;
	case -EINVAL:
		return FR_INVALID_PARAMETER;
	case -ENODEV:
		/* fat_fs.c folds FR_NO_FILESYSTEM, FR_INVALID_DRIVE and FR_NOT_ENABLED into -ENODEV
		 */
		return FR_NO_FILESYSTEM;
	default:
		/* -EIO, -ETIMEDOUT: the device failed or went away */
		return FR_DISK_ERR;
	}
}

/**
 * @brief  The mount of the U-disk at MSC_FS_MOUNT_POINT, a FAT volume, never formatted
 * @note   In msc_fs.c, the one file of the example that includes the FatFs ff.h
 */
struct fs_mount_t *msc_fs_mount_get(void);

/* Mount the U-disk; fs and opt are not used, the volume is mounted at once */
static inline FRESULT f_mount(FATFS *fs, const TCHAR *path, BYTE opt)
{
	(void)fs;
	(void)path;
	(void)opt;

	return msc_fs_result(fs_mount(msc_fs_mount_get()));
}

/* Unmount the U-disk; also called after a failed mount, which left nothing mounted */
static inline FRESULT f_unmount(const TCHAR *path)
{
	struct fs_mount_t *mnt = msc_fs_mount_get();

	(void)path;
	/* A failed fs_mount() leaves the mount off the list */
	if (!sys_dnode_is_linked(&mnt->node)) {
		return FR_OK;
	}

	return msc_fs_result(fs_unmount(mnt));
}

static inline FRESULT f_open(FIL *fp, const TCHAR *path, BYTE mode)
{
	fs_mode_t flags = 0;

	if ((mode & FA_READ) != 0U) {
		flags |= FS_O_READ;
	}
	if ((mode & FA_WRITE) != 0U) {
		flags |= FS_O_WRITE;
	}
	if ((mode & FA_OPEN_ALWAYS) != 0U) {
		flags |= FS_O_CREATE;
	}
	fs_file_t_init(fp);

	return msc_fs_result(fs_open(fp, path, flags));
}

static inline FRESULT f_close(FIL *fp)
{
	return msc_fs_result(fs_close(fp));
}

static inline FRESULT f_lseek(FIL *fp, FSIZE_t ofs)
{
	return msc_fs_result(fs_seek(fp, ofs, FS_SEEK_SET));
}

static inline FRESULT f_write(FIL *fp, const void *buf, UINT btw, UINT *bw)
{
	ssize_t ret = fs_write(fp, buf, btw);

	if (ret < 0) {
		*bw = 0U;
		return msc_fs_result((int)ret);
	}
	*bw = (UINT)ret;

	return FR_OK;
}

static inline FRESULT f_read(FIL *fp, void *buf, UINT btr, UINT *br)
{
	ssize_t ret = fs_read(fp, buf, btr);

	if (ret < 0) {
		*br = 0U;
		return msc_fs_result((int)ret);
	}
	*br = (UINT)ret;

	return FR_OK;
}

#ifdef __cplusplus
}
#endif

#endif /* MSC_FS_H */
