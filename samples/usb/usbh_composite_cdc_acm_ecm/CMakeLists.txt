# Copyright (c) 2026 Realtek Semiconductor Corp.
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(usbh_composite_cdc_acm_ecm)

# src/example_*.[ch]: the Ameba SDK example/usb/usbh_composite_cdc_acm_ecm on the Zephyr network stack, see usb_eth_itf.h
file(GLOB app_sources src/*.c)
target_sources(app PRIVATE ${app_sources})

# The example parses the dongle replies with strsep(), a BSD function picolibc declares on _DEFAULT_SOURCE only
target_compile_definitions(app PRIVATE _DEFAULT_SOURCE)
