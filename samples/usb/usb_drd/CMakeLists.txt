# Copyright (c) 2026 Realtek Semiconductor Corp.
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(usb_drd)

# src/example_usb_drd.[ch] and src/usb_app_table.c: synced verbatim from the Ameba SDK
# example/usb/usb_drd; the USB app manager is common/app/usb_app_mgr.c of the USB stack
# (CONFIG_USB_APP_MGR)
file(GLOB app_sources src/*.c)
target_sources(app PRIVATE ${app_sources})

# Every source of this app, its own and the apps', sees the aggregate build
target_compile_definitions(app PRIVATE USB_APP_AGGREGATE)

# Every switchable app whose class is enabled in prj.conf is built in from its own example
# directory, as the CMakeLists.txt of the SDK usb_drd does; its main.c is left out, this example
# owns the entry. Pairs: <app> <condition>
set(USB_DRD_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)

# A composite app needs every class it combines, gated through a derived variable, as on the SDK
if(CONFIG_USBD_COMPOSITE AND CONFIG_USBD_CDC_ACM AND CONFIG_USBD_MSC)
  set(USB_DRD_COMP_ACM_MSC ON)
endif()
if(CONFIG_USBD_COMPOSITE AND CONFIG_USBD_CDC_ACM AND CONFIG_USBD_UAC)
  set(USB_DRD_COMP_ACM_UAC ON)
endif()
if(CONFIG_USBD_COMPOSITE AND CONFIG_USBD_HID_HEADSET AND CONFIG_USBD_UAC)
  set(USB_DRD_COMP_HID_UAC ON)
endif()
if(CONFIG_USBH_HID AND CONFIG_USBH_UAC)
  set(USB_DRD_HOST_HID_UAC ON)
endif()
if(CONFIG_USBH_UVC AND CONFIG_USBH_UAC)
  set(USB_DRD_HOST_UVC_UAC ON)
endif()
# The 4G dongle option turns the ACM host class into a VID/PID matched dongle driver, which
# usbh_cdc_acm can not use; with it on, the ECM Ethernet host is the 4G composite instead of
# usbh_cdc_ecm, as usb_app_table.c derives it
if(CONFIG_USBH_CDC_ACM AND CONFIG_USBH_CDC_ACM_4G_DONGLE)
  set(USB_DRD_HOST_4G ON)
endif()
if(CONFIG_USBH_CDC_ACM AND NOT USB_DRD_HOST_4G)
  set(USB_DRD_HOST_ACM ON)
endif()
if(CONFIG_USBH_CDC_ECM AND CONFIG_USBH_ECM_ETHERNET AND NOT USB_DRD_HOST_4G)
  set(USB_DRD_HOST_ECM ON)
endif()
if(CONFIG_USBH_CDC_ECM AND CONFIG_USBH_ECM_ETHERNET AND USB_DRD_HOST_4G)
  set(USB_DRD_HOST_ACM_ECM ON)
endif()

set(USB_DRD_APPS
  usbd_cdc_acm CONFIG_USBD_CDC_ACM
  usbd_vendor  CONFIG_USBD_VENDOR
  usbd_dfu     CONFIG_USBD_DFU
  usbd_msc     CONFIG_USBD_MSC
  usbh_cdc_acm USB_DRD_HOST_ACM
  usbh_vendor  CONFIG_USBH_VENDOR
  usbh_dfu     CONFIG_USBH_DFU
  usbh_msc     CONFIG_USBH_MSC
  usbh_hid     CONFIG_USBH_HID
  usbd_cdc_ecm CONFIG_USBD_CDC_ECM
  usbd_cdc_ncm CONFIG_USBD_CDC_NCM
  usbh_cdc_ecm USB_DRD_HOST_ECM
  usbh_cdc_ncm CONFIG_USBH_CDC_NCM
  usbd_rndis   CONFIG_USBD_RNDIS
  usbh_rndis   CONFIG_USBH_RNDIS
  usbd_hid     CONFIG_USBD_HID
  usbd_composite_cdc_acm_msc USB_DRD_COMP_ACM_MSC
  usbd_uac     CONFIG_USBD_UAC
  usbh_uac     CONFIG_USBH_UAC
  usbh_uvc     CONFIG_USBH_UVC
  usbd_composite_cdc_acm_uac USB_DRD_COMP_ACM_UAC
  usbd_composite_hid_uac     USB_DRD_COMP_HID_UAC
  usbh_composite_hid_uac     USB_DRD_HOST_HID_UAC
  usbh_composite_uvc_uac     USB_DRD_HOST_UVC_UAC
  usbh_composite_cdc_acm_ecm USB_DRD_HOST_ACM_ECM
)

list(LENGTH USB_DRD_APPS usb_drd_app_len)
math(EXPR usb_drd_app_last "${usb_drd_app_len} - 1")
foreach(i RANGE 0 ${usb_drd_app_last} 2)
  math(EXPR j "${i} + 1")
  list(GET USB_DRD_APPS ${i} usb_drd_app)
  list(GET USB_DRD_APPS ${j} usb_drd_cfg)
  if(${usb_drd_cfg})
    target_sources(app PRIVATE ${USB_DRD_DIR}/${usb_drd_app}/src/example_${usb_drd_app}.c)
    target_include_directories(app PRIVATE ${USB_DRD_DIR}/${usb_drd_app}/src)
  endif()
endforeach()

# Platform sources of the MSC apps, see ../PLATFORM_FILES.rst. usbd_msc and
# usbd_composite_cdc_acm_msc hold the same msc_disk.c: built once
if(CONFIG_USBD_MSC)
  target_sources(app PRIVATE ${USB_DRD_DIR}/usbd_msc/src/msc_disk.c)
  target_include_directories(app PRIVATE ${USB_DRD_DIR}/usbd_msc/src)
endif()
if(CONFIG_USBH_MSC)
  target_sources(app PRIVATE ${USB_DRD_DIR}/usbh_msc/src/msc_fs.c)
endif()

# The 4G composite parses the dongle replies with strsep(), declared by picolibc on _DEFAULT_SOURCE only
if(USB_DRD_HOST_ACM_ECM)
  target_compile_definitions(app PRIVATE _DEFAULT_SOURCE)
endif()
