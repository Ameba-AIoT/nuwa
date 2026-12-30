# Copyright (c) 2026 Realtek Semiconductor Corp.
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(usbd_cdc_ncm)

# src/example_*.[ch]: the Ameba SDK example/usb/usbd_cdc_ncm on the Zephyr network stack, see usb_eth_itf.h
file(GLOB app_sources src/*.c)
target_sources(app PRIVATE ${app_sources})
