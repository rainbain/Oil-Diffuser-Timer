/**
 * @file vcp.c
 * @brief Oil Diffuser USB VCP
 *
 * Implements a virtual com port on the USBD hardware.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

#include "vcp.h"

#include "mcu/usbd.h"
#include "mcu/exten.h"

#include "system.h"

#include "neopixel.h"
#include "vcp_desc.h"

#include <string.h>
#include <stdbool.h>

// Mappings of the USBD Embedded SRAM
#define VCP_BTABLE        0x0000
#define VCP_ENDPOINT_0_TX 0x0020
#define VCP_ENDPOINT_0_RX 0x0060
#define VCP_ENDPOINT_1_TX 0x00A0
#define VCP_ENDPOINT_2_RX 0x00B0
#define VCP_ENDPOINT_3_TX 0x00F0

#define IRQ_USB_ESOF   (1<<8)
#define IRQ_USB_SOF    (1<<9)
#define IRQ_USB_RESET  (1<<10)
#define IRQ_USB_SUSP   (1<<11)
#define IRQ_USB_WKUP   (1<<12)
#define IRQ_USB_ERR    (1<<13)
#define IRQ_USB_PMAOVR (1<<14)
#define IRQ_USB_CTR    (1<<15)

#define MAX_PACKET_SIZE 64

#define MIN(a, b) ((a) > (b) ? b : a)

typedef struct {
    uint8_t bmRequestType;
    uint8_t bRequest;

    union {
        uint16_t wValue;
        struct {
            uint8_t descriptor_index;
            uint8_t descriptor_type;
        };
    };

    uint16_t wIndex;
    uint16_t wLength;
} vcp_usb_packet_setup;

#define STATE_DEFAULT    0
#define STATE_ADDRESS    1
#define STATE_CONFIGURED 2

#define EXPECT_LINE_CODING 1

struct {
    // Current device state
    uint8_t state;

    // Any addresses about to be assigned, bit 7 being true means its pending
    uint8_t pending_address;

    // Current configuration state
    uint8_t active_configuration;

    // Bits 7-0 are endpoints 7-0 if stalled. Not really used outside of spec here
    uint8_t stalls;

    // Any outgoing control packets that take multiple fragments
    void* control_outgoing;
    uint32_t control_remaining;

    // Multiple fragment bulk packets
    void* bulk_outgoing;
    uint32_t bulk_remaining;

    // This implements the electrical settings
    // if it was actual UART or serial
    // You do need to store them, you dont have to use them.
    struct {
        uint32_t baud;
        uint8_t stop;
        uint8_t parity;
        uint8_t bits;
    } line_coding;

    // Any control fragments were expecting to follow
    uint8_t expect;
    uint8_t expect_length;
} vcp_state;

// Copys USB PMA memory to memory
// The SRAM containing shared USB, CPU data is 16 bit, but mapped
// as 32 bit words. 
static void pma_to_mem(void *dst, const void *pma_src, size_t len)
{
    uint8_t *d = (uint8_t *)dst;
    volatile const uint32_t *pma = (volatile const uint32_t *)pma_src;

    size_t i = 0;

    while (i + 1 < len) {
        uint16_t w = (uint16_t)(*pma++);
        d[i++] = (uint8_t)(w & 0xFF);
        d[i++] = (uint8_t)(w >> 8);
    }

    // Handle trailing odd byte
    if (i < len) {
        uint16_t w = (uint16_t)(*pma);
        d[i] = (uint8_t)(w & 0xFF);
    }
}

static void mem_to_pma(void *pma_dst, const void *src, size_t len)
{
    const uint8_t *s = (const uint8_t *)src;
    volatile uint32_t *pma = (volatile uint32_t *)pma_dst;

    size_t i = 0;

    while (i + 1 < len) {
        uint16_t w = s[i] | (s[i + 1] << 8);
        *pma++ = w;
        i += 2;
    }

    // Handle trailing odd byte
    if (i < len) {
        uint16_t w = s[i];
        *pma = w;
    }
}

#define EP_MASK_EA      (0b1111 << 0)
#define EP_MASK_STAT_TX (0b11   << 4)
#define EP_MASK_DTOG_TX (0b1    << 6)
#define EP_MASK_CTR_TX  (0b1    << 7)
#define EP_MASK_KIND    (0b1    << 8)
#define EP_MASK_TYPE    (0b11   << 9)
#define EP_MASK_SETUP   (0b1    << 11)
#define EP_MASK_STAT_RX (0b11   << 12)
#define EP_MASK_DTOG_RX (0b1    << 14)
#define EP_MASK_CTR_RX  (0b1    << 15)

#define EP_EA(x)      ((x)    << 0)
#define EP_STAT_TX(x) ((x)    << 4)
#define EP_DTOG_TX    (0b1    << 6)
#define EP_CTR_TX     (0b1    << 7)
#define EP_KIND       (0b1    << 8)
#define EP_TYPE(x)    ((x)    << 9)
#define EP_SETUP      (0b1    << 11)
#define EP_STAT_RX(x) ((x)    << 12)
#define EP_DTOG_RX    (0b1    << 14)
#define EP_CTR_RX     (0b1    << 15)

#define EP_STAT_DISABLED (0b00)
#define EP_STAT_STALL    (0b01)
#define EP_STAT_NAK      (0b10)
#define EP_STAT_ACK      (0b11)
#define EP_STAT_VALID    (0b11)

#define EP_TYPE_BULK      (0b00)
#define EP_TYPE_CONTROL   (0b01)
#define EP_TYPE_ISO       (0b10)
#define EP_TYPE_INTERRUPT (0b11)


// Write to an endpoint register.
// Many of the bits are not just read write
// So we need some logic to set them, and make sure
// We dont curropt other bits when setting.
static void ep_set(int endpoint, uint16_t value, uint16_t mask) {
    // Bits that you write 1 to toggle
    uint16_t toggle_bits = 0b0111000001110000;

    // Bits you write 0 to clear.
    uint16_t clear_bits = 0b1000000010000000;

    // Bits that are normal read write
    uint16_t rw_bits = 0b0000111100001111;

    uint16_t ep = USBD->EPR[endpoint];
    USBD->EPR[endpoint] = 
        ((ep ^ value) & (mask & toggle_bits)) | // Write 1 to toggle bits who do not match
        ((ep & ~(value)) & (mask & clear_bits)) | // Write 0 to any clear bits
        (((ep & ~mask) | value) & (rw_bits)); // Write normal read/write bits
}

// Sets the receive status of a endpoint
static void ep_set_stat_rx(int endpoint, int stat_rx) {
    ep_set(endpoint, EP_STAT_RX(stat_rx), EP_MASK_STAT_RX);
}

// Sets the transmit status of an endpoint
static void ep_set_stat_tx(int endpoint, int stat_tx) {
    ep_set(endpoint, EP_STAT_TX(stat_tx), EP_MASK_STAT_TX);
}

// Configures a shard SRAM
// Between the CPU and USBD
// To have the required endpoints.
static void vcp_configure_btable() {
    USBD->BTABLE = VCP_BTABLE; // Place it at the begining

    // Control Endpoint
    USBD_BTABLE[0].ADDR_TX = VCP_ENDPOINT_0_TX;
    USBD_BTABLE[0].COUNT_TX = 0;
    USBD_BTABLE[0].ADDR_RX = VCP_ENDPOINT_0_RX;
    USBD_BTABLE[0].COUNT_RX = (1 << 15) | (2 << 10); // Block size, 32, 2 blocks

    // Interrupt Endpoint
    USBD_BTABLE[1].ADDR_TX = VCP_ENDPOINT_1_TX;
    USBD_BTABLE[1].COUNT_TX = 0;
    USBD_BTABLE[1].ADDR_RX = 0;
    USBD_BTABLE[1].COUNT_RX = 0;

    // Data RX Endpoint
    USBD_BTABLE[2].ADDR_TX = 0;
    USBD_BTABLE[2].COUNT_TX = 0;
    USBD_BTABLE[2].ADDR_RX = VCP_ENDPOINT_2_RX;
    USBD_BTABLE[2].COUNT_RX = (1 << 15) | (2 << 10); // Block size, 32, 2 blocks

    // Data TX Endpoint
    USBD_BTABLE[3].ADDR_TX = VCP_ENDPOINT_3_TX;
    USBD_BTABLE[3].COUNT_TX = 0;
    USBD_BTABLE[3].ADDR_RX = 0;
    USBD_BTABLE[3].COUNT_RX = 0;
}

// Resets any outgoing data.
// Per USB Spec, this should also be called during any setup packet
// So any setup packet will clear said state.
static void vcp_usb_reset_outgoing() {
    vcp_state.control_remaining = 0;
    vcp_state.bulk_outgoing = 0;
    vcp_state.expect = 0;
}

static void vcp_usb_reset() {
    // Clear state
    vcp_state.state = STATE_DEFAULT;
    vcp_state.pending_address = 0;
    vcp_state.active_configuration = 0;
    vcp_state.stalls = 0;
    memset(&vcp_state.line_coding, 0, sizeof(vcp_state.line_coding));

    vcp_configure_btable();

    vcp_usb_reset_outgoing();

    // Configure endpoint 0 as control
    ep_set(0,
        EP_EA(0b0000) | // Endpoint ID = 0
        EP_STAT_RX(EP_STAT_ACK) | // Ready for data
        EP_STAT_TX(EP_STAT_NAK) | // Not sending anything yet
        EP_TYPE(EP_TYPE_CONTROL), // Control Endpoint

        EP_MASK_EA | EP_MASK_STAT_TX | EP_MASK_KIND |
        EP_MASK_TYPE | EP_MASK_STAT_RX
    );

    // Configure endpoint 1 as interrupt (unused)
    ep_set(1,
        EP_EA(0b0001) | // Endpoint ID = 1
        EP_STAT_RX(EP_STAT_DISABLED) | // Ready for data
        EP_STAT_TX(EP_STAT_NAK) | // Not sending anything yet
        EP_TYPE(EP_TYPE_INTERRUPT), // Control Endpoint

        EP_MASK_EA | EP_MASK_STAT_TX | EP_MASK_KIND |
        EP_MASK_TYPE | EP_MASK_STAT_RX
    );

    // Configure endpoint 2 as bulk RX
    ep_set(2,
        EP_EA(0b0010) | // Endpoint ID = 2
        EP_STAT_RX(EP_STAT_ACK) | // Ready for data
        EP_STAT_TX(EP_STAT_DISABLED) | // Not sending anything yet
        EP_TYPE(EP_TYPE_BULK), // Control Endpoint

        EP_MASK_EA | EP_MASK_STAT_TX | EP_MASK_KIND |
        EP_MASK_TYPE | EP_MASK_STAT_RX
    );

    // Configure endpoint 3 as bulk TX
    ep_set(3,
        EP_EA(0b0011) | // Endpoint ID = 3
        EP_STAT_RX(EP_STAT_DISABLED) | // Ready for data
        EP_STAT_TX(EP_STAT_NAK) | // Not sending anything yet
        EP_TYPE(EP_TYPE_BULK), // Control Endpoint

        EP_MASK_EA | EP_MASK_STAT_TX | EP_MASK_KIND |
        EP_MASK_TYPE | EP_MASK_STAT_RX
    );

    // Enable endpoint transfer function
    // (so we can send and receive)
    USBD->DADDR = (1<<7);
}

void vcp_initialize() {
    // Into reset, release powerdown.
    USBD->CNTR = (1<<0);

    // Clock Stabilize?
    system_delay(TICKS_MS(10));
    
    vcp_usb_reset();

    // Enable interrupts
    USBD->CNTR |= IRQ_USB_RESET | // Reset interrupt (called by host)
                  IRQ_USB_CTR   | // Correct Transmission
                  IRQ_USB_ERR   | // Error
                  IRQ_USB_ESOF | IRQ_USB_SOF | IRQ_USB_SUSP | IRQ_USB_WKUP | IRQ_USB_PMAOVR;
                  

    ENABLE_INTERRUPT(IRQ_USB_LP);

    // Enable pull ups
    EXTEN->CTR |= (1<<1);

    // Clear Reset
    USBD->CNTR &= ~(1<<0);
}

static void vcp_usb_send_control(const void* data, size_t len) {
    // If its more then the max, cap it
    size_t tx_len = len > MAX_PACKET_SIZE ? MAX_PACKET_SIZE : len;

    // Copy it
    mem_to_pma(USBD_PMA + VCP_ENDPOINT_0_TX, data, tx_len);

    // Say how many bytes
    USBD_BTABLE[0].COUNT_TX = tx_len;

    // Mark as ready
    ep_set_stat_tx(0, EP_STAT_VALID);

    // If there is remaining, queue it up
    if(tx_len != len) {
        vcp_state.control_outgoing = (uint8_t*)data + tx_len;
        vcp_state.control_remaining = len - tx_len;
    }
}

static void vcp_usb_send_bulk(const void* data, size_t len) {
    // If its more then the max, cap it
    size_t tx_len = len > MAX_PACKET_SIZE ? MAX_PACKET_SIZE : len;

    // Copy it
    mem_to_pma(USBD_PMA + VCP_ENDPOINT_3_TX, data, tx_len);

    // Say how many bytes
    USBD_BTABLE[3].COUNT_TX = tx_len;

    // Mark as ready
    ep_set_stat_tx(3, EP_STAT_VALID);

    // If there is remaining, queue it up
    if(tx_len != len) {
        vcp_state.bulk_outgoing = (uint8_t*)data + tx_len;
        vcp_state.bulk_remaining = len - tx_len;
    }
}

// Handles GET_DESCRIPTOR request
static void vcp_get_descriptor(const vcp_usb_packet_setup* request) {
    switch(request->descriptor_type) {
        case 0x01: { // Device descriptor
            size_t len = MIN(sizeof(vcp_device_descriptor), request->wLength);
            vcp_usb_send_control(&vcp_device_descriptor, len);
            break;
        }

        case 0x02: { // Configuration Descriptor
            size_t len = MIN(sizeof(vcp_config_descriptor), request->wLength);
            vcp_usb_send_control(&vcp_config_descriptor, len);
            break;
        }

        case 0x03: { // String Descriptor
            size_t index = request->descriptor_index;
            if(index >= (sizeof(vcp_string_descriptors) / sizeof(vcp_string_descriptors[0]))) {
                // No you cant do that
                ep_set_stat_tx(0, EP_STAT_STALL);
            }

            uint8_t length = MIN(vcp_string_descriptors[index][0] & 0xFF, request->wLength);

            vcp_usb_send_control(vcp_string_descriptors[index], length);
            break;
        }

        case 0x06: // Device qualifier descriptor unsupported
        default: // Invalid
            ep_set_stat_tx(0, EP_STAT_STALL);
            break;
    }
}

// Handles control point messages to the device
static void vcp_control_device(const vcp_usb_packet_setup* request) {
    switch(request->bRequest) {

        // GET DESCRIPTOR
        // Almost always the first USB request
        case 0x06:
            vcp_get_descriptor(request);
            break;
        
        // SET ADDRESS
        // Usually the second packet we get
        case 0x05:
            // If your past the setup stage and configured
            // Stall the bus, per spec
            if(vcp_state.state > STATE_ADDRESS) {
                ep_set_stat_tx(0, EP_STAT_STALL);
                break;
            }

            // Send empty response
            vcp_usb_send_control(NULL, 0);

            vcp_state.state = STATE_ADDRESS;
            vcp_state.pending_address = (request->wValue & 0x7F) | (1<<7);
            break;
        
        // SET CONFIGURATION
        // Usually the third packet we get
        case 0x09:
            // If your past the setup stage and configured
            // Stall the bus, per spec
            if(!((vcp_state.state >= STATE_ADDRESS) && (vcp_state.state <= STATE_CONFIGURED))) {
                ep_set_stat_tx(0, EP_STAT_STALL);
                break;
            }

            switch(request->wValue & 0xFF) {
                case 0x00: // Reenter address state
                    vcp_state.state = STATE_ADDRESS;

                    vcp_state.active_configuration = 0;

                    // Send empty response
                    vcp_usb_send_control(NULL, 0);
                    break;
                
                case 0x01: // Enter configured state.
                    vcp_state.state = STATE_CONFIGURED;

                    vcp_state.active_configuration = 1;
                    
                    // Send empty response
                    vcp_usb_send_control(NULL, 0);
                    break;
                
                default: // Invalid, STALL the buss
                    ep_set_stat_tx(0, EP_STAT_STALL);
                    break;
            }

            // As we enter a configured state, make sure to clear the endpoints
            if(vcp_state.state == STATE_CONFIGURED) {
                for(int i = 1; i < 8; i++) {
                    ep_set(i, 0x00, EP_DTOG_RX | EP_DTOG_TX);
                }
            }
            break;
        
        // GET STATUS
        // Part of standard
        case 0x00: {
            uint8_t reply[2];
            reply[0] = VCP_SELF_POWERED ? 1 : 0;
            reply[1] = 0;

            vcp_usb_send_control(reply, sizeof(reply));
            break;
        }

        // Unsupported but acknowledged functions.
        case 0x01: // CLEAR FEATURE
        case 0x07: // SET DESCRIPTOR
            ep_set_stat_tx(0, EP_STAT_STALL);
            break;
        
        // SET FEATURE
        case 0x03:
            vcp_usb_send_control(NULL, 0);
            break;
        
        // GET CONFIGURATION
        case 0x08:
            // Needs to be past set address, but not past configured
            if(!((vcp_state.state >= STATE_ADDRESS) && (vcp_state.state <= STATE_CONFIGURED))) {
                ep_set_stat_tx(0, EP_STAT_STALL);
                break;
            }

            // If we dont have a configuration set yet, its zero
            if(vcp_state.state == STATE_ADDRESS) {
                vcp_state.active_configuration = 0;
            }

            vcp_usb_send_control(&vcp_state.active_configuration, sizeof(vcp_state.active_configuration));
            break;
            
        default: // Invalid
            ep_set_stat_tx(0, EP_STAT_STALL);
            break;
    }
}

// Handles control point messages to the interface
static void vcp_control_interface(const vcp_usb_packet_setup* request) {
    switch(request->bRequest) {
        // Unsupported but acknowledged functions.
        case 0x00: // GET STATUS
        case 0x01: // CLEAR FEATURE
        case 0x03: // SET FEATURE
        case 0x0A: // GET INTERFACE
        case 0x0B: // SET INTERFACE
            ep_set_stat_tx(0, EP_STAT_STALL);
            break;
        
        default:
            // No response, request no acknowledged.
            break;
    }
}

// Handles control point messages to the endpoint
static void vcp_control_endpoint(const vcp_usb_packet_setup* request) {
    switch(request->bRequest) {
        // GET STATUS
        // Used to find if a endpoint is stalled
        case 0x00:
            // Need to be past the address stage
            if(vcp_state.state < STATE_ADDRESS){
                ep_set_stat_tx(0, EP_STAT_STALL);
                break;
            }

            // If you request an endpoint other than the control endpoint
            // And were not configured, thats a stall
            if((vcp_state.state < STATE_CONFIGURED) && (request->wIndex != 0)) {
                ep_set_stat_tx(0, EP_STAT_STALL);
                break;
            }

            // Requesting more endpoints than we have is an issue
            if(request->wIndex >= VCP_ENDPOINT_COUNT) {
                ep_set_stat_tx(0, EP_STAT_STALL);
                break;
            }

            // Must be zero
            if(request->wValue != 0x00) {
                ep_set_stat_tx(0, EP_STAT_STALL);
                break;
            }

            {
                uint8_t reply[2];
                reply[0] = (vcp_state.stalls >> request->wIndex) & 0b1 ? 0x01 : 0x00;
                reply[1] = 0x0;

                vcp_usb_send_control(reply, sizeof(reply));
            }
            break;
        
        // CLEAR FEATURE
        // Used to unstall an endpoint
        case 0x01:
            // Need to be past the address stage
            if(vcp_state.state < STATE_ADDRESS){
                ep_set_stat_tx(0, EP_STAT_STALL);
                break;
            }

            // If you request an endpoint other than the control endpoint
            // And were not configured, thats a stall
            if((vcp_state.state < STATE_CONFIGURED) && (request->wIndex != 0)) {
                ep_set_stat_tx(0, EP_STAT_STALL);
                break;
            }

            // Requesting more endpoints than we have is an issue
            if(request->wIndex >= VCP_ENDPOINT_COUNT) {
                ep_set_stat_tx(0, EP_STAT_STALL);
                break;
            }

            // Must be zero
            if(request->wValue != 0x00) {
                ep_set_stat_tx(0, EP_STAT_STALL);
                break;
            }

            vcp_state.stalls &= ~(1<<request->wIndex);
            vcp_usb_send_control(NULL, 0);
            break;
        
        // Unsupported but acknowledged
        case 0x03: // Set feature
        case 0x0C: // Sync Frame
            ep_set_stat_tx(0, EP_STAT_STALL);
            break;
        
        default: // Invalid
            ep_set_stat_tx(0, EP_STAT_STALL);
            break;
    }
}


// Handles standard control point messages
static void vcp_standard_request(const vcp_usb_packet_setup* request) {
    int recipient = (request->bmRequestType >> 0) & 0b11111;

    switch(recipient) {
        case 0x00: // Device
            vcp_control_device(request);
            break;
        case 0x01: // Interface
            vcp_control_interface(request);
            break;
        case 0x02: // Endpoint
            vcp_control_endpoint(request);
            break;
        case 0x03: // Other, just stall
        default: // Reserved
            ep_set_stat_tx(0, EP_STAT_STALL);
            break;
    }
}

// Handles device class (CDC ACM) control point messages
static void vcp_device_class(const vcp_usb_packet_setup* request) {
    int recipient = (request->bmRequestType >> 0) & 0b11111;

    // Only accept for interface
    if(recipient != 0x01) {
        ep_set_stat_tx(0, EP_STAT_STALL);
        return;
    }

    switch(request->bRequest) {
        // SET LINE CODING
        case 0x20:
            // Must be interface 0
            if(request->wIndex != 0) {
                ep_set_stat_tx(0, EP_STAT_STALL);
                break;
            }

            vcp_state.expect = EXPECT_LINE_CODING;
            vcp_state.expect_length = 7;

            // Keep TX as nack, until data fragment comes
            break;


        // GET LINE CODING
        case 0x21:
            // Must be interface 0
            if(request->wIndex != 0) {
                ep_set_stat_tx(0, EP_STAT_STALL);
                break;
            }
            vcp_usb_send_control(&vcp_state.line_coding, 7);
            break;


        // SET CONTROL LINE STATE
        case 0x22:
            // Must be interface 0
            if(request->wIndex != 0) {
                ep_set_stat_tx(0, EP_STAT_STALL);
                break;
            }

            // We just ignore wValue it happily
            vcp_usb_send_control(NULL, 0);
            break;
        
        // Invalid
        default:
            ep_set_stat_tx(0, EP_STAT_STALL);
    }
}

// Handle messages to the control endpoint
static void vcp_control(const uint8_t* rx, size_t size) {
    // It has to be a full request
    if(size < sizeof(vcp_usb_packet_setup))
        return;
    
    // As per USB spec, if setup, clear state system
    if(USBD->EPR[0] & EP_SETUP){ // SETUP
        vcp_usb_reset_outgoing();
    }
    
    const vcp_usb_packet_setup* request = (vcp_usb_packet_setup*)rx;

    // TODO: Use direction, you can sanity check request with this
    //bool direction = (request->bmRequestType & 0x80); // Direction of data part after it. 0: Host -> Device, 1: Device -> Host
    
    int type = (request->bmRequestType >> 5) & 0b11;

    switch(type) {
        case 0x00: // Standard
            vcp_standard_request(request);
            break;

        case 0x01: // Class
            vcp_device_class(request);
            break;

        case 0x02: // Vendor
        default: // Invalid
            ep_set_stat_tx(0, EP_STAT_STALL);
            break;
    }
}

// Handles incoming continued data fragments
// The host first sends a setup packet,
// We mark we expect a data fragment to follow, and handle it here
static void vcp_device_expect(const uint8_t* rx, size_t size) {
    if(vcp_state.expect_length != size) {
        ep_set_stat_tx(0, EP_STAT_STALL);
        return;
    }

    switch(vcp_state.expect) {
        case EXPECT_LINE_CODING:
            memcpy(&vcp_state.line_coding, rx, size);
            vcp_usb_send_control(NULL, 0);
            break;
        
        default:
            // This should never happen, since we set this
            system_bugcheck();
    }
}


// Handle continuing fragments going to the host on the control endpoint.
static void vcp_control_ctr_tx() {
    // Check if we have any remaining data, if so, send it
    if(vcp_state.control_remaining > 0) {
        vcp_usb_send_control(vcp_state.control_outgoing, vcp_state.control_remaining);
    } else {
        // Otherwise, back to nack it is
        ep_set_stat_tx(0, EP_STAT_NAK);
    }
}

// Handle continuing fragments going to the host on the bulk endpoint.
static void vcp_bulk_ctr_tx() {
    // Check if we have any remaining data, if so, send it
    if(vcp_state.bulk_remaining > 0) {
        vcp_usb_send_bulk(vcp_state.bulk_outgoing, vcp_state.bulk_remaining);
    } else {
        // Otherwise, back to nack it is, we dont want to send anymore
        ep_set_stat_tx(3, EP_STAT_NAK);
    }
}

// Called when data is successfully received on an endpoint
static void vcp_irq_ctr_rx(uint32_t endpoint_id) {
    // Copy the data
    uint8_t rx[MAX_PACKET_SIZE];
    size_t copy_size = USBD_BTABLE[endpoint_id].COUNT_RX & 0x3FF;

    if(copy_size > MAX_PACKET_SIZE)
        copy_size = MAX_PACKET_SIZE;
        
    pma_to_mem(rx, USBD_PMA + USBD_BTABLE[endpoint_id].ADDR_RX, copy_size);

    switch(endpoint_id) {
        case 0: // Control Endpoint
            // If we expect data and its not setup
            if(vcp_state.expect > 0 && ((USBD->EPR[0] & EP_SETUP) == 0)) {
                vcp_device_expect(rx, copy_size);
            } else {
                vcp_control(rx, copy_size);
            }
            break;
        
        case 1: // Interrupt Endpoint
            // We do not expect data
            ep_set_stat_rx(endpoint_id, EP_STAT_STALL);
            break;
        
        case 2: // Bulk RX
            vcp_data_in(rx, copy_size);
            break;
        
        case 3: // Bulk TX
            // We do not expect data
            ep_set_stat_rx(endpoint_id, EP_STAT_STALL);
            break;
        
        default: // This should not happen ever.
            system_bugcheck();
            break;
    }
}

// Called when data is successfully transmitted on an endpoint
static void vcp_irq_ctr_tx(uint32_t endpoint_id) {
    // Apply any pending addresses
    if(vcp_state.pending_address & (1<<7)) {
        USBD->DADDR = (USBD->DADDR & ~(0x7F)) | (vcp_state.pending_address & 0x7F);
    }

    // Call the ctr tx functions for each endpoint
    switch(endpoint_id) {
        case 0:
            vcp_control_ctr_tx();
            break;
        case 3:
            vcp_bulk_ctr_tx();
            break;
        default:
            break;
    }
}


void vcp_irq() {
    uint32_t cause = USBD->ISTR;

    if(cause & IRQ_USB_ESOF) {
        // Called when the host has not sent
        // anything in 10ms.
    }
    if(cause & IRQ_USB_SOF) {
        // Start of Frame
    }
    if(cause & IRQ_USB_RESET) {
        vcp_usb_reset();
    }
    if(cause & IRQ_USB_SUSP) {
        // This is called once 3 ESOFs occur
        // The bus is consitered asleep.
        // This is a good time to go into low power mode.
    }
    if(cause & IRQ_USB_WKUP) {
        // Called once we ended suspended, SUSP,
        // Buw have now woken up.
    }
    if(cause & IRQ_USB_ERR) {
        // I have decided to ignore errors.
        // Sometimes you get errors on first plug in when the bus is floating
        // Or well that appears to be the cause.
        // Anyhow it works fine to ignore them
        //system_bugcheck();
    }
    if(cause & IRQ_USB_PMAOVR) {
        // Overflow
    }
    if(cause & IRQ_USB_CTR) {
        // So I have opted to make the endpoint ID just the
        // index of the endpoint register,
        // So that simplifies things a bit.
        uint32_t endpoint_id = cause & 0b1111;

        // If this is greater than the endpoints we have, thats going to be an issue
        if(endpoint_id >= 8)
            system_bugcheck();

        uint16_t endpoint_state = USBD->EPR[endpoint_id];
        
        if(endpoint_state & EP_CTR_RX) { // This was a CTR RX
            vcp_irq_ctr_rx(endpoint_id);

            // Clear it, set the endpoint as ready to receive.
            ep_set(endpoint_id, EP_CTR_RX | EP_STAT_RX(EP_STAT_ACK), EP_MASK_CTR_RX | EP_MASK_STAT_RX);
        }

        if(endpoint_state & EP_CTR_TX) { // CTR TX
            vcp_irq_ctr_tx(endpoint_id);

            // Clear it
            ep_set(endpoint_id, EP_CTR_TX, EP_MASK_CTR_TX);
        }
    }

    // Clear it
    USBD->ISTR = 0x0;
}

void vcp_send(const uint8_t* data, size_t length) {
    vcp_usb_send_bulk(data, length);
}

bool vcp_tx_ready() {
    if((USBD->EPR[3] & EP_MASK_STAT_TX) == EP_STAT_TX(EP_STAT_NAK))
        return true;
    else
        return false;
}