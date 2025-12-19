/**
 * @file vcp_desc.c
 * @brief Oil Diffuser USB VCP Descriptors
 *
 * Oil Diffuser USB VCP Descriptors
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#include "vcp_desc.h"

const usb_device_descriptor_t vcp_device_descriptor = {
    .bLength            = 18,
    .bDescriptorType    = 0x01,        // DEVICE
    .bcdUSB             = 0x0200,      // USB 2.0
    .bDeviceClass       = 0x02,        // CDC
    .bDeviceSubClass    = 0x00,
    .bDeviceProtocol    = 0x00,
    .bMaxPacketSize0    = 64,           // EP0 max packet
    .idVendor           = 0x1209,       // pid.codes
    .idProduct          = 0x0001,       // Generic Product ID
    .bcdDevice          = 0x0100,
    .iManufacturer      = 1,
    .iProduct           = 2,
    .iSerialNumber      = 3,
    .bNumConfigurations = 1
};

const vcd_config_descriptor_t vcp_config_descriptor = {
    // Configuration
    {
        .bLength = 9,
        .bDescriptorType = USB_DESC_CONFIGURATION,
        .wTotalLength = sizeof(vcd_config_descriptor_t),
        .bNumInterfaces = 2,
        .bConfigurationValue = 1,
        .iConfiguration = 0,
        .bmAttributes = 0x80,      // Bus powered
        .bMaxPower = 50            // 100 mA
    },

    // Interface 0: CDC Control
    {
        .bLength = 9,
        .bDescriptorType = USB_DESC_INTERFACE,
        .bInterfaceNumber = 0,
        .bAlternateSetting = 0,
        .bNumEndpoints = 1,
        .bInterfaceClass = 0x02,   // CDC
        .bInterfaceSubClass = 0x02,// ACM
        .bInterfaceProtocol = 0x01,// AT commands
        .iInterface = 0
    },

    { 5, USB_DESC_CS_INTERFACE, CDC_HEADER_SUBTYPE, 0x0110 },
    { 5, USB_DESC_CS_INTERFACE, CDC_CALL_MANAGEMENT_SUBTYPE, 0x00, 1 },
    { 4, USB_DESC_CS_INTERFACE, CDC_ACM_SUBTYPE, 0x02 },
    { 5, USB_DESC_CS_INTERFACE, CDC_UNION_SUBTYPE, 0, 1 },

    // Interrupt IN endpoint (notifications)
    {
        .bLength = 7,
        .bDescriptorType = USB_DESC_ENDPOINT,
        .bEndpointAddress = 0x81,   // EP1 IN
        .bmAttributes = 0x03,       // Interrupt
        .wMaxPacketSize = 8,
        .bInterval = 10
    },

    // Interface 1: CDC Data
    {
        .bLength = 9,
        .bDescriptorType = USB_DESC_INTERFACE,
        .bInterfaceNumber = 1,
        .bAlternateSetting = 0,
        .bNumEndpoints = 2,
        .bInterfaceClass = 0x0A,    // CDC Data
        .bInterfaceSubClass = 0,
        .bInterfaceProtocol = 0,
        .iInterface = 0
    },

    // Bulk OUT
    {
        .bLength = 7,
        .bDescriptorType = USB_DESC_ENDPOINT,
        .bEndpointAddress = 0x02,   // EP2 OUT
        .bmAttributes = 0x02,       // Bulk
        .wMaxPacketSize = 64,
        .bInterval = 0
    },

    // Bulk IN
    {
        .bLength = 7,
        .bDescriptorType = USB_DESC_ENDPOINT,
        .bEndpointAddress = 0x83,   // EP2 IN
        .bmAttributes = 0x02,       // Bulk
        .wMaxPacketSize = 64,
        .bInterval = 0
    }
};

const uint16_t vcp_string_language_id[] = {
    (0x0304),  // bLength=4, type=STRING
    0x0409     // English (US)
};

const uint16_t vcp_string_manufacture[] = {
    (0x0320),  // bLength=32, type=STRING
    'R', 'a', 'i', 'n', 'b', 'a', 'i', 'n', ' ', 'D', 'r', 'a', 'g', 'o', 'n'
};

const uint16_t vcp_string_product[] = {
    (0x031C),  // bLength=28, type=STRING
    'D', 'i', 'f', 'f', 'u', 's', 'e', 'r', ' ', 'V', 'C', 'O', 'M'
};

const uint16_t vcp_string_serial[] = {
    (0x030A),  // bLength=10, type=STRING
    '0', '0', '0', '1'
};

const uint16_t* vcp_string_descriptors[4] = {
    vcp_string_language_id, vcp_string_manufacture, vcp_string_product, vcp_string_serial
};