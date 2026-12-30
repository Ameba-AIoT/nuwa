# Copyright (c) 2026 Realtek Semiconductor Corp.
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(usbd_composite_cdc_acm_uac)

# src/example_*.[ch]: synced verbatim from the Ameba SDK example/usb/usbd_composite_cdc_acm_uac
file(GLOB app_sources src/*.c)
target_sources(app PRIVATE ${app_sources})

# Playback to the codec DAC where the board overlay enables it (RTL8730E), see usb_audio_adapter.h of the
# USB stack (common/app). Elsewhere the example only counts the data the host plays.
