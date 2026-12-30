/*
 * Copyright (c) 2026 Realtek Semiconductor Corp.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * PLATFORM FILE: nuwa only, not synced from the Ameba SDK. See
 * zsdk/samples/usb/PLATFORM_FILES.rst.
 */

#ifndef MSC_DISK_H
#define MSC_DISK_H

/* Includes ------------------------------------------------------------------*/

#include "usbd_msc.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Exported defines ----------------------------------------------------------*/

/* Exported types ------------------------------------------------------------*/

/* Exported macros -----------------------------------------------------------*/

/* Exported variables --------------------------------------------------------*/

/** Media operations of the Zephyr disk chosen as msc-disk, for usbd_msc_config_t::disk_ops */
extern const usbd_msc_disk_ops_t msc_media_ops;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  Bring the disk up, so the host sees a ready volume
 * @note   Task context only. A RAM disk is volatile and is formatted as FAT by every call; an SD
 *         card keeps its content.
 * @retval RTK_SUCCESS, or -RTK_ERR_IO if the disk can not be initialized or formatted
 */
int msc_media_up(void);

/**
 * @brief  Take the disk down
 * @note   Task context only. Safe to call when not up.
 * @retval None
 */
void msc_media_down(void);

#ifdef __cplusplus
}
#endif

#endif /* MSC_DISK_H */
