/**
 * @file vcp_desc.h
 * @brief Oil Diffuser USB VCP Descriptors
 *
 * Oil Diffuser USB VCP Descriptors
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#pragma once

#include <stdint.h>

#define PACKED __attribute__((packed))

// This line was breaking VS Code, so I had it ignore it.
#ifdef __GNUC__
#define PACKED __attribute__((packed))
#else
#define PACKED
#endif

// Set to 1 for a device that is getting power from
// something other than USB
#define VCP_SELF_POWERED 0
#define VCP_ENDPOINT_COUNT 4

typedef struct PACKED {
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint16_t bcdUSB;
    uint8_t bDeviceClass;
    uint8_t bDeviceSubClass;
    uint8_t bDeviceProtocol;
    uint8_t bMaxPacketSize0;
    uint16_t idVendor;
    uint16_t idProduct;
    uint16_t bcdDevice;
    uint8_t iManufacturer;
    uint8_t iProduct;
    uint8_t iSerialNumber;
    uint8_t bNumConfigurations;
} usb_device_descriptor_t;

typedef struct PACKED {
    uint8_t  bLength;
    uint8_t  bDescriptorType;
    uint16_t wTotalLength;
    uint8_t  bNumInterfaces;
    uint8_t  bConfigurationValue;
    uint8_t  iConfiguration;
    uint8_t  bmAttributes;
    uint8_t  bMaxPower;
} usb_configuration_descriptor_t;

typedef struct PACKED {
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bInterfaceNumber;
    uint8_t bAlternateSetting;
    uint8_t bNumEndpoints;
    uint8_t bInterfaceClass;
    uint8_t bInterfaceSubClass;
    uint8_t bInterfaceProtocol;
    uint8_t iInterface;
} usb_interface_descriptor_t;

#define USB_DESC_DEVICE        0x01
#define USB_DESC_CONFIGURATION 0x02
#define USB_DESC_STRING        0x03
#define USB_DESC_INTERFACE     0x04
#define USB_DESC_ENDPOINT      0x05
#define USB_DESC_CS_INTERFACE  0x24

typedef struct PACKED {
    uint8_t bFunctionLength;
    uint8_t bDescriptorType;    // CS_INTERFACE
    uint8_t bDescriptorSubtype; // Header
    uint16_t bcdCDC;
} cdc_header_descriptor_t;

#define CDC_HEADER_SUBTYPE 0x00

typedef struct PACKED {
    uint8_t bFunctionLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubtype;
    uint8_t bmCapabilities;
    uint8_t bDataInterface;
} cdc_call_management_descriptor_t;

#define CDC_CALL_MANAGEMENT_SUBTYPE 0x01

typedef struct PACKED {
    uint8_t bFunctionLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubtype;
    uint8_t bmCapabilities;
} cdc_acm_descriptor_t;

#define CDC_ACM_SUBTYPE 0x02

typedef struct PACKED {
    uint8_t bFunctionLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubtype;
    uint8_t bMasterInterface;
    uint8_t bSlaveInterface0;
} cdc_union_descriptor_t;

#define CDC_UNION_SUBTYPE 0x06

typedef struct PACKED {
    uint8_t  bLength;
    uint8_t  bDescriptorType;
    uint8_t  bEndpointAddress;
    uint8_t  bmAttributes;
    uint16_t wMaxPacketSize;
    uint8_t  bInterval;
} usb_endpoint_descriptor_t;

typedef struct PACKED {
    usb_configuration_descriptor_t config;

    // CDC Control Interface
    usb_interface_descriptor_t     cdc_control_if;
    cdc_header_descriptor_t        cdc_header;
    cdc_call_management_descriptor_t cdc_call_mgmt;
    cdc_acm_descriptor_t           cdc_acm;
    cdc_union_descriptor_t         cdc_union;
    usb_endpoint_descriptor_t      cdc_interrupt_ep;

    // CDC Data Interface
    usb_interface_descriptor_t     cdc_data_if;
    usb_endpoint_descriptor_t      cdc_out_ep;
    usb_endpoint_descriptor_t      cdc_in_ep;
} vcd_config_descriptor_t;

extern const usb_device_descriptor_t vcp_device_descriptor;
extern const vcd_config_descriptor_t vcp_config_descriptor;
extern const uint16_t* vcp_string_descriptors[4];