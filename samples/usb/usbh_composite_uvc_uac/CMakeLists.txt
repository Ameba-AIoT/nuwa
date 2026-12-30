# Copyright (c) 2026 Realtek Semiconductor Corp.
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(usbh_composite_uvc_uac)

# src/example_*.[ch]: synced verbatim from the Ameba SDK example/usb/usbh_composite_uvc_uac
file(GLOB app_sources src/*.c)
target_sources(app PRIVATE ${app_sources})

if(CONFIG_USBH_UVC_FRAME_BUF_SIZE GREATER 0)
  target_compile_definitions(app PRIVATE
    USBH_UVC_FRAME_BUF_SIZE=${CONFIG_USBH_UVC_FRAME_BUF_SIZE}
  )
endif()
